#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define XR_USE_PLATFORM_WIN32
#define XR_USE_GRAPHICS_API_D3D12
#define XR_USE_GRAPHICS_API_D3D11
#define XR_NO_PROTOTYPES
#include <windows.h>
#include <d3d12.h>
#include <d3d11.h>
#include <d3d11_1.h>
#include <d3d11on12.h>
#include <cstdlib>
#include <dxgi1_4.h>
#include <wrl/client.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>
#include "tracking_origin.hpp"
#include "render_performance.hpp"

namespace dtvr {
using Microsoft::WRL::ComPtr;
inline void check_hr(HRESULT result, const char* operation) {
    if (FAILED(result)) {
        char buffer[256];
        std::snprintf(buffer, sizeof(buffer), "%s failed: HRESULT 0x%08lx", operation,
                      (unsigned long)result);
        throw std::runtime_error(buffer);
    }
}
inline void check_xr(XrResult result, const char* operation) {
    if (XR_FAILED(result)) {
        char buffer[256];
        std::snprintf(buffer, sizeof(buffer), "%s failed: XrResult %d", operation, (int)result);
        throw std::runtime_error(buffer);
    }
}
#define DT_XR_FUNCTIONS(F)                                                                         \
    F(xrDestroyInstance)                                                                           \
    F(xrGetInstanceProperties)                                                                     \
    F(xrGetSystem)                                                                                 \
    F(xrGetSystemProperties)                                                                       \
    F(xrCreateSession)                                                                             \
    F(xrDestroySession)                                                                            \
    F(xrEnumerateViewConfigurationViews)                                                           \
    F(xrCreateReferenceSpace)                                                                      \
    F(xrDestroySpace)                                                                              \
    F(xrEnumerateSwapchainFormats)                                                                 \
    F(xrCreateSwapchain)                                                                           \
    F(xrEnumerateSwapchainImages)                                                                  \
    F(xrDestroySwapchain)                                                                          \
    F(xrPollEvent)                                                                                 \
    F(xrBeginSession)                                                                              \
    F(xrEndSession)                                                                                \
    F(xrRequestExitSession)                                                                        \
    F(xrWaitFrame)                                                                                 \
    F(xrBeginFrame)                                                                                \
    F(xrLocateViews)                                                                               \
    F(xrLocateSpace)                                                                               \
    F(xrAcquireSwapchainImage)                                                                     \
    F(xrWaitSwapchainImage)                                                                        \
    F(xrReleaseSwapchainImage)                                                                     \
    F(xrEndFrame)

inline D3D12_RESOURCE_BARRIER transition(ID3D12Resource* resource, D3D12_RESOURCE_STATES before,
                                         D3D12_RESOURCE_STATES after) {
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = resource;
    barrier.Transition.StateBefore = before;
    barrier.Transition.StateAfter = after;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    return barrier;
}

struct Eye {
    XrSwapchain swapchain = XR_NULL_HANDLE;
    uint32_t width = 0, height = 0, acquired = 0, runtimeAcquired = 0;
    bool ready = false;
    std::vector<XrSwapchainImageD3D12KHR> images;
    std::vector<XrSwapchainImageD3D11KHR> images11;
    ComPtr<ID3D12Resource> interopTarget;
    ComPtr<ID3D11Resource> wrappedTarget;
};

// Eye rendering and D3D11On12 copies use the same direct queue. A failed
// wait retires this fence with the session, including any late event signal.
class FrameFence {
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<ID3D12Fence> fence;
    HANDLE event = nullptr;
    uint64_t value = 0;
    bool pending = false, signaled = false;

  public:
    FrameFence() = default;
    FrameFence(const FrameFence&) = delete;
    FrameFence& operator=(const FrameFence&) = delete;
    ~FrameFence() {
        if (event)
            CloseHandle(event);
    }
    void setup(ID3D12Device* device, ID3D12CommandQueue* direct) {
        queue = direct;
        check_hr(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)),
                 "Create VR frame fence");
        event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!event)
            throw std::runtime_error("Create VR frame fence event failed");
    }
    bool inFlight() const {
        return pending;
    }
    HRESULT markSubmitted() {
        pending = true;
        const auto result = queue->Signal(fence.Get(), ++value);
        signaled = SUCCEEDED(result);
        return result;
    }
    void wait(DWORD timeout = 10000) {
        check_hr(markSubmitted(), "Signal VR frame");
        auto completed = fence->GetCompletedValue();
        if (completed < value) {
            check_hr(fence->SetEventOnCompletion(value, event), "Wait for VR frame");
            if (WaitForSingleObject(event, timeout) != WAIT_OBJECT_0)
                throw std::runtime_error("VR frame GPU wait failed or timed out");
            completed = fence->GetCompletedValue();
        }
        if (completed == UINT64_MAX || completed < value)
            throw std::runtime_error("GPU did not complete VR frame");
        pending = false;
    }
    bool safeToDestroy() {
        if (!pending)
            return true;
        // UINT64_MAX indicates device removal. It permits teardown only.
        if (fence->GetCompletedValue() >= value)
            return true;
        if (!signaled)
            signaled = SUCCEEDED(queue->Signal(fence.Get(), value));
        return false;
    }
};

// Standard OpenXR loader, native Windows or Proton on Linux.
// The loader is an unmodified, pinned Khronos redistributable.
class XrBridge {
  public:
    HMODULE loader = nullptr;
    PFN_xrGetInstanceProcAddr getProc = nullptr;
#define DT_FIELD(name) PFN_##name name = nullptr;
    DT_XR_FUNCTIONS(DT_FIELD)
#undef DT_FIELD
    XrInstance instance = XR_NULL_HANDLE;
    XrSystemId system = XR_NULL_SYSTEM_ID;
    XrSession session = XR_NULL_HANDLE;
    XrSpace localSpace = XR_NULL_HANDLE, headSpace = XR_NULL_HANDLE;
    std::array<Eye, 2> eyes;
    Eye panel;
    XrSystemGraphicsProperties graphicsProperties{};
    std::array<XrView, 2> views{{{XR_TYPE_VIEW}, {XR_TYPE_VIEW}}};
    std::array<XrView, 2> submittedViews{};
    XrFrameState frame{XR_TYPE_FRAME_STATE};
    XrSpaceLocation head{XR_TYPE_SPACE_LOCATION};
    XrViewStateFlags viewStateFlags = 0;
    TrackingOrigin trackingOrigin;
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    XrGraphicsRequirementsD3D12KHR requirements{XR_TYPE_GRAPHICS_REQUIREMENTS_D3D12_KHR};
    bool useD3D11 = false;
    bool tryUnspecifiedAdapter = false;
    uint32_t renderWidth = 0, renderHeight = 0;
    ComPtr<ID3D11Device> device11;
    ComPtr<ID3D11DeviceContext> context11;
    ComPtr<ID3D11On12Device> on12;
    ComPtr<ID3D11Query> interopQuery;
    FrameFence gpu;
    bool sharedCopyPending = false;
    bool running = false, quit = false, visible = false, frameBegun = false;
    bool stereoReady = false, headFromEyes = false;
    bool focused = false, picoControllerProfile = false, eyeGazeSupported = false;
    double waitMilliseconds = 0;
    uint64_t frameCount = 0;

    template <class T> void resolve(const char* name, T& pointer, XrInstance handle) {
        check_xr(getProc(handle, name, reinterpret_cast<PFN_xrVoidFunction*>(&pointer)), name);
        if (!pointer)
            throw std::runtime_error(std::string("Missing OpenXR function: ") + name);
    }
    void prepare(const wchar_t* loaderPath, bool requestGaze = false) {
        loader = LoadLibraryW(loaderPath);
        if (!loader)
            throw std::runtime_error("Cannot load the Khronos openxr_loader.dll (Win32 " +
                                     std::to_string(GetLastError()) + ")");
        getProc = reinterpret_cast<PFN_xrGetInstanceProcAddr>(
            GetProcAddress(loader, "xrGetInstanceProcAddr"));
        if (!getProc)
            throw std::runtime_error("OpenXR loader has no xrGetInstanceProcAddr");
        PFN_xrEnumerateInstanceExtensionProperties enumerate = nullptr;
        PFN_xrCreateInstance create = nullptr;
        resolve("xrEnumerateInstanceExtensionProperties", enumerate, XR_NULL_HANDLE);
        resolve("xrCreateInstance", create, XR_NULL_HANDLE);
        uint32_t count = 0;
        check_xr(enumerate(nullptr, 0, &count, nullptr), "Enumerate OpenXR extensions");
        std::vector<XrExtensionProperties> extensions(count, {XR_TYPE_EXTENSION_PROPERTIES});
        check_xr(enumerate(nullptr, count, &count, extensions.data()), "Read OpenXR extensions");
        bool d3d12 = std::any_of(extensions.begin(), extensions.end(), [](const auto& e) {
            return std::strcmp(e.extensionName, XR_KHR_D3D12_ENABLE_EXTENSION_NAME) == 0;
        });
        const bool d3d11 = std::any_of(extensions.begin(), extensions.end(), [](const auto& e) {
            return std::strcmp(e.extensionName, XR_KHR_D3D11_ENABLE_EXTENSION_NAME) == 0;
        });
        const char* graphics = std::getenv("DIRTTOWN_VR_GRAPHICS");
        useD3D11 = graphics && std::strcmp(graphics, "d3d11") == 0;
        if (!graphics || std::strcmp(graphics, "auto") == 0)
            useD3D11 = !d3d12 && d3d11;
        if ((useD3D11 && !d3d11) || (!useD3D11 && !d3d12))
            throw std::runtime_error(
                "Runtime lacks the selected D3D12/D3D11 OpenXR graphics binding. Try another graphics mode or runtime.");
        std::vector<const char*> enabled{useD3D11 ? XR_KHR_D3D11_ENABLE_EXTENSION_NAME
                                                  : XR_KHR_D3D12_ENABLE_EXTENSION_NAME};
        picoControllerProfile =
            std::any_of(extensions.begin(), extensions.end(), [](const auto& e) {
                return std::strcmp(e.extensionName, XR_BD_CONTROLLER_INTERACTION_EXTENSION_NAME) ==
                       0;
            });
        if (picoControllerProfile)
            enabled.push_back(XR_BD_CONTROLLER_INTERACTION_EXTENSION_NAME);
        const bool gazeExtension = requestGaze &&
            std::any_of(extensions.begin(), extensions.end(), [](const auto& extension) {
                return std::strcmp(extension.extensionName,
                                   XR_EXT_EYE_GAZE_INTERACTION_EXTENSION_NAME) == 0;
            });
        if (gazeExtension)
            enabled.push_back(XR_EXT_EYE_GAZE_INTERACTION_EXTENSION_NAME);
        XrInstanceCreateInfo info{XR_TYPE_INSTANCE_CREATE_INFO};
        std::strcpy(info.applicationInfo.applicationName, "Dirt Town VR prototype");
        info.applicationInfo.applicationVersion = 1;
        std::strcpy(info.applicationInfo.engineName, "DirtTownMod");
        info.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0);
        info.enabledExtensionCount = (uint32_t)enabled.size();
        info.enabledExtensionNames = enabled.data();
        check_xr(create(&info, &instance), "Create OpenXR instance");
#define DT_RESOLVE(name) resolve(#name, name, instance);
        DT_XR_FUNCTIONS(DT_RESOLVE)
#undef DT_RESOLVE
        XrInstanceProperties properties{XR_TYPE_INSTANCE_PROPERTIES};
        check_xr(xrGetInstanceProperties(instance, &properties), "Read runtime");
        std::printf("OpenXR runtime: %s %u.%u.%u\n", properties.runtimeName,
                    (unsigned)XR_VERSION_MAJOR(properties.runtimeVersion),
                    (unsigned)XR_VERSION_MINOR(properties.runtimeVersion),
                    (unsigned)XR_VERSION_PATCH(properties.runtimeVersion));
        XrSystemGetInfo systemInfo{XR_TYPE_SYSTEM_GET_INFO};
        systemInfo.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
        check_xr(xrGetSystem(instance, &systemInfo, &system), "Find connected headset");
        XrSystemProperties systemProperties{XR_TYPE_SYSTEM_PROPERTIES};
        XrSystemEyeGazeInteractionPropertiesEXT gaze{
            XR_TYPE_SYSTEM_EYE_GAZE_INTERACTION_PROPERTIES_EXT};
        if (gazeExtension)
            systemProperties.next = &gaze;
        check_xr(xrGetSystemProperties(instance, system, &systemProperties), "Read headset");
        eyeGazeSupported = gaze.supportsEyeGazeInteraction == XR_TRUE;
        graphicsProperties = systemProperties.graphicsProperties;
        std::printf("Headset: %s; orientation tracking %u; position tracking %u\n",
                    systemProperties.systemName,
                    systemProperties.trackingProperties.orientationTracking,
                    systemProperties.trackingProperties.positionTracking);
        if (useD3D11) {
            PFN_xrGetD3D11GraphicsRequirementsKHR get = nullptr;
            resolve("xrGetD3D11GraphicsRequirementsKHR", get, instance);
            XrGraphicsRequirementsD3D11KHR req{XR_TYPE_GRAPHICS_REQUIREMENTS_D3D11_KHR};
            check_xr(get(instance, system, &req), "D3D11 graphics requirements");
            requirements.adapterLuid = req.adapterLuid;
            requirements.minFeatureLevel = req.minFeatureLevel;
        } else {
            PFN_xrGetD3D12GraphicsRequirementsKHR get = nullptr;
            resolve("xrGetD3D12GraphicsRequirementsKHR", get, instance);
            check_xr(get(instance, system, &requirements), "D3D12 graphics requirements");
        }
        std::printf("OpenXR graphics: %s; required GPU %08lx:%08lx, feature level 0x%x\n",
                    useD3D11 ? "D3D11 interoperability" : "D3D12",
                    (unsigned long)requirements.adapterLuid.HighPart,
                    (unsigned long)requirements.adapterLuid.LowPart,
                    (unsigned)requirements.minFeatureLevel);
        // SteamVR/OpenXR 2.18.4 can report success with an all-zero D3D12
        // LUID. In that case let session creation validate the actual device.
        tryUnspecifiedAdapter =
            !useD3D11 && std::strcmp(properties.runtimeName, "SteamVR/OpenXR") == 0 &&
            requirements.adapterLuid.HighPart == 0 && requirements.adapterLuid.LowPart == 0;
    }
    D3D_FEATURE_LEVEL minimumD3D12Level() const {
        // A D3D11 runtime can request 10_0, but our renderer always uses D3D12.
        return std::max(D3D_FEATURE_LEVEL_11_0, requirements.minFeatureLevel);
    }
    void bind(ID3D12Device* device, ID3D12CommandQueue* queue, float resolutionScale = 0.5f) {
        gpu.setup(device, queue);
        const auto actual = device->GetAdapterLuid();
        if (tryUnspecifiedAdapter)
            std::printf(
                "SteamVR reported a zero D3D12 adapter ID. Trying GPU %08lx:%08lx for the session.\n",
                (unsigned long)actual.HighPart, (unsigned long)actual.LowPart);
        else if (actual.HighPart != requirements.adapterLuid.HighPart ||
                 actual.LowPart != requirements.adapterLuid.LowPart)
            throw std::runtime_error(
                "Game and OpenXR runtime use different GPUs. Select the same GPU for the game and VR runtime, then restart.");
        const auto minimum = minimumD3D12Level();
        D3D12_FEATURE_DATA_FEATURE_LEVELS levels{};
        levels.NumFeatureLevels = 1;
        levels.pFeatureLevelsRequested = &minimum;
        check_hr(device->CheckFeatureSupport(D3D12_FEATURE_FEATURE_LEVELS, &levels, sizeof(levels)),
                 "Check OpenXR GPU feature level");
        if (levels.MaxSupportedFeatureLevel < minimum)
            throw std::runtime_error("Game GPU does not meet the OpenXR feature level requirement");
        XrGraphicsBindingD3D12KHR binding{XR_TYPE_GRAPHICS_BINDING_D3D12_KHR};
        binding.device = device;
        binding.queue = queue;
        XrGraphicsBindingD3D11KHR binding11{XR_TYPE_GRAPHICS_BINDING_D3D11_KHR};
        if (useD3D11) {
            createD3D11Interop(device, queue);
            binding11.device = device11.Get();
        }
        XrSessionCreateInfo info{XR_TYPE_SESSION_CREATE_INFO};
        info.next =
            useD3D11 ? static_cast<const void*>(&binding11) : static_cast<const void*>(&binding);
        info.systemId = system;
        check_xr(xrCreateSession(instance, &info, &session), "Create OpenXR graphics session");
        XrReferenceSpaceCreateInfo space{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
        space.poseInReferenceSpace.orientation.w = 1;
        space.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
        check_xr(xrCreateReferenceSpace(session, &space, &localSpace), "Create local space");
        space.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW;
        check_xr(xrCreateReferenceSpace(session, &space, &headSpace), "Create head space");
        uint32_t count = 0;
        check_xr(xrEnumerateSwapchainFormats(session, 0, &count, nullptr), "Enumerate eye formats");
        std::vector<int64_t> formats(count);
        check_xr(xrEnumerateSwapchainFormats(session, count, &count, formats.data()),
                 "Read eye formats");
        for (auto candidate : {DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, DXGI_FORMAT_B8G8R8A8_UNORM_SRGB,
                               DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_B8G8R8A8_UNORM}) {
            if (std::find(formats.begin(), formats.end(), (int64_t)candidate) != formats.end()) {
                format = candidate;
                break;
            }
        }
        if (format == DXGI_FORMAT_UNKNOWN)
            throw std::runtime_error("No supported OpenXR eye texture format");
        check_xr(xrEnumerateViewConfigurationViews(instance, system,
                                                   XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 0,
                                                   &count, nullptr),
                 "Enumerate stereo views");
        if (count != 2)
            throw std::runtime_error("Expected two stereo views");
        std::array<XrViewConfigurationView, 2> configurations{
            {{XR_TYPE_VIEW_CONFIGURATION_VIEW}, {XR_TYPE_VIEW_CONFIGURATION_VIEW}}};
        check_xr(xrEnumerateViewConfigurationViews(instance, system,
                                                   XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 2,
                                                   &count, configurations.data()),
                 "Read stereo views");
        for (unsigned i = 0; i < 2; ++i) {
            auto& eye = eyes[i];
            const auto& c = configurations[i];
            const uint32_t maxWidth = std::min(c.maxImageRectWidth, 16384u),
                           maxHeight = std::min(c.maxImageRectHeight, 16384u);
            if (!maxWidth || !maxHeight)
                throw std::runtime_error("Runtime reported invalid maximum eye dimensions");
            eye.width =
                std::clamp((uint32_t)(c.recommendedImageRectWidth * resolutionScale), 1u, maxWidth);
            eye.height = std::clamp((uint32_t)(c.recommendedImageRectHeight * resolutionScale), 1u,
                                    maxHeight);
            renderWidth = std::max(renderWidth, eye.width);
            renderHeight = std::max(renderHeight, eye.height);
            std::printf("Eye %u: recommended %ux%u, test %ux%u\n", i, c.recommendedImageRectWidth,
                        c.recommendedImageRectHeight, eye.width, eye.height);
            createColorSwapchain(device, eye);
        }
        std::printf(
            "OpenXR stereo ready; common game render extent %ux%u, per-eye swapchains retained\n",
            renderWidth, renderHeight);
    }
    void createPanel(ID3D12Device* device) {
        panel.width = std::min(graphicsProperties.maxSwapchainImageWidth, 2560u);
        panel.height = std::min(graphicsProperties.maxSwapchainImageHeight, 1600u);
        if (!panel.width || !panel.height)
            throw std::runtime_error("Runtime reported invalid UI layer dimensions");
        createColorSwapchain(device, panel);
    }
    void discardPanel() {
        if (panel.swapchain)
            xrDestroySwapchain(panel.swapchain);
        panel = {};
    }
    void createColorSwapchain(ID3D12Device* device, Eye& target) {
        uint32_t count = 0;
        XrSwapchainCreateInfo swap{XR_TYPE_SWAPCHAIN_CREATE_INFO};
        swap.usageFlags =
            XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
        swap.format = format;
        swap.sampleCount = 1;
        swap.width = target.width;
        swap.height = target.height;
        swap.faceCount = 1;
        swap.arraySize = 1;
        swap.mipCount = 1;
        check_xr(xrCreateSwapchain(session, &swap, &target.swapchain), "Create color swapchain");
        check_xr(xrEnumerateSwapchainImages(target.swapchain, 0, &count, nullptr),
                 "Enumerate color images");
        if (useD3D11) {
            target.images11.resize(count, {XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR});
            check_xr(xrEnumerateSwapchainImages(
                         target.swapchain, count, &count,
                         reinterpret_cast<XrSwapchainImageBaseHeader*>(target.images11.data())),
                     "Read D3D11 color images");
            createInteropTarget(device, target);
        } else {
            target.images.resize(count, {XR_TYPE_SWAPCHAIN_IMAGE_D3D12_KHR});
            check_xr(xrEnumerateSwapchainImages(
                         target.swapchain, count, &count,
                         reinterpret_cast<XrSwapchainImageBaseHeader*>(target.images.data())),
                     "Read D3D12 color images");
        }
    }
    void poll() {
        XrEventDataBuffer event{XR_TYPE_EVENT_DATA_BUFFER};
        XrResult result;
        while ((result = xrPollEvent(instance, &event)) == XR_SUCCESS) {
            if (event.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
                auto state = reinterpret_cast<XrEventDataSessionStateChanged*>(&event)->state;
                std::printf("Session state: %d\n", (int)state);
                if (state != XR_SESSION_STATE_VISIBLE && state != XR_SESSION_STATE_FOCUSED)
                    trackingOrigin.reset();
                if (state == XR_SESSION_STATE_FOCUSED && !focused)
                    trackingOrigin.reset();
                visible = state == XR_SESSION_STATE_VISIBLE || state == XR_SESSION_STATE_FOCUSED;
                focused = state == XR_SESSION_STATE_FOCUSED;
                if (state == XR_SESSION_STATE_READY && !running) {
                    XrSessionBeginInfo begin{XR_TYPE_SESSION_BEGIN_INFO};
                    begin.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
                    check_xr(xrBeginSession(session, &begin), "Begin VR session");
                    running = true;
                } else if (state == XR_SESSION_STATE_STOPPING && running) {
                    check_xr(xrEndSession(session), "End VR session");
                    running = false;
                } else if (state == XR_SESSION_STATE_EXITING ||
                           state == XR_SESSION_STATE_LOSS_PENDING)
                    quit = true;
            } else if (event.type == XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING) {
                const auto& change =
                    *reinterpret_cast<XrEventDataReferenceSpaceChangePending*>(&event);
                if (change.session == session &&
                    change.referenceSpaceType == XR_REFERENCE_SPACE_TYPE_LOCAL) {
                    trackingOrigin.spaceChangePending(change.changeTime);
                    std::printf("Local tracking origin change scheduled at %lld\n",
                                (long long)change.changeTime);
                }
            } else if (event.type == XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING)
                quit = true;
            event = {XR_TYPE_EVENT_DATA_BUFFER};
        }
        if (result != XR_EVENT_UNAVAILABLE)
            check_xr(result, "Poll VR events");
    }
    bool beginFrame() {
        stereoReady = false;
        headFromEyes = false;
        viewStateFlags = 0;
        head = {XR_TYPE_SPACE_LOCATION};
        poll();
        if (!running || quit)
            return false;
        XrFrameWaitInfo wait{XR_TYPE_FRAME_WAIT_INFO};
        const auto started = std::chrono::steady_clock::now();
        check_xr(xrWaitFrame(session, &wait, &frame), "Wait for VR frame");
        waitMilliseconds = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - started).count();
        XrFrameBeginInfo begin{XR_TYPE_FRAME_BEGIN_INFO};
        check_xr(xrBeginFrame(session, &begin), "Begin VR frame");
        frameBegun = true;
        XrViewLocateInfo locate{XR_TYPE_VIEW_LOCATE_INFO};
        locate.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
        locate.displayTime = frame.predictedDisplayTime;
        locate.space = localSpace;
        XrViewState state{XR_TYPE_VIEW_STATE};
        uint32_t count = 0;
        check_xr(xrLocateViews(session, &locate, &state, 2, &count, views.data()),
                 "Locate headset eye views");
        viewStateFlags = state.viewStateFlags;
        stereoReady = frame.shouldRender && count == views.size() &&
                      validStereoViews(views, viewStateFlags);
        const auto headResult =
            xrLocateSpace(headSpace, localSpace, frame.predictedDisplayTime, &head);
        if (XR_FAILED(headResult)) {
            if (!stereoReady || headResult == XR_ERROR_SESSION_LOST ||
                headResult == XR_ERROR_INSTANCE_LOST)
                check_xr(headResult, "Locate headset pose");
            head = {XR_TYPE_SPACE_LOCATION};
        }
        headFromEyes = stereoReady && !validHeadPose(head);
        if (headFromEyes)
            head = stereoHeadPose(views, viewStateFlags);
        if (!stereoReady)
            trackingOrigin.reset();
        return stereoReady;
    }
    bool updateTrackingOrigin() {
        return trackingOrigin.update(head, viewStateFlags, frame.predictedDisplayTime, headFromEyes);
    }
    // A failed wait or release leaves image ownership uncertain. Retire the
    // session before another frame can reuse it or retry the same release.
    void checkFrameResult(XrResult result, const char* operation) {
        if (XR_FAILED(result) || result == XR_TIMEOUT_EXPIRED) {
            quit = true;
            frameBegun = false;
            if (result == XR_TIMEOUT_EXPIRED)
                throw std::runtime_error("OpenXR image wait timed out");
            check_xr(result, operation);
        }
    }
    void acquireImage(Eye& target) {
        XrSwapchainImageAcquireInfo acquireInfo{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        check_xr(xrAcquireSwapchainImage(target.swapchain, &acquireInfo, &target.runtimeAcquired),
                 "Acquire OpenXR image");
        target.acquired = useD3D11 ? 0 : target.runtimeAcquired;
        XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
        wait.timeout = XR_INFINITE_DURATION;
        checkFrameResult(xrWaitSwapchainImage(target.swapchain, &wait), "Wait for OpenXR image");
        target.ready = true;
    }
    void acquire(unsigned mask = bothEyes) {
        for (unsigned i = 0; i < eyes.size(); ++i)
            if (mask & (1u << i))
                acquireImage(eyes[i]);
    }
    void releaseImage(Eye& target) {
        if (!target.ready)
            return;
        XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        checkFrameResult(xrReleaseSwapchainImage(target.swapchain, &release),
                         "Release OpenXR image");
        target.ready = false;
    }
    bool gpuPending() const {
        return gpu.inFlight() || sharedCopyPending;
    }
    bool safeToDestroy() {
        if (!gpu.safeToDestroy())
            return false;
        if (!sharedCopyPending)
            return true;
        BOOL done = FALSE;
        const auto status = context11->GetData(interopQuery.Get(), &done, sizeof(done), 0);
        return (status == S_OK && done) || FAILED(device11->GetDeviceRemovedReason());
    }
    void endFrame(bool stereo, const XrCompositionLayerQuad* quad = nullptr,
                  unsigned updatedEyes = bothEyes) {
        if (!frameBegun || quit || gpuPending())
            return;
        std::array<XrCompositionLayerProjectionView, 2> projections{
            {{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},
             {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}}};
        if (useD3D11 && (stereo || quad))
            copyD3D11Eyes(stereo ? updatedEyes : 0, quad != nullptr);
        for (unsigned i = 0; i < 2; ++i) {
            releaseImage(eyes[i]);
            if (stereo && (updatedEyes & (1u << i)))
                submittedViews[i] = views[i];
            auto& p = projections[i];
            p.pose = submittedViews[i].pose;
            p.fov = submittedViews[i].fov;
            p.subImage.swapchain = eyes[i].swapchain;
            p.subImage.imageRect.extent = {(int32_t)eyes[i].width, (int32_t)eyes[i].height};
        }
        releaseImage(panel);
        XrCompositionLayerProjection layer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
        layer.space = localSpace;
        layer.viewCount = 2;
        layer.views = projections.data();
        std::array<const XrCompositionLayerBaseHeader*, 2> layers{};
        XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};
        end.displayTime = frame.predictedDisplayTime;
        end.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
        if (stereo)
            layers[end.layerCount++] =
                reinterpret_cast<const XrCompositionLayerBaseHeader*>(&layer);
        if (quad)
            layers[end.layerCount++] = reinterpret_cast<const XrCompositionLayerBaseHeader*>(quad);
        end.layers = end.layerCount ? layers.data() : nullptr;
        const auto result = xrEndFrame(session, &end);
        frameBegun = false;
        checkFrameResult(result, "Submit VR frame");
        ++frameCount;
    }
    void createD3D11Interop(ID3D12Device* device, ID3D12CommandQueue* queue) {
        // D3D11CreateDevice already links D3D11.dll, which also exports this entry point.
        HMODULE library = GetModuleHandleW(L"d3d11.dll");
        auto create =
            library ? reinterpret_cast<PFN_D3D11ON12_CREATE_DEVICE>(
                          GetProcAddress(library, "D3D11On12CreateDevice"))
                    : nullptr;
        IUnknown* queues[] = {queue};
        D3D_FEATURE_LEVEL level;
        const char* shared = std::getenv("DIRTTOWN_VR_D3D11_INTEROP");
        const HRESULT on12Result = create && !(shared && std::strcmp(shared, "shared") == 0)
                                       ? create(device, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr,
                                                0, queues, 1, 0, &device11, &context11, &level)
                                       : E_NOTIMPL;
        if (SUCCEEDED(on12Result))
            check_hr(device11.As(&on12), "Read D3D11On12 interface");
        else {
            device11.Reset();
            context11.Reset();
            ComPtr<IDXGIFactory4> factory;
            ComPtr<IDXGIAdapter> adapter;
            check_hr(CreateDXGIFactory1(IID_PPV_ARGS(&factory)),
                     "Find shared-texture DXGI factory");
            check_hr(factory->EnumAdapterByLuid(device->GetAdapterLuid(), IID_PPV_ARGS(&adapter)),
                     "Find game GPU for D3D11");
            check_hr(D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr,
                                       D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0,
                                       D3D11_SDK_VERSION, &device11, &level, &context11),
                     "Create shared-texture D3D11 fallback device");
            D3D11_QUERY_DESC query{D3D11_QUERY_EVENT, 0};
            check_hr(device11->CreateQuery(&query, &interopQuery), "Create D3D11 completion query");
        }
        std::printf("D3D11 transfer backend: %s\n", on12 ? "D3D11On12" : "shared NT textures");
    }
    void createInteropTarget(ID3D12Device* device, Eye& eye) {
        D3D12_RESOURCE_DESC desc{};
        desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        desc.Width = eye.width;
        desc.Height = eye.height;
        desc.DepthOrArraySize = 1;
        desc.MipLevels = 1;
        desc.Format = format;
        desc.SampleDesc.Count = 1;
        desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
        if (!on12)
            desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_SIMULTANEOUS_ACCESS;
        D3D12_HEAP_PROPERTIES heap{};
        heap.Type = D3D12_HEAP_TYPE_DEFAULT;
        check_hr(device->CreateCommittedResource(
                     &heap, on12 ? D3D12_HEAP_FLAG_NONE : D3D12_HEAP_FLAG_SHARED, &desc,
                     D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&eye.interopTarget)),
                 "Create D3D11 interop eye target");
        if (on12) {
            D3D11_RESOURCE_FLAGS flags{};
            check_hr(on12->CreateWrappedResource(
                         eye.interopTarget.Get(), &flags, D3D12_RESOURCE_STATE_COPY_SOURCE,
                         D3D12_RESOURCE_STATE_COMMON, IID_PPV_ARGS(&eye.wrappedTarget)),
                     "Wrap eye for D3D11 runtime");
        } else {
            HANDLE shared = nullptr;
            check_hr(device->CreateSharedHandle(eye.interopTarget.Get(), nullptr, GENERIC_ALL,
                                                nullptr, &shared),
                     "Share D3D12 eye texture");
            ComPtr<ID3D11Device1> device1;
            HRESULT result = device11.As(&device1);
            if (SUCCEEDED(result))
                result = device1->OpenSharedResource1(shared, IID_PPV_ARGS(&eye.wrappedTarget));
            CloseHandle(shared);
            check_hr(
                result,
                "Open shared D3D12 eye in D3D11. This driver/Proton may not support graphics interoperability");
        }
        eye.images.resize(1, {XR_TYPE_SWAPCHAIN_IMAGE_D3D12_KHR});
        eye.images[0].texture = eye.interopTarget.Get();
    }
    // Native OpenXR colour images arrive and leave in RENDER_TARGET. Only
    // the private D3D11 interop textures need barriers around the eye draw.
    void beginEyeRender(ID3D12GraphicsCommandList* commands, const Eye& eye) const {
        if (eye.interopTarget) {
            auto barrier = transition(eye.interopTarget.Get(), D3D12_RESOURCE_STATE_COMMON,
                                      D3D12_RESOURCE_STATE_RENDER_TARGET);
            commands->ResourceBarrier(1, &barrier);
        }
    }
    void endEyeRender(ID3D12GraphicsCommandList* commands, const Eye& eye) const {
        if (eye.interopTarget) {
            const auto next = on12 ? D3D12_RESOURCE_STATE_COPY_SOURCE : D3D12_RESOURCE_STATE_COMMON;
            auto barrier = transition(eye.interopTarget.Get(), D3D12_RESOURCE_STATE_RENDER_TARGET,
                                      next);
            commands->ResourceBarrier(1, &barrier);
        }
    }
    void copyD3D11Eyes(unsigned mask = bothEyes, bool ui = false) {
        const std::array<Eye*, 3> targets{(mask & 1) ? &eyes[0] : nullptr,
                                          (mask & 2) ? &eyes[1] : nullptr, ui ? &panel : nullptr};
        for (auto* target : targets) {
            if (!target)
                continue;
            auto& eye = *target;
            ID3D11Resource* resource = eye.wrappedTarget.Get();
            if (on12)
                on12->AcquireWrappedResources(&resource, 1);
            context11->CopyResource(eye.images11[eye.runtimeAcquired].texture, resource);
            if (on12)
                on12->ReleaseWrappedResources(&resource, 1);
        }
        if (!on12) {
            sharedCopyPending = true;
            context11->End(interopQuery.Get());
            context11->Flush();
            BOOL complete = FALSE;
            const auto started = GetTickCount64();
            while (!complete) {
                const HRESULT status =
                    context11->GetData(interopQuery.Get(), &complete, sizeof(complete), 0);
                check_hr(status, "Wait for shared-texture copy");
                if (GetTickCount64() - started > 10000)
                    throw std::runtime_error("Shared-texture D3D11 copy timed out");
                if (!complete)
                    Sleep(1);
            }
            sharedCopyPending = false;
            return;
        }
        context11->Flush();
        gpu.wait();
    }
    ~XrBridge() {
        if (session && xrDestroySession) {
            for (auto& eye : eyes)
                if (eye.swapchain && xrDestroySwapchain)
                    xrDestroySwapchain(eye.swapchain);
            if (panel.swapchain && xrDestroySwapchain)
                xrDestroySwapchain(panel.swapchain);
            if (headSpace && xrDestroySpace)
                xrDestroySpace(headSpace);
            if (localSpace && xrDestroySpace)
                xrDestroySpace(localSpace);
            xrDestroySession(session);
        }
        if (instance && xrDestroyInstance)
            xrDestroyInstance(instance);
        if (loader)
            FreeLibrary(loader);
    }
};

using Matrix = std::array<float, 16>;
inline Matrix identity() {
    return {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
}
inline Matrix multiply(const Matrix& a, const Matrix& b) {
    Matrix out{};
    for (unsigned c = 0; c < 4; ++c)
        for (unsigned r = 0; r < 4; ++r)
            for (unsigned k = 0; k < 4; ++k)
                out[c * 4 + r] += a[k * 4 + r] * b[c * 4 + k];
    return out;
}
inline Matrix viewMatrix(const XrPosef& pose) {
    auto q = pose.orientation;
    q.x = -q.x;
    q.y = -q.y;
    q.z = -q.z;
    Matrix m = identity();
    m[0] = 1 - 2 * (q.y * q.y + q.z * q.z);
    m[1] = 2 * (q.x * q.y + q.z * q.w);
    m[2] = 2 * (q.x * q.z - q.y * q.w);
    m[4] = 2 * (q.x * q.y - q.z * q.w);
    m[5] = 1 - 2 * (q.x * q.x + q.z * q.z);
    m[6] = 2 * (q.y * q.z + q.x * q.w);
    m[8] = 2 * (q.x * q.z + q.y * q.w);
    m[9] = 2 * (q.y * q.z - q.x * q.w);
    m[10] = 1 - 2 * (q.x * q.x + q.y * q.y);
    m[12] = -(m[0] * pose.position.x + m[4] * pose.position.y + m[8] * pose.position.z);
    m[13] = -(m[1] * pose.position.x + m[5] * pose.position.y + m[9] * pose.position.z);
    m[14] = -(m[2] * pose.position.x + m[6] * pose.position.y + m[10] * pose.position.z);
    return m;
}
inline Matrix projection(const XrFovf& fov, float nearZ = 0.05f, float farZ = 1000.f) {
    const float l = std::tan(fov.angleLeft), r = std::tan(fov.angleRight);
    const float d = std::tan(fov.angleDown), u = std::tan(fov.angleUp);
    Matrix m{};
    m[0] = 2 / (r - l);
    m[5] = 2 / (u - d);
    m[8] = (r + l) / (r - l);
    m[9] = (u + d) / (u - d);
    m[10] = farZ / (nearZ - farZ);
    m[11] = -1;
    m[14] = farZ * nearZ / (nearZ - farZ);
    return m;
}
} // namespace dtvr
