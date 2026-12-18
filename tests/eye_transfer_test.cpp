#include "game_gpu.hpp"
#include "foveation.hpp"
#include <io.h>

using namespace dtvr;
static void verifyGpuTimeout(ID3D12Device* device, ID3D12CommandQueue* queue, EyeTransfer& transfer) {
    XrBridge stalled;
    stalled.gpu.setup(device, queue);
    ComPtr<ID3D12Fence> gate;
    check_hr(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&gate)), "Create gate");
    check_hr(queue->Wait(gate.Get(), 1), "Stall test queue");
    bool timedOut = false;
    try {
        stalled.gpu.wait(0);
    } catch (const std::runtime_error&) {
        timedOut = true;
    }
    const bool retained = stalled.gpuPending() && !stalled.safeToDestroy();
    check_hr(gate->Signal(1), "Resume test queue");
    if (!timedOut || !retained)
        throw std::runtime_error("Unfinished VR work was not retained after timeout");
    const auto start = GetTickCount64();
    while (!stalled.safeToDestroy()) {
        if (GetTickCount64() - start > 10000)
            throw std::runtime_error("Completed VR work still blocks teardown");
        Sleep(1);
    }
    // A late signal allows teardown, never another recording on the failed session.
    try {
        transfer.submit(stalled, false);
        throw std::runtime_error("Reused a timed-out VR frame");
    } catch (const std::runtime_error& error) {
        if (std::strcmp(error.what(), "Previous VR frame is still in flight"))
            throw;
    }
    std::puts("GPU timeout and deferred teardown: passed");
}

static int testEyeTransfer(bool useD3D11, bool antialiasing) {
    try {
        ComPtr<ID3D12Device> device;
        check_hr(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device)),
                 "Create test GPU");
        ComPtr<ID3D12CommandQueue> queue;
        D3D12_COMMAND_QUEUE_DESC q{};
        check_hr(device->CreateCommandQueue(&q, IID_PPV_ARGS(&queue)), "Create test queue");
        XrBridge xr;
        xr.gpu.setup(device.Get(), queue.Get());
        xr.useD3D11 = useD3D11;
        xr.format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
        xr.renderWidth = 48;
        xr.renderHeight = 40;
        xr.head.pose.orientation.w = 1;
        for (unsigned i = 0; i < 2; ++i) {
            xr.views[i].pose.orientation.w = 1;
            xr.views[i].pose.position.x = i ? .034f : -.034f;
            xr.views[i].fov = {-.8f, .8f, .8f, -.8f};
        }
        if (xr.useD3D11)
            xr.createD3D11Interop(device.Get(), queue.Get());
        std::array<ComPtr<ID3D12Resource>, 2> targets;
        std::array<ComPtr<ID3D11Texture2D>, 2> targets11;
        D3D12_HEAP_PROPERTIES heap{};
        heap.Type = D3D12_HEAP_TYPE_DEFAULT;
        auto texture = [&](unsigned width, unsigned height, DXGI_FORMAT format,
                           D3D12_RESOURCE_STATES state) {
            D3D12_RESOURCE_DESC d{};
            d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
            d.Width = width;
            d.Height = height;
            d.DepthOrArraySize = 1;
            d.MipLevels = 1;
            d.Format = format;
            d.SampleDesc.Count = 1;
            d.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
            ComPtr<ID3D12Resource> image;
            check_hr(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &d, state,
                                                     nullptr, IID_PPV_ARGS(&image)),
                     "Create test image");
            return image;
        };
        for (unsigned i = 0; i < 2; ++i) {
            auto& eye = xr.eyes[i];
            eye.width = i ? 48 : 32;
            eye.height = i ? 40 : 24;
            if (xr.useD3D11) {
                xr.createInteropTarget(device.Get(), eye);
                D3D11_TEXTURE2D_DESC desc{};
                desc.Width = eye.width;
                desc.Height = eye.height;
                desc.MipLevels = 1;
                desc.ArraySize = 1;
                desc.Format = xr.format;
                desc.SampleDesc.Count = 1;
                desc.Usage = D3D11_USAGE_DEFAULT;
                desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
                check_hr(xr.device11->CreateTexture2D(&desc, nullptr, &targets11[i]),
                         "Create fake D3D11 runtime image");
                eye.images11.resize(1, {XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR});
                eye.images11[0].texture = targets11[i].Get();
            } else {
                targets[i] = texture(eye.width, eye.height, DXGI_FORMAT_R8G8B8A8_TYPELESS,
                                     D3D12_RESOURCE_STATE_RENDER_TARGET);
                eye.images.resize(1, {XR_TYPE_SWAPCHAIN_IMAGE_D3D12_KHR});
                eye.images[0].texture = targets[i].Get();
            }
        }
        auto source =
            texture(48, 40, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_RESOURCE_STATE_RENDER_TARGET);
        ComPtr<ID3D12DescriptorHeap> rtv;
        D3D12_DESCRIPTOR_HEAP_DESC hd{};
        hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        hd.NumDescriptors = 1;
        check_hr(device->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&rtv)), "Create clear descriptor");
        auto handle = rtv->GetCPUDescriptorHandleForHeapStart();
        device->CreateRenderTargetView(source.Get(), nullptr, handle);
        ComPtr<ID3D12CommandAllocator> allocator;
        ComPtr<ID3D12GraphicsCommandList> commands;
        check_hr(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                IID_PPV_ARGS(&allocator)),
                 "Create test allocator");
        check_hr(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator.Get(),
                                           nullptr, IID_PPV_ARGS(&commands)),
                 "Create test commands");
        EyeTransfer transfer;
        transfer.setup(queue.Get(), xr);
        if (!antialiasing)
            verifyGpuTimeout(device.Get(), queue.Get(), transfer);
        EyeSchedule schedule;
        transfer.prepareFrame(48, 40, schedule, antialiasing);
        float colours[2][4] = {{.5f, 0, 0, 1}, {0, 0, .25f, 1}};
        for (unsigned i = 0; i < 2; ++i) {
            commands->ClearRenderTargetView(handle, colours[i], 0, nullptr);
            transfer.capture(i, commands.Get(), source.Get(), D3D12_RESOURCE_STATE_RENDER_TARGET);
            // The first temporal frame needs a depth sample but has no previous history.
            if (antialiasing)
                transfer.captureDepth(i, commands.Get(), source.Get(),
                                      D3D12_RESOURCE_STATE_RENDER_TARGET);
        }
        check_hr(commands->Close(), "Close clear commands");
        ID3D12CommandList* lists[] = {commands.Get()};
        queue->ExecuteCommandLists(1, lists);
        if (!antialiasing) {
            // Deliberately omit depth to abort recording, then reuse the same
            // allocator and command list for an unfiltered frame.
            transfer.prepareFrame(48, 40, schedule, true);
            try {
                transfer.submit(xr);
                throw std::runtime_error("Temporal resolve accepted a missing depth capture");
            } catch (const std::runtime_error& error) {
                if (std::strcmp(error.what(), "Temporal resolve needs normal/depth capture"))
                    throw;
            }
            transfer.prepareFrame(48, 40, schedule, false);
        }
        transfer.showEyeDistance(1.2f);
        transfer.submit(xr);
        schedule.submitted(bothEyes);
        transfer.prepareFrame(48, 40, schedule, antialiasing);
        if (schedule.select(true) != 1)
            throw std::runtime_error("An unchanged capture extent invalidated alternate eyes");
        if (xr.useD3D11)
            xr.copyD3D11Eyes();
        // Keep the right eye's previous output while rendering a resized left eye.
        check_hr(allocator->Reset(), "Reset test allocator for scaled rendering");
        check_hr(commands->Reset(allocator.Get(), nullptr), "Reset test commands for scaled rendering");
        auto scaled = texture(36, 30, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_RESOURCE_STATE_RENDER_TARGET);
        device->CreateRenderTargetView(scaled.Get(), nullptr, handle);
        colours[0][0] = .25f;
        colours[0][1] = .125f;
        commands->ClearRenderTargetView(handle, colours[0], 0, nullptr);
        Foveation foveation;
        const bool vrs = foveation.setup(device.Get(), queue.Get(), 48, 40);
        if (vrs && !foveation.prepare(0, commands.Get(), commands.Get(), 36, 30, {.5f, .5f}))
            throw std::runtime_error("VRS tier 2 device failed to prepare a shading rate image");
        // Reconnect before the old upload is submitted. The same list now
        // references both sessions, whose images must survive until completion.
        if (vrs && (!foveation.setup(device.Get(), queue.Get(), 256, 192) ||
                    !foveation.prepare(0, commands.Get(), commands.Get(), 256, 192, {.5f, .5f})))
            throw std::runtime_error("Foveation did not resize on session reconnect");
        transfer.prepareFrame(36, 30, schedule, antialiasing);
        if (schedule.select(true) != bothEyes)
            throw std::runtime_error("A changed capture extent did not force a stereo refresh");
        transfer.capture(0, commands.Get(), scaled.Get(), D3D12_RESOURCE_STATE_RENDER_TARGET);
        if (antialiasing)
            transfer.captureDepth(0, commands.Get(), scaled.Get(), D3D12_RESOURCE_STATE_RENDER_TARGET);
        check_hr(commands->Close(), "Close scaled rendering commands");
        queue->ExecuteCommandLists(1, lists);
        if (vrs)
            foveation.afterSubmit(commands.Get(), true);
        transfer.submit(xr, true, nullptr, {}, false, {}, 1);
        if (xr.useD3D11)
            xr.copyD3D11Eyes(1);
        std::printf("VRS image upload: %s\n", vrs ? "passed" : "tier 2 unavailable");
        ComPtr<ID3D12Fence> fence;
        check_hr(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)),
                 "Create readback fence");
        HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        uint64_t sequence = 0;
        if (vrs) {
            // A new game queue must own the upload fence after reconnecting.
            ComPtr<ID3D12CommandQueue> replacement;
            check_hr(device->CreateCommandQueue(&q, IID_PPV_ARGS(&replacement)),
                     "Create replacement game queue");
            check_hr(allocator->Reset(), "Reset test allocator for reconnect");
            check_hr(commands->Reset(allocator.Get(), nullptr), "Reset reconnect commands");
            if (!foveation.setup(device.Get(), replacement.Get(), 128, 128) ||
                !foveation.prepare(1, commands.Get(), commands.Get(), 128, 128, {.3f, .5f}))
                throw std::runtime_error("Foveation did not recover on a new command queue");
            check_hr(commands->Close(), "Close reconnect commands");
            replacement->ExecuteCommandLists(1, lists);
            foveation.afterSubmit(commands.Get(), true);
            check_hr(replacement->Signal(fence.Get(), ++sequence), "Signal reconnect upload");
            check_hr(fence->SetEventOnCompletion(sequence, event), "Wait for reconnect upload");
            if (WaitForSingleObject(event, 10000) != WAIT_OBJECT_0)
                throw std::runtime_error("Reconnect upload timed out");
        }
        for (unsigned i = 0; i < 2; ++i) {
            const auto& eye = xr.eyes[i];
            unsigned char pixel[4]{};
            unsigned char hudPixel[4]{};
            const auto hudProjection = headsetHudProjection(xr.views[i], xr.head.pose);
            auto clip = [&](unsigned row) {
                return hudProjection[4 + row] * hudY + hudProjection[8 + row] * hudZ +
                       hudProjection[12 + row];
            };
            const unsigned hudX = (unsigned)((clip(0) / clip(3) * .5f + .5f) * eye.width);
            const unsigned hudYpixel = (unsigned)((.5f - clip(1) / clip(3) * .5f) * eye.height);
            if (xr.useD3D11) {
                D3D11_TEXTURE2D_DESC desc{};
                targets11[i]->GetDesc(&desc);
                desc.Usage = D3D11_USAGE_STAGING;
                desc.BindFlags = 0;
                desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
                ComPtr<ID3D11Texture2D> staging;
                check_hr(xr.device11->CreateTexture2D(&desc, nullptr, &staging),
                         "Create D3D11 staging image");
                xr.context11->CopyResource(staging.Get(), targets11[i].Get());
                D3D11_MAPPED_SUBRESOURCE mapped{};
                check_hr(xr.context11->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped),
                         "Read D3D11 result");
                std::memcpy(pixel,
                            static_cast<unsigned char*>(mapped.pData) +
                                mapped.RowPitch * (eye.height / 2) + 4 * (eye.width / 2),
                            4);
                std::memcpy(hudPixel,
                            static_cast<unsigned char*>(mapped.pData) +
                                mapped.RowPitch * hudYpixel + 4 * hudX,
                            4);
                xr.context11->Unmap(staging.Get(), 0);
            } else {
                auto desc = targets[i]->GetDesc();
                D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
                UINT64 bytes = 0;
                device->GetCopyableFootprints(&desc, 0, 1, 0, &footprint, nullptr, nullptr, &bytes);
                D3D12_RESOURCE_DESC buffer{};
                buffer.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
                buffer.Width = bytes;
                buffer.Height = 1;
                buffer.DepthOrArraySize = 1;
                buffer.MipLevels = 1;
                buffer.SampleDesc.Count = 1;
                buffer.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
                D3D12_HEAP_PROPERTIES readHeap{};
                readHeap.Type = D3D12_HEAP_TYPE_READBACK;
                ComPtr<ID3D12Resource> readback;
                check_hr(device->CreateCommittedResource(&readHeap, D3D12_HEAP_FLAG_NONE, &buffer,
                                                         D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                                         IID_PPV_ARGS(&readback)),
                         "Create readback");
                check_hr(allocator->Reset(), "Reset readback allocator");
                check_hr(commands->Reset(allocator.Get(), nullptr), "Reset readback commands");
                auto b = transition(targets[i].Get(), D3D12_RESOURCE_STATE_RENDER_TARGET,
                                    D3D12_RESOURCE_STATE_COPY_SOURCE);
                commands->ResourceBarrier(1, &b);
                D3D12_TEXTURE_COPY_LOCATION src{}, dst{};
                src.pResource = targets[i].Get();
                src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
                dst.pResource = readback.Get();
                dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
                dst.PlacedFootprint = footprint;
                commands->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
                std::swap(b.Transition.StateBefore, b.Transition.StateAfter);
                commands->ResourceBarrier(1, &b);
                check_hr(commands->Close(), "Close readback commands");
                queue->ExecuteCommandLists(1, lists);
                check_hr(queue->Signal(fence.Get(), ++sequence), "Signal readback");
                check_hr(fence->SetEventOnCompletion(sequence, event), "Wait for readback");
                if (WaitForSingleObject(event, 10000) != WAIT_OBJECT_0)
                    throw std::runtime_error("Readback timed out");
                void* mapped = nullptr;
                check_hr(readback->Map(0, nullptr, &mapped), "Map readback");
                std::memcpy(pixel,
                            static_cast<unsigned char*>(mapped) +
                                footprint.Footprint.RowPitch * (eye.height / 2) +
                                4 * (eye.width / 2),
                            4);
                std::memcpy(hudPixel,
                            static_cast<unsigned char*>(mapped) +
                                footprint.Footprint.RowPitch * hudYpixel + 4 * hudX,
                            4);
                readback->Unmap(0, nullptr);
            }
            std::printf("Eye %u: %ux%u pixel %u,%u,%u,%u\n", i, eye.width, eye.height, pixel[0],
                        pixel[1], pixel[2], pixel[3]);
            for (unsigned c = 0; c < 4; ++c)
                if (std::abs(pixel[c] - colours[i][c] * 255.f) > 2)
                    throw std::runtime_error("Eye transfer pixel mismatch");
            std::printf("Eye %u notification: pixel %u,%u,%u,%u\n", i, hudPixel[0], hudPixel[1],
                        hudPixel[2], hudPixel[3]);
            if (hudPixel[1] < 10 || hudPixel[3] < 250)
                throw std::runtime_error("Headset notification missing from eye image");
        }
        CloseHandle(event);
        std::printf("PASS: asymmetric eye transfer and stereo notification (TAA %s) via %s\n",
                    antialiasing ? "on" : "off",
                    xr.useD3D11 ? (xr.on12 ? "D3D11On12" : "D3D11 shared textures") : "D3D12");
        return 0;
    } catch (const std::exception& e) {
        std::printf("FAIL: %s\n", e.what());
        return 1;
    }
}
int main(int argc, char**) {
    std::freopen("eye-transfer-test.log", "w", stdout);
    _dup2(_fileno(stdout), _fileno(stderr));
    setvbuf(stdout, nullptr, _IONBF, 0);
    const auto* graphics = std::getenv("DIRTTOWN_VR_GRAPHICS");
    const bool d3d11 = argc > 1 || (graphics && std::strcmp(graphics, "d3d11") == 0);
    if (testEyeTransfer(d3d11, false))
        return 1;
    return testEyeTransfer(d3d11, true);
}
