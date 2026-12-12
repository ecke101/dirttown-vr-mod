#pragma once
#include "game_math.hpp"
#include "headset_ui.hpp"
#include <memory>
#include <mutex>
#include <vector>

namespace dtvr {
inline UiPoint foveationCenter(const XrView& view, const std::optional<XrQuaternionf>& gaze) {
    XrVector3f direction{0, 0, -1};
    if (gaze) {
        const auto relative = rotate(conjugate(view.pose.orientation), rotate(*gaze, direction));
        if (relative.z < -.01f)
            direction = relative;
    }
    const float left = std::tan(view.fov.angleLeft), right = std::tan(view.fov.angleRight);
    const float down = std::tan(view.fov.angleDown), up = std::tan(view.fov.angleUp);
    if (!(direction.z < -.01f && right > left && up > down))
        return {.5f, .5f};
    const float u = (direction.x / -direction.z - left) / (right - left);
    const float v = (up - direction.y / -direction.z) / (up - down);
    if (!std::isfinite(u) || !std::isfinite(v))
        return {.5f, .5f};
    return {std::clamp(u, 0.f, 1.f), std::clamp(v, 0.f, 1.f)};
}

class FoveationResources {
    struct RateImage {
        ComPtr<ID3D12Resource> texture, upload;
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
        void* pendingCommand = nullptr;
        uint64_t fenceValue = 0;
        uint32_t width = 0, height = 0;
        UiPoint center{};
    };
    std::array<RateImage, 2> eyes;
    ComPtr<ID3D12Fence> fence;
    ComPtr<ID3D12CommandQueue> queue;
    uint64_t submitted = 0;
    uint32_t tileSize = 0;
    bool failed = false;

  public:
    bool setup(ID3D12Device* device, ID3D12CommandQueue* gameQueue, uint32_t maximumWidth,
               uint32_t maximumHeight) {
        D3D12_FEATURE_DATA_D3D12_OPTIONS6 options{};
        if (FAILED(device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS6, &options,
                                               sizeof(options))) ||
            options.VariableShadingRateTier < D3D12_VARIABLE_SHADING_RATE_TIER_2 ||
            !options.ShadingRateImageTileSize)
            return false;
        tileSize = options.ShadingRateImageTileSize;
        D3D12_RESOURCE_DESC image{};
        image.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        image.Width = (maximumWidth + tileSize - 1) / tileSize;
        image.Height = (maximumHeight + tileSize - 1) / tileSize;
        image.DepthOrArraySize = image.MipLevels = image.SampleDesc.Count = 1;
        image.Format = DXGI_FORMAT_R8_UINT;
        D3D12_HEAP_PROPERTIES heap{};
        for (auto& eye : eyes) {
            heap.Type = D3D12_HEAP_TYPE_DEFAULT;
            check_hr(device->CreateCommittedResource(
                         &heap, D3D12_HEAP_FLAG_NONE, &image, D3D12_RESOURCE_STATE_SHADING_RATE_SOURCE,
                         nullptr, IID_PPV_ARGS(&eye.texture)), "Create shading rate image");
            UINT64 bytes = 0;
            device->GetCopyableFootprints(&image, 0, 1, 0, &eye.footprint, nullptr, nullptr, &bytes);
            D3D12_RESOURCE_DESC buffer{};
            buffer.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            buffer.Width = bytes;
            buffer.Height = buffer.DepthOrArraySize = buffer.MipLevels = buffer.SampleDesc.Count = 1;
            buffer.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
            heap.Type = D3D12_HEAP_TYPE_UPLOAD;
            check_hr(device->CreateCommittedResource(
                         &heap, D3D12_HEAP_FLAG_NONE, &buffer, D3D12_RESOURCE_STATE_GENERIC_READ,
                         nullptr, IID_PPV_ARGS(&eye.upload)), "Create shading rate upload");
        }
        check_hr(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)),
                 "Create shading rate fence");
        queue = gameQueue;
        return true;
    }

    bool idle() const {
        return !failed && !eyes[0].pendingCommand && !eyes[1].pendingCommand &&
               fence->GetCompletedValue() >= submitted;
    }

    ID3D12Resource* prepare(unsigned index, void* command, ID3D12GraphicsCommandList* list,
                            uint32_t width, uint32_t height, UiPoint center) {
        if (failed || !queue || !command || !list)
            return nullptr;
        auto& eye = eyes[index];
        const auto dimensions = eye.footprint.Footprint;
        if (width > dimensions.Width * tileSize || height > dimensions.Height * tileSize ||
            eye.pendingCommand)
            return nullptr;
        // Quantize updates to the shading tile grid and keep the previous image
        // available when its contents are still suitable for this eye.
        center = {std::round(center.x * width / tileSize) * tileSize / width,
                  std::round(center.y * height / tileSize) * tileSize / height};
        if (eye.width == width && eye.height == height && eye.center.x == center.x &&
            eye.center.y == center.y) {
            // Even a cached texture is referenced by the new game command.
            eye.pendingCommand = command;
            return eye.texture.Get();
        }
        if (fence->GetCompletedValue() < eye.fenceValue)
            return nullptr;
        void* data = nullptr;
        const D3D12_RANGE noRead{};
        check_hr(eye.upload->Map(0, &noRead, &data), "Map shading rate upload");
        for (uint32_t y = 0; y < dimensions.Height; ++y) {
            auto* row = static_cast<uint8_t*>(data) + y * dimensions.RowPitch;
            const float dy = (y + .5f) * tileSize / height - center.y;
            for (uint32_t x = 0; x < dimensions.Width; ++x)
                row[x] = foveatedRate((x + .5f) * tileSize / width - center.x, dy);
        }
        eye.upload->Unmap(0, nullptr);
        auto barrier = transition(eye.texture.Get(), D3D12_RESOURCE_STATE_SHADING_RATE_SOURCE,
                                  D3D12_RESOURCE_STATE_COPY_DEST);
        list->ResourceBarrier(1, &barrier);
        D3D12_TEXTURE_COPY_LOCATION destination{}, source{};
        destination.pResource = eye.texture.Get();
        destination.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        source.pResource = eye.upload.Get();
        source.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        source.PlacedFootprint = eye.footprint;
        list->CopyTextureRegion(&destination, 0, 0, 0, &source, nullptr);
        std::swap(barrier.Transition.StateBefore, barrier.Transition.StateAfter);
        list->ResourceBarrier(1, &barrier);
        eye.pendingCommand = command;
        eye.width = width;
        eye.height = height;
        eye.center = center;
        return eye.texture.Get();
    }

    void afterSubmit(void* command, bool ok) {
        if (failed || !command ||
            (eyes[0].pendingCommand != command && eyes[1].pendingCommand != command))
            return;
        // A single fence covers both eyes, including uses of cached images.
        // Keep the resources alive if we cannot establish completion.
        if (!ok || FAILED(queue->Signal(fence.Get(), ++submitted))) {
            failed = true;
            return;
        }
        for (auto& eye : eyes) {
            if (eye.pendingCommand != command)
                continue;
            eye.pendingCommand = nullptr;
            eye.fenceValue = submitted;
        }
    }
};

// Keep a stable submission callback across OpenXR sessions. Commands from
// the previous session may still be recording or executing on its queue.
class Foveation {
    std::mutex mutex;
    std::unique_ptr<FoveationResources> current;
    std::vector<std::unique_ptr<FoveationResources>> retired;

  public:
    bool setup(ID3D12Device* device, ID3D12CommandQueue* queue, uint32_t width, uint32_t height) {
        std::lock_guard<std::mutex> lock(mutex);
        if (current && !current->idle())
            retired.push_back(std::move(current));
        current.reset();
        auto resources = std::make_unique<FoveationResources>();
        if (!resources->setup(device, queue, width, height))
            return false;
        current = std::move(resources);
        return true;
    }

    ID3D12Resource* prepare(unsigned index, void* command, ID3D12GraphicsCommandList* list,
                            uint32_t width, uint32_t height, UiPoint center) {
        std::lock_guard<std::mutex> lock(mutex);
        return current ? current->prepare(index, command, list, width, height, center) : nullptr;
    }

    void afterSubmit(void* command, bool ok) {
        std::lock_guard<std::mutex> lock(mutex);
        if (current)
            current->afterSubmit(command, ok);
        retired.erase(std::remove_if(retired.begin(), retired.end(),
                                     [&](const auto& resources) {
                                         resources->afterSubmit(command, ok);
                                         return resources->idle();
                                     }),
                      retired.end());
    }
};
} // namespace dtvr
