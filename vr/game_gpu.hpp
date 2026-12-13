#pragma once
#include "xr_d3d12.hpp"
#include <d3dcompiler.h>
#include "temporal.hpp"
#include "temporal_shader.hpp"
#include "headset_hud.hpp"
#include "headset_ui.hpp"

namespace dtvr {
// Preserve all SDL graphics state: the game command list only copies the two
// completed views. A separate list converts them to the OpenXR swapchain format.
class EyeTransfer {
    ComPtr<ID3D12Device> device;
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<ID3D12CommandAllocator> allocator;
    ComPtr<ID3D12GraphicsCommandList> commands;
    ComPtr<ID3D12RootSignature> root;
    ComPtr<ID3D12PipelineState> pipeline, panelPipeline;
    ComPtr<ID3D12DescriptorHeap> srvHeap, rtvHeap;
    std::array<ComPtr<ID3D12Resource>, 2> copies;
    ComPtr<ID3D12Resource> uiCopy;
    DXGI_FORMAT uiSourceFormat = DXGI_FORMAT_UNKNOWN;
    ComPtr<ID3D12Fence> fence;
    HANDLE event = nullptr;
    uint64_t value = 0;
    uint32_t rtvStride = 0, srvStride = 0;
    std::array<uint32_t, 2> descriptorStart{};
    uint32_t panelDescriptorStart = 0;
    uint32_t width = 0, height = 0;
    TemporalFilter temporal;
    HeadsetHud hud;

  public:
    void setup(ID3D12CommandQueue* q, XrBridge& xr) {
        queue = q;
        check_hr(q->GetDevice(IID_PPV_ARGS(&device)), "Read game's D3D12 device");
        check_hr(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                IID_PPV_ARGS(&allocator)),
                 "Create VR allocator");
        check_hr(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator.Get(),
                                           nullptr, IID_PPV_ARGS(&commands)),
                 "Create VR commands");
        check_hr(commands->Close(), "Close VR command list");
        check_hr(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)),
                 "Create VR fence");
        event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!event)
            throw std::runtime_error("Create VR fence event failed");
        D3D12_DESCRIPTOR_RANGE range{};
        range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
        range.NumDescriptors = 1;
        std::array<D3D12_ROOT_PARAMETER, 2> parameters{};
        parameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        parameters[0].DescriptorTable.NumDescriptorRanges = 1;
        parameters[0].DescriptorTable.pDescriptorRanges = &range;
        parameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        parameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
        parameters[1].Constants.Num32BitValues = 20;
        parameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        D3D12_STATIC_SAMPLER_DESC sampler{};
        sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
        sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        sampler.MaxLOD = D3D12_FLOAT32_MAX;
        sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
        sampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        D3D12_ROOT_SIGNATURE_DESC signature{};
        signature.NumParameters = (UINT)parameters.size();
        signature.pParameters = parameters.data();
        signature.NumStaticSamplers = 1;
        signature.pStaticSamplers = &sampler;
        ComPtr<ID3DBlob> blob, error;
        check_hr(
            D3D12SerializeRootSignature(&signature, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &error),
            "Serialize eye blit signature");
        check_hr(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(),
                                             IID_PPV_ARGS(&root)),
                 "Create eye blit signature");
        const char shader[] = R"(
Texture2D image:register(t0);SamplerState imageSampler:register(s0);
struct Vertex {float4 p:SV_Position;float2 uv:TEXCOORD;};
Vertex vs(uint id:SV_VertexID) {Vertex v;float2 p=float2((id<<1)&2,id&2);
v.p=float4(p*float2(2,-2)+float2(-1,1),0,1);v.uv=p;return v;}
float4 ps(Vertex v):SV_Target {return float4(image.SampleLevel(imageSampler,v.uv,0).rgb,1);}
)";
        ComPtr<ID3DBlob> vs, ps;
        HRESULT result = D3DCompile(shader, sizeof(shader), nullptr, nullptr, nullptr, "vs",
                                    "vs_5_0", 0, 0, &vs, &error);
        if (FAILED(result) && error)
            std::printf("Shader: %s\n", (char*)error->GetBufferPointer());
        check_hr(result, "Compile eye blit vertex shader");
        check_hr(D3DCompile(shader, sizeof(shader), nullptr, nullptr, nullptr, "ps", "ps_5_0", 0, 0,
                            &ps, &error),
                 "Compile eye blit fragment shader");
        D3D12_GRAPHICS_PIPELINE_STATE_DESC state{};
        state.pRootSignature = root.Get();
        state.VS = {vs->GetBufferPointer(), vs->GetBufferSize()};
        state.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
        state.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        state.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
        state.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
        state.RasterizerState.DepthClipEnable = TRUE;
        state.SampleMask = UINT_MAX;
        state.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        state.NumRenderTargets = 1;
        state.RTVFormats[0] = xr.format;
        state.SampleDesc.Count = 1;
        check_hr(device->CreateGraphicsPipelineState(&state, IID_PPV_ARGS(&pipeline)),
                 "Create eye blit pipeline");
        if (xr.panel.swapchain) {
            check_hr(D3DCompile(panelPixelShader, sizeof(panelPixelShader), nullptr, nullptr,
                                nullptr, "ps", "ps_5_0", 0, 0, &ps, &error),
                     "Compile headset panel fragment shader");
            state.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
            check_hr(device->CreateGraphicsPipelineState(&state, IID_PPV_ARGS(&panelPipeline)),
                     "Create headset panel pipeline");
        }
        D3D12_DESCRIPTOR_HEAP_DESC heap{};
        heap.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        heap.NumDescriptors = 4;
        heap.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        check_hr(device->CreateDescriptorHeap(&heap, IID_PPV_ARGS(&srvHeap)),
                 "Create eye source descriptors");
        heap = {};
        heap.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        heap.NumDescriptors =
            (UINT)(xr.eyes[0].images.size() + xr.eyes[1].images.size() + xr.panel.images.size());
        check_hr(device->CreateDescriptorHeap(&heap, IID_PPV_ARGS(&rtvHeap)),
                 "Create eye target descriptors");
        rtvStride = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
        srvStride =
            device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        unsigned index = 0;
        D3D12_RENDER_TARGET_VIEW_DESC eyeView{};
        eyeView.Format = xr.format;
        eyeView.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
        for (unsigned i = 0; i < 2; ++i) {
            descriptorStart[i] = index;
            for (auto& image : xr.eyes[i].images) {
                auto h = rtvHeap->GetCPUDescriptorHandleForHeapStart();
                h.ptr += rtvStride * index++;
                device->CreateRenderTargetView(image.texture, &eyeView, h);
            }
        }
        panelDescriptorStart = index;
        for (auto& image : xr.panel.images) {
            auto h = rtvHeap->GetCPUDescriptorHandleForHeapStart();
            h.ptr += rtvStride * index++;
            device->CreateRenderTargetView(image.texture, &eyeView, h);
        }
        temporal.setup(device.Get(), xr.renderWidth, xr.renderHeight, temporalShader,
                       sizeof(temporalShader) - 1);
        width = xr.renderWidth;
        height = xr.renderHeight;
        hud.setup(device.Get(), xr.format, root.Get());
        auto hudDescriptor = srvHeap->GetCPUDescriptorHandleForHeapStart();
        hudDescriptor.ptr += 2 * srvStride;
        device->CreateShaderResourceView(hud.image(), nullptr, hudDescriptor);
    }
    void showEyeDistance(float distance) {
        hud.show(distance);
    }
    void showHorizonLock(bool on) {
        hud.showHorizonLock(on);
    }
    void showNoTasks() {
        hud.show(std::nullopt);
    }
    void resetHistory() {
        temporal.reset();
    }
    // The game can resize its own targets before the stereo hook runs.
    // Synchronize our resources independently, before selecting or jittering eyes.
    void prepareFrame(uint32_t w, uint32_t h, EyeSchedule& schedule, bool antialiasing) {
        if (width != w || height != h) {
            width = w;
            height = h;
            copies = {};
            temporal.resize(w, h);
            schedule.invalidate();
        }
        temporal.setEnabled(antialiasing);
        if (antialiasing)
            for (unsigned i = 0; i < 2; ++i)
                temporal.prepareHistory(i);
    }
    void setView(unsigned eye, const TemporalView& view) {
        temporal.setView(eye, view);
    }
    void captureDepth(unsigned eye, ID3D12GraphicsCommandList* commands, ID3D12Resource* source,
                      D3D12_RESOURCE_STATES state) {
        temporal.captureDepth(eye, commands, source, state);
    }
    void capture(unsigned eye, ID3D12GraphicsCommandList* gameCommands, ID3D12Resource* source,
                 D3D12_RESOURCE_STATES state) {
        const auto desc = source->GetDesc();
        if (desc.Width != width || desc.Height != height)
            throw std::runtime_error("Game colour target differs from VR capture extent");
        captureColor(copies[eye], gameCommands, source, state);
    }
    void captureUi(ID3D12GraphicsCommandList* gameCommands, ID3D12Resource* source) {
        const auto desc = source->GetDesc();
        if (uiCopy && (desc.Width != uiCopy->GetDesc().Width ||
                       desc.Height != uiCopy->GetDesc().Height || desc.Format != uiSourceFormat))
            uiCopy.Reset();
        uiSourceFormat = desc.Format;
        captureColor(uiCopy, gameCommands, source, D3D12_RESOURCE_STATE_RENDER_TARGET);
    }
    void captureColor(ComPtr<ID3D12Resource>& copy, ID3D12GraphicsCommandList* gameCommands,
                      ID3D12Resource* source, D3D12_RESOURCE_STATES state) {
        const auto desc = source->GetDesc();
        if (!copy) {
            D3D12_HEAP_PROPERTIES heap{};
            heap.Type = D3D12_HEAP_TYPE_DEFAULT;
            auto copyDesc = desc;
            copyDesc.Flags = D3D12_RESOURCE_FLAG_NONE;
            if (desc.Format == DXGI_FORMAT_R8G8B8A8_UNORM ||
                desc.Format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)
                copyDesc.Format = DXGI_FORMAT_R8G8B8A8_TYPELESS;
            if (desc.Format == DXGI_FORMAT_B8G8R8A8_UNORM ||
                desc.Format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB)
                copyDesc.Format = DXGI_FORMAT_B8G8R8A8_TYPELESS;
            check_hr(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &copyDesc,
                                                     D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
                                                     nullptr, IID_PPV_ARGS(&copy)),
                     "Create frame capture texture");
            std::printf("Game texture capture: %llu x %u, DXGI format %u, source state 0x%x\n",
                        desc.Width, desc.Height, desc.Format, state);
        }
        auto barriers = std::array<D3D12_RESOURCE_BARRIER, 2>{
            transition(source, state, D3D12_RESOURCE_STATE_COPY_SOURCE),
            transition(copy.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
                       D3D12_RESOURCE_STATE_COPY_DEST)};
        gameCommands->ResourceBarrier(2, barriers.data());
        gameCommands->CopyResource(copy.Get(), source);
        for (auto& b : barriers)
            std::swap(b.Transition.StateBefore, b.Transition.StateAfter);
        gameCommands->ResourceBarrier(2, barriers.data());
    }
    void drawPanel(XrBridge& xr, const PanelLayout& layout, std::optional<UiPoint> cursor,
                   bool pressed) {
        xr.acquireImage(xr.panel);
        const bool srgb = uiSourceFormat == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB ||
                          uiSourceFormat == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
        const auto format = layout.desktop || srgb ? eyeColourFormat(uiCopy.Get()) : uiSourceFormat;
        auto destination = srvHeap->GetCPUDescriptorHandleForHeapStart();
        destination.ptr += 3 * srvStride;
        createTextureView(device.Get(), uiCopy.Get(), format, destination);
        auto source = srvHeap->GetGPUDescriptorHandleForHeapStart();
        source.ptr += 3 * srvStride;
        auto target = rtvHeap->GetCPUDescriptorHandleForHeapStart();
        target.ptr += (panelDescriptorStart + xr.panel.acquired) * rtvStride;
        ID3D12DescriptorHeap* heaps[] = {srvHeap.Get()};
        commands->SetDescriptorHeaps(1, heaps);
        commands->SetPipelineState(panelPipeline.Get());
        commands->SetGraphicsRootSignature(root.Get());
        commands->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        commands->SetGraphicsRootDescriptorTable(0, source);
        const UiPoint point = cursor.value_or(UiPoint{-2, -2});
        const float constants[] = {(float)layout.pixels.width,
                                   (float)layout.pixels.height,
                                   layout.desktop ? panelInset : 0.f,
                                   (float)layout.desktop,
                                   point.x,
                                   point.y,
                                   (float)pressed,
                                   (float)!srgb,
                                   layout.crop.x,
                                   layout.crop.y,
                                   layout.crop.width,
                                   layout.crop.height};
        commands->SetGraphicsRoot32BitConstants(1, 12, constants, 0);
        const D3D12_VIEWPORT viewport{0, 0, constants[0], constants[1], 0, 1};
        const D3D12_RECT scissor{0, 0, layout.pixels.width, layout.pixels.height};
        xr.beginEyeRender(commands.Get(), xr.panel);
        commands->OMSetRenderTargets(1, &target, FALSE, nullptr);
        commands->RSSetScissorRects(1, &scissor);
        if (layout.pieces.empty()) {
            commands->RSSetViewports(1, &viewport);
            commands->DrawInstanced(3, 1, 0, 0);
        } else {
            // A rearranged HUD: each piece samples its own area of the game UI
            // into its own area of the panel; the rest stays transparent.
            const float clear[4]{};
            commands->ClearRenderTargetView(target, clear, 0, nullptr);
            for (const auto& piece : layout.pieces) {
                const D3D12_VIEWPORT area{piece.target.x * constants[0], piece.target.y * constants[1],
                                          piece.target.width * constants[0],
                                          piece.target.height * constants[1], 0, 1};
                const float crop[] = {piece.source.x, piece.source.y, piece.source.width,
                                      piece.source.height};
                commands->SetGraphicsRoot32BitConstants(1, 4, crop, 8);
                commands->RSSetViewports(1, &area);
                commands->DrawInstanced(3, 1, 0, 0);
            }
        }
        xr.endEyeRender(commands.Get(), xr.panel);
    }
    void submit(XrBridge& xr, bool stereo = true, const PanelLayout* panel = nullptr,
                std::optional<UiPoint> cursor = {}, bool pressed = false,
                std::optional<ToolBeltView> tools = {}, unsigned updatedEyes = bothEyes) {
        check_hr(allocator->Reset(), "Reset eye allocator");
        check_hr(commands->Reset(allocator.Get(), pipeline.Get()), "Reset eye commands");
        // A failed recording must leave the allocator reusable on the next frame.
        struct Recording {
            ID3D12GraphicsCommandList* list;
            ~Recording() {
                if (list)
                    list->Close();
            }
        } recording{commands.Get()};
        if (stereo)
            hud.uploadIfChanged(commands.Get(), tools);
        for (unsigned i = 0; stereo && i < 2; ++i) {
            if (!(updatedEyes & (1u << i)))
                continue;
            auto* resolved = temporal.resolve(i, commands.Get(), copies[i].Get());
            auto destination = srvHeap->GetCPUDescriptorHandleForHeapStart();
            destination.ptr += i * srvStride;
            createTextureView(device.Get(), resolved, eyeColourFormat(resolved), destination);
            ID3D12DescriptorHeap* heaps[] = {srvHeap.Get()};
            commands->SetDescriptorHeaps(1, heaps);
            commands->SetPipelineState(pipeline.Get());
            commands->SetGraphicsRootSignature(root.Get());
            commands->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            auto& eye = xr.eyes[i];
            xr.beginEyeRender(commands.Get(), eye);
            auto target = rtvHeap->GetCPUDescriptorHandleForHeapStart();
            target.ptr += (descriptorStart[i] + eye.acquired) * rtvStride;
            auto source = srvHeap->GetGPUDescriptorHandleForHeapStart();
            source.ptr += i * srvStride;
            commands->OMSetRenderTargets(1, &target, FALSE, nullptr);
            commands->SetGraphicsRootDescriptorTable(0, source);
            D3D12_VIEWPORT viewport{0, 0, (float)eye.width, (float)eye.height, 0, 1};
            D3D12_RECT scissor{0, 0, (LONG)eye.width, (LONG)eye.height};
            commands->RSSetViewports(1, &viewport);
            commands->RSSetScissorRects(1, &scissor);
            commands->DrawInstanced(3, 1, 0, 0);
            auto hudDescriptor = srvHeap->GetGPUDescriptorHandleForHeapStart();
            hudDescriptor.ptr += 2 * srvStride;
            hud.draw(commands.Get(), hudDescriptor, xr.views[i], xr.head.pose);
            xr.endEyeRender(commands.Get(), eye);
        }
        if (panel)
            drawPanel(xr, *panel, cursor, pressed);
        recording.list = nullptr;
        check_hr(commands->Close(), "Close eye blit commands");
        ID3D12CommandList* lists[] = {commands.Get()};
        queue->ExecuteCommandLists(1, lists);
        check_hr(queue->Signal(fence.Get(), ++value), "Signal game eye rendering");
        if (fence->GetCompletedValue() < value) {
            check_hr(fence->SetEventOnCompletion(value, event), "Wait for game eye rendering");
            if (WaitForSingleObject(event, 10000) != WAIT_OBJECT_0)
                throw std::runtime_error("Game VR GPU timeout");
        }
    }
    ~EyeTransfer() {
        if (event)
            CloseHandle(event);
    }
};
} // namespace dtvr
