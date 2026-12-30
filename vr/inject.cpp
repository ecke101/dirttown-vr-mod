#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#include <MinHook.h>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <algorithm>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <memory>
#include <io.h>
#ifdef _MSC_VER
#include <intrin.h>
#define DT_CALLER _ReturnAddress()
#define DT_CALLER_STACK (static_cast<char*>(_AddressOfReturnAddress()) + sizeof(void*))
#else
#define DT_CALLER __builtin_return_address(0)
#define DT_CALLER_STACK (static_cast<char*>(__builtin_frame_address(0)) + 2 * sizeof(void*))
#endif
#include "game_math.hpp"
#include "game_builds.hpp"
#include "eye_distance.hpp"
#include "foveation.hpp"
#include "game_gpu.hpp"
#include "game_ui.hpp"
#include "xr_input.hpp"
#include "sdl_virtual_pad.hpp"
#include "horizon_lock.hpp"
#include "look_input.hpp"
#include "game_tuning.hpp"

// Resolve the loaded executable before creating any trampolines.
namespace {
uintptr_t base;
dtvr::GameBuild gameBuild{};
std::wstring outputDirectory, binaryDirectory, controlsFile;
FILE* logFile;
std::mutex logMutex;
std::atomic<unsigned> scenes{0};
thread_local unsigned sceneNumber = 0;
thread_local bool eyeActive = false;
thread_local const void* activeEyeCamera = nullptr;
thread_local unsigned primaryViews = 0, auxiliaryViews = 0;
thread_local dtvr::CameraMatrices matrices;
using Render = void (*)(void*, void*, void*, const void*, float, void*);
using Uniform = void (*)(void*, uint32_t, const void*, uint32_t);
using Resize = void (*)(void*, uint32_t, uint32_t, float);
using Projection = void* (*)(void*, const void*, float, float);
using Submit = bool (*)(void*);
using AcquireWindow = bool (*)(void*, void*, void**, uint32_t*, uint32_t*);
using DrawUi = void (*)(void*, void*, void*, void*);
using BeginRenderPass = void* (*)(void*, const dtvr::SdlColorTarget*, uint32_t, const void*);
using EndRenderPass = void (*)(void*);
using UiNewFrame = void (*)();
using Keyboard = const bool* (*)(int*);
using Analog = float (*)(void*, uint8_t, uint8_t, uint8_t, void*);
using GroupedAnalog = float (*)(void*, uint8_t, uint8_t, uint8_t, void*, int);
Render renderOriginal;
Uniform vertexOriginal, fragmentOriginal;
Resize resizeOriginal;
Projection projectionOriginal;
Submit submitOriginal;
AcquireWindow acquireWindowOriginal;
DrawUi drawUiOriginal;
BeginRenderPass beginRenderPassOriginal;
EndRenderPass endRenderPassOriginal;
UiNewFrame uiNewFrameOriginal;
UiNewFrame finalizeUiOriginal;
Keyboard keyboardOriginal;
Analog analogOriginal;
GroupedAnalog groupedAnalogOriginal;
std::unique_ptr<dtvr::XrBridge> xr;
std::unique_ptr<dtvr::EyeTransfer> transfer;
std::unique_ptr<dtvr::XrInput> controllers;
std::unique_ptr<dtvr::Foveation> foveation;
std::atomic<dtvr::Foveation*> foveationUploads{nullptr};
enum class FoveationMode { off, fixed, tracked };
FoveationMode foveationMode = FoveationMode::off;
bool foveationAvailable = false;
thread_local void* foveationCommand = nullptr;
thread_local void* foveatedPass = nullptr;
thread_local ID3D12Resource* rateImage = nullptr;
thread_local dtvr::ComPtr<ID3D12GraphicsCommandList5> rateCommands;
thread_local uint32_t foveationWidth = 0, foveationHeight = 0;
dtvr::SdlVirtualPad virtualPad;
dtvr::GameUi gameUi;
dtvr::PanelSettings panelSettings;
dtvr::GameplayHudControl gameplayHud;
thread_local dtvr::ToolBeltControl toolBelt;
thread_local std::optional<dtvr::ToolBeltView> tools;
struct WindowFrame {
    void* command = nullptr;
    void* window = nullptr;
    void* texture = nullptr;
    unsigned width = 0, height = 0;
    bool overlay = false, captureInput = false, pauseMenu = false;
    std::optional<dtvr::UiCrop> taskCrop;
    std::optional<dtvr::PanelLayout> hud;
};
struct UiDraw {
    void* data = nullptr;
    void* pass = nullptr;
    void* pipeline = nullptr;
    unsigned width = 0, height = 0;
};
thread_local WindowFrame windowFrame;
thread_local UiDraw pendingUiDraw;
thread_local bool frameDraw = false, stereoSubmitted = false;
thread_local bool taskOpen = false, f7Down = false, taskChordDown = false;
thread_local bool taskPrimaryConsumed = false;
enum class SiteJobs { unknown, empty, available };
thread_local bool taskUiRequested = false, pauseUiBuilt = false;
thread_local SiteJobs siteJobs = SiteJobs::unknown;
thread_local uint8_t* temporaryTaskVisibility = nullptr;
thread_local uint8_t savedTaskVisibility = 0;
thread_local dtvr::ControllerInput frameInput;
void* mainWindow = nullptr;
bool uiInputActive = false;
float appliedUiScale = 0.f;
std::optional<XrPosef> mainMenuPose;
void* vrRenderer = nullptr;
std::atomic<void*> pendingCommand{nullptr};
bool enabled = true;
bool vrRequested = true;
bool controllersRequested = true;
bool debugInput = false;
float resolutionScale = 0.75f;
ULONGLONG retryAfter = 0;
void* anchorWorld = nullptr;
uint64_t anchorEntity = 0;
dtvr::VrHotkeys hotkeys;
bool antialiasing = false;
bool alternateEyes = false, autoResolution = false;
// F8 toggles this on the frame thread while the renderer reads it.
std::atomic<bool> horizonLock{false};
bool horizonActive = false, f8Down = false;
dtvr::HorizonOffset horizon;
dtvr::LookInputMonitor lookInput;
dtvr::EyeSchedule eyeSchedule;
dtvr::DynamicResolution dynamicResolution;
thread_local unsigned updatedEyes = 0;
std::chrono::steady_clock::time_point lastStereo;
template <class T> T& at(void* p, size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}
template <class... T> void log(const char* format, T... args) {
    std::lock_guard<std::mutex> guard(logMutex);
    if (logFile) {
        std::fprintf(logFile, format, args...);
        std::fputc('\n', logFile);
        std::fflush(logFile);
    }
}
const bool* keyboardHook(int* count) {
    int length = 0;
    const bool* physical = keyboardOriginal(&length);
    if (count)
        *count = length;
    const auto keys = virtualPad.snapshot().keys;
    if (!physical || !keys || length > 512 || length < 0)
        return physical;
    thread_local std::array<bool, 512> combined;
    std::copy(physical, physical + length, combined.begin());
    for (unsigned i = 0; i < 64 && i < (unsigned)length; ++i)
        if (keys & (uint64_t(1) << i))
            combined[i] = true;
    return combined.data();
}
float routeVehicleAnalog(float native, uint8_t channel, uint8_t device, uint8_t context) {
    if (device != 1 || channel < 4 || channel > 11 || channel == 8 || channel == 9)
        return native;
    const auto state = virtualPad.snapshot();
    const float result = dtvr::vehicleAnalogControl(state, channel, device, native);
    if (debugInput && result != native) {
        thread_local std::array<ULONGLONG, 12> previous{};
        const auto now = GetTickCount64();
        if (now - previous[channel] >= 1000) {
            log("VR %s analog: channel=%u context=%u native=%.3f routed=%.3f",
                state.directLoader ? "loader" : "dozer", channel, context, native, result);
            previous[channel] = now;
        }
    }
    return result;
}
float analogHook(void* input, uint8_t channel, uint8_t device, uint8_t context, void* source) {
    return routeVehicleAnalog(analogOriginal(input, channel, device, context, source), channel,
                              device, context);
}
float groupedAnalogHook(void* input, uint8_t channel, uint8_t device, uint8_t context, void* source,
                        int group) {
    return routeVehicleAnalog(groupedAnalogOriginal(input, channel, device, context, source, group),
                              channel, device, context);
}
struct ControlContext {
    bool onFoot = false, seated = false, dozer = false, loader = false, gradeHold = false,
         tiltLocked = false;
};
void* playerMachine(void* world) {
    const auto& layout = gameBuild.layout;
    // The full game's two fields start on a four-byte boundary.
    const auto index = at<int32_t>(world, layout.playerEntity);
    if (index < 0 || at<uint32_t>(world, layout.playerEntity + 4) != 2)
        return nullptr;
    if (layout.countedVectors) {
        const auto& machines = at<dtvr::CountedVector<void*>>(world, layout.machines);
        return static_cast<size_t>(index) < machines.count() ? machines.first[index] : nullptr;
    }
    auto* begin = at<void**>(world, layout.machines);
    auto* end = at<void**>(world, layout.machines + 8);
    const uintptr_t first = (uintptr_t)begin, last = (uintptr_t)end;
    if (!first || last < first || static_cast<uint32_t>(index) >= (last - first) / sizeof(void*))
        return nullptr;
    return begin[index];
}
bool playerOnFoot(void* world) {
    // Walking avatars also live in the machine array.
    return playerMachine(world) &&
           reinterpret_cast<bool (*)(void*)>(base + gameBuild.onFoot)(world);
}
ControlContext controlContext(void* world) {
    ControlContext context;
    const auto& layout = gameBuild.layout;
    void* machine = playerMachine(world);
    if (!machine)
        return context;
    context.onFoot = playerOnFoot(world);
    context.seated = !context.onFoot;
    auto findLoader = reinterpret_cast<void* (*)(void*, void*)>(base + gameBuild.findLoader);
    if (at<void*>(world, layout.loaderCollection) &&
        at<void*>(world, layout.secondLoaderCollection))
        context.loader = findLoader(world, machine) != nullptr;
    if (!at<void*>(world, layout.dozerCollection))
        return context;
    auto findDozer = reinterpret_cast<void* (*)(void*, void*)>(base + gameBuild.findDozer);
    if (void* dozer = findDozer(world, machine)) {
        context.dozer = true;
        auto* state = gameBuild.edition == dtvr::GameEdition::full ? machine : dozer;
        context.gradeHold = at<uint8_t>(state, layout.gradeHold) != 0;
        context.tiltLocked = at<uint8_t>(state, layout.tiltLocked) != 0;
    }
    return context;
}
dtvr::ToolBeltView selectBeltTool(void* world, int step) {
    const bool full = gameBuild.edition == dtvr::GameEdition::full;
    const auto& equipped = at<int32_t>(world, gameBuild.layout.equippedTool);
    const dtvr::ToolBeltView current{full, equipped};
    if (step) {
        // Walk visible slots in order and let the game apply its normal equip rules.
        const auto select = base + gameBuild.selectTool;
        for (int i = 1; i < dtvr::toolSlotCount(current) && equipped == current.equipped; ++i) {
            const int next = dtvr::nextTool(current, step * i);
            if (full)
                reinterpret_cast<void (*)(void*, int, int)>(select)(world, next, 0);
            else
                reinterpret_cast<void (*)(void*, int)>(select)(world, next);
        }
        if (debugInput)
            log("VR tool belt: %s (%d -> %d)", step > 0 ? "next" : "previous", current.equipped,
                equipped);
    }
    return {full, equipped};
}

bool gameUiFocused(const dtvr::PanelLayout* panel = nullptr) {
    const auto* context = *reinterpret_cast<void**>(base + gameBuild.guiContext);
    return windowFrame.captureInput ||
           dtvr::uiCapturesInput(context, pauseUiBuilt || windowFrame.pauseMenu, panel);
}

void updateControllers(bool active, void* world) {
    if (!active || !controllers || uiInputActive || gameUiFocused()) {
        toolBelt = {};
        tools.reset();
        virtualPad.neutral();
        return;
    }
    try {
        auto input = frameInput;
        if (taskPrimaryConsumed)
            input.hands[controllers->settings.swapHands ? 0 : 1].primary = false;
        const auto context = controlContext(world);
        input.seated = context.seated;
        input.dozer = context.dozer;
        input.loader = context.loader;
        input.directDozerSticks = gameBuild.directDozerSticks;
        auto pad = dtvr::mapControllers(input, controllers->settings);
        const int toolStep = toolBelt.update(input, controllers->settings, context.onFoot, pad);
        if (toolBelt.visible())
            tools = selectBeltTool(world, toolStep);
        else
            tools.reset();
        virtualPad.publish(pad);
        static ULONGLONG last = 0;
        static uint32_t previousButtons = UINT32_MAX;
        static uint64_t previousKeys = UINT64_MAX;
        static unsigned previousContext = UINT_MAX;
        const unsigned contextBits = context.seated | (context.dozer << 1) |
                                     (context.gradeHold << 2) | (context.tiltLocked << 3) |
                                     (context.loader << 4);
        const auto now = GetTickCount64();
        if (contextBits != previousContext)
            log("Control context: seated=%d dozer=%d loader=%d grade-hold=%d", context.seated,
                context.dozer, context.loader, context.gradeHold);
        uint32_t buttons = 0;
        for (unsigned i = 0; i < pad.buttons.size(); ++i)
            if (pad.buttons[i])
                buttons |= 1u << i;
        if (debugInput && (now - last >= 1000 || buttons != previousButtons ||
                           pad.keys != previousKeys || contextBits != previousContext)) {
            log("VR controls: focused=%d active=%d/%d axes=%d,%d,%d,%d,%d,%d buttons=%04x keys=%llx grip=%.2f/%.2f seated=%d dozer=%d grade-hold=%d tilt-lock=%d",
                input.focused, input.hands[0].active, input.hands[1].active, pad.axes[0],
                pad.axes[1], pad.axes[2], pad.axes[3], pad.axes[4], pad.axes[5], buttons,
                (unsigned long long)pad.keys, input.hands[0].grip, input.hands[1].grip,
                context.seated, context.dozer, context.gradeHold, context.tiltLocked);
            last = now;
            previousButtons = buttons;
            previousKeys = pad.keys;
            previousContext = contextBits;
        }
        previousContext = contextBits;
    } catch (const std::exception& e) {
        toolBelt = {};
        tools.reset();
        virtualPad.neutral();
        log("VR controller input error: %s", e.what());
    }
}
const void* adjustView(uint32_t slot, const void* data, uint32_t length,
                       std::array<unsigned char, dtvr::fullViewSize>& copy) {
    if (!eyeActive || slot != 0 || length != gameBuild.layout.viewSize)
        return data;
    const void* adjusted =
        dtvr::patchEyeView(matrices, slot, data, length, gameBuild.layout.viewSize, copy);
    if (adjusted == data)
        ++auxiliaryViews;
    else
        ++primaryViews;
    return adjusted;
}
void vertexHook(void* cmd, uint32_t slot, const void* data, uint32_t length) {
    std::array<unsigned char, dtvr::fullViewSize> copy;
    vertexOriginal(cmd, slot, adjustView(slot, data, length, copy), length);
}
void fragmentHook(void* cmd, uint32_t slot, const void* data, uint32_t length) {
    std::array<unsigned char, dtvr::fullViewSize> copy;
    fragmentOriginal(cmd, slot, adjustView(slot, data, length, copy), length);
}
void* projectionHook(void* out, const void* camera, float aspect, float farZ) {
    if (!eyeActive || camera != activeEyeCamera)
        return projectionOriginal(out, camera, aspect, farZ);
    std::memcpy(out, matrices.viewProjection.data(), 64);
    return out;
}
void resizeHook(void* renderer, uint32_t width, uint32_t height, float scale) {
    if (renderer == vrRenderer && xr && xr->session && enabled) {
        width = dynamicResolution.extent(xr->renderWidth);
        height = dynamicResolution.extent(xr->renderHeight);
        scale = 1;
    }
    resizeOriginal(renderer, width, height, scale);
}
void retireVrSession() {
    if (xr) {
        xr->quit = true;
        // A failed frame may still have capture copies on the game's list.
        // Fence the direct queue only after SDL has submitted that list.
        if (pendingCommand.load())
            return;
        if (transfer && !xr->gpuPending())
            xr->gpu.markSubmitted();
        if (!xr->safeToDestroy())
            return; // Keep images and allocators alive while the desktop game runs.
    }
    controllers.reset();
    transfer.reset();
    xr.reset();
    retryAfter = GetTickCount64() + 2000;
}

bool beginGameFrame(void* cmd) {
    using namespace dtvr;
    if (xr && xr->quit) {
        retireVrSession();
        return false;
    }
    if (xr && xr->frameBegun)
        return frameDraw;
    if (GetTickCount64() < retryAfter)
        return false;
    stereoSubmitted = false;
    frameDraw = false;
    frameInput = {};
    tools.reset();
    if (!xr) {
        xr = std::make_unique<XrBridge>();
        xr->prepare((binaryDirectory + L"openxr_loader.dll").c_str(),
                    foveationMode == FoveationMode::tracked);
    }
    if (!xr->session) {
        void* backend = at<void*>(cmd, 0x110);
        auto* queue = at<ID3D12CommandQueue*>(backend, 0x90);
        ComPtr<ID3D12Device> device;
        check_hr(queue->GetDevice(IID_PPV_ARGS(&device)), "Get game device for VR");
        log("D3D12 native handles: backend=%p queue=%p device=%p commands=%p", backend, queue,
            device.Get(), at<void*>(cmd, 0x120));
        xr->bind(device.Get(), queue, resolutionScale);
        try {
            xr->createPanel(device.Get());
        } catch (const std::exception& e) {
            log("OpenXR UI layer unavailable: %s", e.what());
            xr->discardPanel();
        }
        transfer = std::make_unique<EyeTransfer>();
        transfer->setup(queue, *xr);
        foveationAvailable = false;
        if (foveationMode != FoveationMode::off) {
            try {
                if (!foveation) {
                    foveation = std::make_unique<Foveation>();
                    foveationUploads.store(foveation.get());
                }
                foveationAvailable =
                    foveation->setup(device.Get(), queue, xr->renderWidth, xr->renderHeight);
                if (!foveationAvailable)
                    log("Foveation unavailable: the game device does not support D3D12 VRS tier 2");
            } catch (const std::exception& e) {
                log("Foveation setup: %s", e.what());
            }
        }
        const bool trackGaze = foveationAvailable && foveationMode == FoveationMode::tracked &&
                               xr->eyeGazeSupported;
        if (foveationAvailable)
            log("Foveation: %s", trackGaze ? "tracked (fixed when gaze is unavailable)" : "fixed");
        if (controllersRequested || trackGaze)
            try {
                controllers = std::make_unique<XrInput>();
                controllers->setup(*xr, controlsFile.c_str(), controllersRequested, trackGaze);
                if (controllersRequested)
                    virtualPad.setup(base + gameBuild.sdlApiTable);
            } catch (const std::exception& e) {
                controllers.reset();
                virtualPad.neutral();
                log("VR controller setup error: %s", e.what());
            }
    }
    const bool shift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
    const bool f11 = (GetAsyncKeyState(VK_F11) & 0x8000) != 0;
    const auto keys = hotkeys.update(shift, (GetAsyncKeyState(VK_F9) & 0x8000) != 0,
                                     (GetAsyncKeyState(VK_F5) & 0x8000) != 0, f11);
    if (keys.recenter) {
        xr->trackingOrigin.reset();
        mainMenuPose.reset();
        eyeSchedule.invalidate();
    }
    if (keys.toggleVr) {
        enabled = !enabled;
        xr->trackingOrigin.reset();
        transfer->resetHistory();
        eyeSchedule.invalidate();
        mainMenuPose.reset();
        if (!enabled)
            taskOpen = false;
        log("VR enabled: %d", enabled);
    }
    if (keys.toggleAA) {
        antialiasing = !antialiasing;
        eyeSchedule.invalidate();
        log("Temporal antialiasing enabled: %d", antialiasing);
    }
    const bool f8 = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
    if (f8 && !f8Down) {
        const bool on = !horizonLock;
        if (on && !lookInput.start())
            log("Horizon lock: mouse look listener unavailable");
        horizonLock = on;
        transfer->resetHistory();
        eyeSchedule.invalidate();
        transfer->showHorizonLock(on);
        log("Horizon lock: %s (F8)", on ? "on" : "off");
    }
    f8Down = f8;
    if (keys.showEyeDistance) {
        transfer->showEyeDistance(hotkeys.eyeDistance());
        if (keys.eyeDistanceChanged) {
            transfer->resetHistory();
            eyeSchedule.invalidate();
            log("Eye distance: %.2fx OpenXR eye spacing", hotkeys.eyeDistance());
        }
    }
    xr->beginFrame();
    if (xr->quit)
        throw std::runtime_error("Headset session ended; reconnecting");
    frameDraw = enabled && xr->frameBegun && xr->frame.shouldRender && dtvr::validHeadPose(xr->head);
    // Record pose availability changes so a black headset can be diagnosed
    // without logging every frame.
    const std::array<uint64_t, 9> frameStatus{
        (uint64_t)xr->running, (uint64_t)xr->visible, (uint64_t)xr->focused,
        (uint64_t)xr->frame.shouldRender, (uint64_t)xr->viewStateFlags,
        (uint64_t)xr->head.locationFlags, (uint64_t)xr->headFromEyes,
        (uint64_t)xr->stereoReady, (uint64_t)frameDraw};
    static std::optional<std::array<uint64_t, 9>> previousFrameStatus;
    if (!previousFrameStatus || *previousFrameStatus != frameStatus) {
        log("VR frame status: running=%d visible=%d focused=%d should-render=%u eye-flags=0x%llx head-flags=0x%llx head-from-eyes=%d stereo-ready=%d draw=%d",
            xr->running, xr->visible, xr->focused, xr->frame.shouldRender,
            (unsigned long long)xr->viewStateFlags,
            (unsigned long long)xr->head.locationFlags, xr->headFromEyes, xr->stereoReady, frameDraw);
        previousFrameStatus = frameStatus;
    }
    if (!frameDraw) {
        eyeSchedule.invalidate();
        dynamicResolution.resetTiming();
        lastStereo = {};
    }
    if (frameDraw && controllers) {
        try {
            frameInput = controllers->sample();
        } catch (const std::exception& e) {
            log("VR controller input error: %s", e.what());
        }
    }
    const bool gameplay = frameDraw && xr->focused && !uiInputActive && !gameUiFocused();
    const bool f4 = (GetAsyncKeyState(VK_F4) & 0x8000) && !(GetAsyncKeyState(VK_MENU) & 0x8000);
    if (gameplayHud.update(gameplay, f4, frameInput,
                           controllers ? controllers->settings : ControllerSettings{}))
        log("VR gameplay HUD: %s", gameplayHud.visible() ? "on" : "off");
    const bool f7 = (GetAsyncKeyState(VK_F7) & 0x8000) != 0;
    const bool chord =
        frameInput.focused && controllers && dtvr::taskShortcut(frameInput, controllers->settings);
    if (gameplay && ((f7 && !f7Down) || (chord && !taskChordDown))) {
        taskOpen = !taskOpen;
        log("VR task card: %s", taskOpen ? "open" : "closed");
    }
    f7Down = f7;
    taskChordDown = chord;
    taskPrimaryConsumed =
        chord || (taskPrimaryConsumed && controllers &&
                  frameInput.hands[controllers->settings.swapHands ? 0 : 1].primary);
    if (!frameDraw || !xr->focused) {
        toolBelt = {};
        gameUi.releasePointer();
    }
    if (!frameDraw)
        mainMenuPose.reset();
    return frameDraw;
}

void resetVrFrame(const char* operation, const std::exception& error) {
    virtualPad.neutral();
    gameUi.releasePointer();
    mainMenuPose.reset();
    taskOpen = taskPrimaryConsumed = uiInputActive = false;
    toolBelt = {};
    tools.reset();
    siteJobs = SiteJobs::unknown;
    pendingUiDraw = {};
    frameDraw = stereoSubmitted = false;
    eyeSchedule.invalidate();
    dynamicResolution.resetTiming();
    lastStereo = {};
    updatedEyes = 0;
    vrRenderer = nullptr;
    log("%s: %s", operation, error.what());
    if (xr && xr->frameBegun && !xr->gpuPending()) {
        try {
            xr->endFrame(false);
        } catch (const std::exception& e) {
            log("OpenXR frame cleanup: %s", e.what());
            xr->quit = true;
        }
        // The game's command buffers can still reference the capture textures.
        xr->trackingOrigin.reset();
        if (!xr->quit && xr->running) {
            pendingCommand.store(nullptr);
            return;
        }
    }
    retireVrSession();
}

bool acquireWindowHook(void* cmd, void* window, void** texture, uint32_t* width, uint32_t* height) {
    const bool acquired = acquireWindowOriginal(cmd, window, texture, width, height);
    if (!vrRequested || !acquired || !cmd || !window || (mainWindow && window != mainWindow))
        return acquired;
    const auto* driver = gameUi.driver(*static_cast<void**>(cmd));
    if (!driver || std::strcmp(driver, "direct3d12") != 0)
        return acquired;
    if (!mainWindow) {
        if (!texture || !*texture)
            return acquired;
        mainWindow = window;
        log("VR UI found the game window: SDL window %u", gameUi.windowId(window));
    }
    windowFrame = {cmd, window, texture ? *texture : nullptr, width ? *width : 0,
                   height ? *height : 0};
    windowFrame.pauseMenu = pauseUiBuilt;
    try {
        beginGameFrame(cmd);
    } catch (const std::exception& error) {
        resetVrFrame("VR window frame", error);
    }
    return acquired;
}

// ImGui 1.92.9 draw data as used by the verified game renderer.
struct GuiDrawLists {
    void** first = nullptr;
    void** last = nullptr;

    explicit GuiDrawLists(void* data) {
        const auto count = at<int32_t>(data, 0x10);
        auto* lists = at<void**>(data, 0x18);
        if (lists && count > 0 && count <= 1024) {
            first = lists;
            last = lists + count;
        }
    }
    void** begin() const {
        return first;
    }
    void** end() const {
        return last;
    }
    static bool named(void* list, std::string_view name) {
        const char* owner = list ? at<const char*>(list, 0xd8) : nullptr;
        if (!owner)
            return false;
        const std::string_view label(owner);
        return label == name || (label.size() > name.size() && label[name.size()] == '/' &&
                                 label.substr(0, name.size()) == name);
    }
    bool hasPauseCard() const {
        for (auto* list : *this)
            if (named(list, "esc card") || named(list, "esc menu"))
                return true;
        return false;
    }
};

// Include all child lists so they share their parent's transform.
std::optional<dtvr::UiCrop> windowBounds(void* data, const GuiDrawLists& lists,
                                         std::string_view name) {
    const auto origin = at<dtvr::UiPoint>(data, 0x20);
    const auto size = at<dtvr::UiPoint>(data, 0x28);
    if (size.x <= 0 || size.y <= 0)
        return {};
    dtvr::UiPoint low = size, high{};
    for (auto* list : lists) {
        if (!GuiDrawLists::named(list, name))
            continue;
        const auto vertices = at<int32_t>(list, 0x20);
        const auto* vtx = at<const char*>(list, 0x28);
        for (int32_t v = 0; vtx && v < vertices; ++v, vtx += 20) {
            dtvr::UiPoint point{};
            uint32_t color = 0;
            std::memcpy(&point, vtx, sizeof(point));
            std::memcpy(&color, vtx + 16, sizeof(color));
            if ((color >> 24) == 0)
                continue;
            low.x = std::min(low.x, point.x - origin.x);
            low.y = std::min(low.y, point.y - origin.y);
            high.x = std::max(high.x, point.x - origin.x);
            high.y = std::max(high.y, point.y - origin.y);
        }
    }
    if (high.x <= low.x || high.y <= low.y)
        return {};
    const float left = std::clamp(low.x - 6, 0.f, size.x);
    const float top = std::clamp(low.y - 6, 0.f, size.y);
    const float right = std::clamp(high.x + 6, 0.f, size.x);
    const float bottom = std::clamp(high.y + 6, 0.f, size.y);
    if (right <= left || bottom <= top)
        return {};
    return dtvr::UiCrop{left / size.x, top / size.y, (right - left) / size.x,
                        (bottom - top) / size.y};
}

std::vector<dtvr::HudElement> hudElements(void* data, const GuiDrawLists& lists) {
    std::vector<dtvr::HudElement> elements;
    std::map<std::string_view, std::optional<dtvr::UiCrop>> bounds;
    for (auto** it = lists.begin(); it != lists.end(); ++it) {
        const auto* owner = *it ? at<const char*>(*it, 0xd8) : nullptr;
        if (!owner)
            continue;
        std::string_view name(owner);
        name = name.substr(0, name.find('/'));
        auto [entry, added] = bounds.try_emplace(name);
        if (added)
            entry->second = windowBounds(data, lists, name);
        if (entry->second)
            elements.push_back({*entry->second, name == "##Foreground", size_t(it - lists.begin())});
    }
    return elements;
}

void drawUiHook(void* data, void* cmd, void* pass, void* pipeline) {
    drawUiOriginal(data, cmd, pass, pipeline);
    if (!data || !pass || !frameDraw || cmd != windowFrame.command)
        return;
    // ImGui 1.92.9 on both supported editions. Replay only the main viewport.
    auto* viewport = at<void*>(data, 0x38);
    if (!viewport || at<uint32_t>(viewport, 0) != 0x11111111)
        return;
    const GuiDrawLists lists(data);
    windowFrame.pauseMenu = pauseUiBuilt || lists.hasPauseCard();
    windowFrame.captureInput = gameUiFocused();
    if (!xr->panel.swapchain || (!pendingCommand.load() && !stereoSubmitted) ||
        !at<int32_t>(data, 0x0c))
        return;
    const float width = at<float>(data, 0x28) * at<float>(data, 0x30);
    const float height = at<float>(data, 0x2c) * at<float>(data, 0x34);
    if (!(width >= 1 && height >= 1 && width <= 16384 && height <= 16384))
        return;
    windowFrame.taskCrop.reset();
    windowFrame.hud.reset();
    if (!windowFrame.captureInput) {
        if (tools)
            return;
        if (taskOpen) {
            windowFrame.taskCrop = windowBounds(data, lists, "mission");
            if (!windowFrame.taskCrop)
                return;
        } else {
            if (!gameplayHud.visible())
                return;
            auto pieces = dtvr::arrangeHud(hudElements(data, lists), panelSettings);
            if (pieces.empty())
                return;
            const XrPosef headLocked{{0, 0, 0, 1}, {0, 0, -panelSettings.distance}};
            windowFrame.hud = dtvr::hudPanelLayout(headLocked, xr->panel, (unsigned)width,
                                                    (unsigned)height, std::move(pieces),
                                                    panelSettings.scale);
        }
    }
    pendingUiDraw = {data, pass, pipeline, (unsigned)width, (unsigned)height};
}

void uiNewFrameHook() {
    if (reinterpret_cast<uintptr_t>(DT_CALLER) - base == gameBuild.playUiCaller) {
        pauseUiBuilt = false;
        siteJobs = SiteJobs::unknown;
        taskUiRequested = taskOpen && enabled && xr && xr->focused;
        if (taskUiRequested) {
            // The full game draws the task card explicitly at finalization. The demo
            // still uses its tracker, with the task list expanded for this frame.
            auto* visibility =
                reinterpret_cast<uint8_t*>(DT_CALLER_STACK) + gameBuild.taskVisibilityOffset;
            savedTaskVisibility = *visibility;
            *visibility = gameBuild.taskWidget ? 0 : 1;
            temporaryTaskVisibility = visibility;
        }
    }
    // Update the game's style before ImGui lays out widgets. Keep the saved size intact.
    static float previousNative = 0.f;
    const auto native = *reinterpret_cast<const float*>(base + gameBuild.nativeUiScale);
    if (mainWindow && std::isfinite(native) && native > 0.f) {
        const float current = previousNative == native ? appliedUiScale : native;
        float target = native;
        int width = 0, height = 0;
        if (enabled && xr && xr->panel.swapchain && gameUi.windowSize(mainWindow, width, height))
            target = dtvr::headsetUiScale(width, height, native);
        if (target != current) {
            reinterpret_cast<void (*)(float)>(base + gameBuild.setUiScale)(target);
            log("VR UI scale %.2f (native %.2f, %dx%d)", target, native, width, height);
        }
        previousNative = native;
        appliedUiScale = target;
    }
    uiNewFrameOriginal();
}

template <class Vector> SiteJobs drawFullGameTasks(char* stack) {
    // The verified gameplay function builds its world and the job selection in this frame.
    const auto& layout = gameBuild.taskCard;
    auto* world = reinterpret_cast<char*>(
        (reinterpret_cast<uintptr_t>(stack) + layout.worldFromStack) & ~uintptr_t{31});
    const auto& jobs = at<Vector>(world, layout.jobs);
    std::array<uint8_t, 1024> fallback{};
    const auto count = dtvr::jobVectorSize(jobs, 0xd0, fallback.size());
    if (!count)
        return SiteJobs::empty;
    auto* state = layout.statePointer ? at<char*>(world, layout.statePointer) : world;
    auto* arg5Base = layout.arg5Pointer ? at<char*>(world, layout.arg5Pointer) : world;
    if (!state || !arg5Base)
        return SiteJobs::unknown;
    const auto selection = dtvr::taskCardSelection(
        at<Vector>(stack, layout.selectionFromStack), fallback.data(), count);
    using DrawTasks = float (*)(void*, bool, void*, void*, void*, float, const Vector*,
                                void*, const Vector*);
    const auto draw = reinterpret_cast<DrawTasks>(base + gameBuild.taskWidget);
    draw(world + layout.widgetState, at<uint8_t>(state, layout.active) != 0, state + layout.arg3,
         state + layout.arg4, arg5Base + layout.arg5, at<float>(world, layout.arg6), &jobs,
         state + layout.arg8, &selection);
    return SiteJobs::available;
}

void finalizeUiHook() {
    if (reinterpret_cast<uintptr_t>(DT_CALLER) - base == gameBuild.finalizePlayUiCaller) {
        auto* stack = DT_CALLER_STACK;
        auto& visibility = at<uint8_t>(stack, gameBuild.taskVisibilityOffset);
        if (temporaryTaskVisibility == &visibility)
            visibility = savedTaskVisibility;
        temporaryTaskVisibility = nullptr;
        pauseUiBuilt = at<uint8_t>(stack, gameBuild.pauseVisibilityOffset) != 0;
        if (taskUiRequested && !pauseUiBuilt) {
            if (gameBuild.taskWidget) {
                siteJobs = gameBuild.layout.countedVectors
                               ? drawFullGameTasks<dtvr::CountedJobSelection>(stack)
                               : drawFullGameTasks<dtvr::JobSelection>(stack);
            } else {
                const auto* world = reinterpret_cast<const uint8_t*>(
                    (reinterpret_cast<uintptr_t>(stack) + 0x1f8ef) & ~uintptr_t{31});
                siteJobs = world[0x3dfc] ? SiteJobs::available : SiteJobs::empty;
            }
        }
    }
    finalizeUiOriginal();
}

ID3D12Resource* nativeTexture(void* container);

void* beginRenderPassHook(void* command, const dtvr::SdlColorTarget* color, uint32_t count,
                          const void* depth) {
    void* pass = beginRenderPassOriginal(command, color, count, depth);
    if (pass && command == foveationCommand && rateImage && color && count && depth) {
        auto* resource = nativeTexture(color[0].texture);
        if (resource && color[0].mip == 0) {
            const auto desc = resource->GetDesc();
            if (desc.Width == foveationWidth && desc.Height == foveationHeight &&
                desc.SampleDesc.Count == 1) {
                const D3D12_SHADING_RATE_COMBINER combiners[]{
                    D3D12_SHADING_RATE_COMBINER_PASSTHROUGH, D3D12_SHADING_RATE_COMBINER_OVERRIDE};
                rateCommands->RSSetShadingRate(D3D12_SHADING_RATE_1X1, combiners);
                rateCommands->RSSetShadingRateImage(rateImage);
                foveatedPass = pass;
            }
        }
    }
    return pass;
}

void clearFoveatedPass() {
    if (!foveatedPass)
        return;
    rateCommands->RSSetShadingRateImage(nullptr);
    rateCommands->RSSetShadingRate(D3D12_SHADING_RATE_1X1, nullptr);
    foveatedPass = nullptr;
}

void endRenderPassHook(void* pass) {
    endRenderPassOriginal(pass);
    if (pass && pass == foveatedPass)
        clearFoveatedPass();
    if (!pass || pass != pendingUiDraw.pass)
        return;
    const auto draw = pendingUiDraw;
    pendingUiDraw = {};
    if (void* overlayPass =
            gameUi.beginOverlay(windowFrame.command, windowFrame.window, draw.width, draw.height)) {
        auto replay = [&](void* data) {
            drawUiOriginal(data, windowFrame.command, overlayPass, draw.pipeline);
        };
        if (windowFrame.hud)
            dtvr::replayHud(draw.data, *windowFrame.hud, replay);
        else
            replay(draw.data);
        endRenderPassOriginal(overlayPass);
        windowFrame.overlay = true;
    }
}

ID3D12Resource* nativeTexture(void* container) {
    void* texture = container ? at<void*>(container, 0x28) : nullptr;
    return texture ? at<ID3D12Resource*>(texture, 0x20) : nullptr;
}

std::optional<dtvr::UiPoint> updateMenuPointer(const dtvr::PanelLayout& layout, XrSpace space) {
    if (!uiInputActive || !controllers || !frameInput.focused) {
        gameUi.releasePointer();
        return {};
    }
    unsigned hand = controllers->settings.swapHands ? 0 : 1;
    XrPosef aim{};
    if (!controllers->locateAim(hand, space, aim)) {
        hand ^= 1;
        if (!controllers->locateAim(hand, space, aim)) {
            gameUi.releasePointer();
            return {};
        }
    }
    const auto hit = dtvr::hitPanel(aim, layout);
    gameUi.updatePointer(windowFrame.window, hit, frameInput.hands[hand],
                         frameInput.hands[hand ^ 1], xr->frame.predictedDisplayPeriod);
    return hit;
}

bool submitHook(void* cmd) {
    const bool present = cmd == windowFrame.command;
    const bool scene = pendingCommand.load() == cmd;
    const auto submitGame = [&] {
        const bool result = submitOriginal(cmd);
        if (auto* uploads = foveationUploads.load(); uploads && cmd)
            uploads->afterSubmit(cmd, result);
        return result;
    };
    if (!present && !scene)
        return submitGame();

    const bool stereo = stereoSubmitted || scene;
    const auto task = stereo ? windowFrame.taskCrop : std::nullopt;
    const bool canLayer = xr && xr->graphicsProperties.maxLayerCount >= 2;
    const bool overlay = stereo && canLayer && windowFrame.overlay;
    const bool desktop = !stereo || (!overlay && windowFrame.pauseMenu);
    std::optional<dtvr::PanelLayout> panel;
    if (present && frameDraw && xr && xr->panel.swapchain &&
        (overlay || (desktop && windowFrame.texture))) {
        auto* source = nativeTexture(overlay ? gameUi.overlayTexture() : windowFrame.texture);
        auto* commands = at<ID3D12GraphicsCommandList*>(cmd, 0x120);
        if (source && commands) {
            try {
                const auto desc = source->GetDesc();
                if (desc.Width && desc.Width <= 16384 && desc.Height && desc.Height <= 16384) {
                    if (desktop && !mainMenuPose)
                        mainMenuPose = dtvr::menuPanelPose(xr->head.pose, panelSettings.distance);
                    const XrPosef headLocked{{0, 0, 0, 1}, {0, 0, -panelSettings.distance}};
                    if (windowFrame.hud && !desktop)
                        panel = std::move(windowFrame.hud);
                    else
                        panel = dtvr::panelLayout(desktop ? *mainMenuPose : headLocked, xr->panel,
                                                  (unsigned)desc.Width, desc.Height, desktop, task,
                                                  panelSettings.scale);
                    transfer->captureUi(commands, source);
                }
            } catch (const std::exception& error) {
                panel.reset();
                log("VR UI capture: %s", error.what());
            }
        }
    }

    const bool result = submitGame();
    if (scene) {
        pendingCommand.store(nullptr);
        stereoSubmitted = result;
    }
    if (!present && windowFrame.command)
        return result;
    try {
        if (xr && xr->frameBegun && !xr->quit) {
            if (!result || (panel && !panel->desktop && !stereoSubmitted))
                panel.reset();
            const bool showStereo =
                frameDraw && stereoSubmitted && updatedEyes && (!panel || !panel->desktop);
            const bool interactive = gameUiFocused(panel ? &*panel : nullptr);
            if (showStereo && taskOpen && !tools && !interactive && !task &&
                siteJobs == SiteJobs::empty) {
                transfer->showNoTasks();
                taskOpen = false;
                log("VR task card: site has no jobs");
            }
            if (interactive != uiInputActive)
                log("VR UI controller focus: %s", interactive ? "menu or dialog" : "gameplay");
            uiInputActive = interactive;
            if (!showStereo || uiInputActive) {
                virtualPad.neutral();
                toolBelt = {};
                tools.reset();
            }
            if ((frameDraw && !stereoSubmitted) || uiInputActive)
                taskOpen = false;
            if (showStereo)
                mainMenuPose.reset();
            else {
                xr->trackingOrigin.reset();
                vrRenderer = nullptr;
            }
            XrCompositionLayerQuad quad{XR_TYPE_COMPOSITION_LAYER_QUAD};
            if (panel) {
                quad.layerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
                quad.space = panel->desktop ? xr->localSpace : xr->headSpace;
                quad.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
                quad.subImage.swapchain = xr->panel.swapchain;
                quad.subImage.imageRect.extent = panel->pixels;
                quad.pose = panel->pose;
                quad.size = panel->size;
            }
            const auto pointer =
                panel ? updateMenuPointer(*panel, quad.space) : std::optional<dtvr::UiPoint>{};
            if (!panel)
                gameUi.releasePointer();
            if (uiInputActive && panel) {
                dtvr::PadState menuInput;
                menuInput.keys = gameUi.keys();
                virtualPad.publish(menuInput);
            }
            if (showStereo || panel)
                transfer->submit(*xr, showStereo, panel ? &*panel : nullptr, pointer,
                                 gameUi.pointerDown(), tools, updatedEyes);
            xr->endFrame(showStereo, panel ? &quad : nullptr, updatedEyes);
            static thread_local bool previouslySubmittedStereo = false;
            if (showStereo != previouslySubmittedStereo) {
                log("VR gameplay stereo: %s; updated-eyes=0x%x panel=%d",
                    showStereo ? "submitted" : "paused", updatedEyes, panel.has_value());
                previouslySubmittedStereo = showStereo;
            }
            if (showStereo) {
                eyeSchedule.submitted(updatedEyes);
                if (autoResolution) {
                    const auto now = std::chrono::steady_clock::now();
                    if (lastStereo != std::chrono::steady_clock::time_point{}) {
                        const auto interval =
                            std::chrono::duration<double, std::milli>(now - lastStereo).count();
                        const int previous = dynamicResolution.percent();
                        dynamicResolution.observe(interval, xr->frame.predictedDisplayPeriod / 1e6,
                                                  xr->waitMilliseconds);
                        if (dynamicResolution.percent() != previous)
                            log("Dynamic resolution: %d%% of configured render resolution",
                                dynamicResolution.percent());
                    }
                    lastStereo = now;
                }
            } else {
                eyeSchedule.invalidate();
                dynamicResolution.resetTiming();
                lastStereo = {};
            }
            if (showStereo || panel) {
                static ULONGLONG started = 0, lastSubmit = 0;
                static unsigned count = 0;
                const auto now = GetTickCount64();
                if (!started || now - lastSubmit > 1000) {
                    started = now;
                    count = 0;
                }
                lastSubmit = now;
                if (++count >= 120) {
                    log("VR submitted frame %llu; measured %.2f FPS; display period %.2f ms; TAA=%d; stereo=%d UI=%s",
                        (unsigned long long)xr->frameCount,
                        count * 1000. / std::max<ULONGLONG>(1, now - started),
                        xr->frame.predictedDisplayPeriod / 1000000., antialiasing, showStereo,
                        panel   ? (windowFrame.pauseMenu ? "pause"
                                   : panel->desktop      ? "menu"
                                   : windowFrame.hud     ? "hud"
                                   : task                ? "tasks"
                                                         : "dialog")
                        : tools ? "tools"
                                : "none");
                    count = 0;
                    started = now;
                }
            }
        }
    } catch (const std::exception& error) {
        resetVrFrame("VR submission error", error);
    }
    if (present) {
        windowFrame = {};
        pendingUiDraw = {};
        taskUiRequested = pauseUiBuilt = false;
        siteJobs = SiteJobs::unknown;
    }
    frameDraw = stereoSubmitted = false;
    updatedEyes = 0;
    return result;
}

void renderStereo(void* renderer, void* cmd, void* world, const void* camera, float time,
                  void* extra) {
    using namespace dtvr;
    if (!beginGameFrame(cmd) || !xr->stereoReady) {
        virtualPad.neutral();
        if (xr && xr->frameBegun && !windowFrame.command)
            xr->endFrame(false);
        renderOriginal(renderer, cmd, world, camera, time, extra);
        return;
    }
    const auto& layout = gameBuild.layout;
    uint64_t entity;
    std::memcpy(&entity, static_cast<const char*>(world) + layout.playerEntity, sizeof(entity));
    if (anchorWorld != world || anchorEntity != entity) {
        xr->trackingOrigin.reset();
        horizon.reset();
        anchorWorld = world;
        anchorEntity = entity;
    }
    auto& origin = xr->trackingOrigin;
    const auto previousGeneration = origin.generation;
    const bool poseReady = xr->updateTrackingOrigin();
    static std::optional<bool> previousPoseReady;
    if (!previousPoseReady || *previousPoseReady != poseReady) {
        log("VR gameplay pose: %s; eye-flags=0x%llx head-flags=0x%llx head-pose-valid=%d",
            poseReady ? "ready" : "waiting (stereo skipped)",
            (unsigned long long)xr->viewStateFlags,
            (unsigned long long)xr->head.locationFlags, validHeadPose(xr->head));
        previousPoseReady = poseReady;
    }
    if (!poseReady) {
        origin.reset();
        toolBelt = {};
        virtualPad.neutral();
        if (!windowFrame.command)
            xr->endFrame(false);
        renderOriginal(renderer, cmd, world, camera, time, extra);
        return;
    }
    updateControllers(true, world);
    if (origin.generation != previousGeneration) {
        transfer->resetHistory();
        eyeSchedule.invalidate();
        log("Recentered headset at game camera: tracking origin=(%.3f %.3f %.3f)",
            origin.pose.position.x, origin.pose.position.y, origin.pose.position.z);
    }
    const auto renderWidth = dynamicResolution.extent(xr->renderWidth);
    const auto renderHeight = dynamicResolution.extent(xr->renderHeight);
    if (vrRenderer != renderer || at<uint32_t>(renderer, layout.renderWidth) != renderWidth ||
        at<uint32_t>(renderer, layout.renderWidth + 4) != renderHeight) {
        vrRenderer = renderer;
        resizeOriginal(renderer, renderWidth, renderHeight, 1);
        eyeSchedule.invalidate();
    }
    try {
        transfer->prepareFrame(renderWidth, renderHeight, eyeSchedule, antialiasing);
    } catch (const std::exception& e) {
        // History allocation can fail after a resolution increase. Render an
        // unjittered stereo pair and allow F11 to retry later.
        log("Temporal antialiasing disabled: %s", e.what());
        antialiasing = false;
        eyeSchedule.invalidate();
        transfer->prepareFrame(renderWidth, renderHeight, eyeSchedule, false);
    }
    updatedEyes = eyeSchedule.select(alternateEyes);
    xr->acquire(updatedEyes);
    const auto& source = *static_cast<const GameCamera*>(camera);
    // Horizon lock removes the pitch a vehicle adds to the game camera but keeps
    // look input. Recentering uses the head's heading only, so a tilted head at
    // recenter time cannot tilt the world either.
    auto anchor = origin.pose;
    float pitch = source.pitch;
    const bool locked = horizonLock;
    if (locked && !horizonActive)
        horizon.reset(); // Turned on with F8: start from the current game camera.
    horizonActive = locked;
    if (locked) {
        anchor.orientation = levelHeading(anchor.orientation);
        const bool vrLook = vrPitchInput(virtualPad.snapshot());
        pitch = horizon.update(source.pitch, lookInput.looking(vrLook), !playerOnFoot(world));
        if (xr->frameCount % 600 == 1)
            log("Horizon lock: game pitch %.1f deg, vehicle pitch removed %.1f deg",
                source.pitch * 57.2957795f, horizon.vehiclePitch() * 57.2957795f);
    }
    const auto gameRotation = gameOrientation(source.yaw, pitch);
    const auto gaze = foveationAvailable && controllers ? controllers->locateGaze() : std::nullopt;
    for (unsigned i = 0; i < 2; ++i) {
        if (!(updatedEyes & (1u << i)))
            continue;
        alignas(32) GameCamera eyeCamera = source;
        const auto scaled = scaledEyePose(xr->views[i].pose, xr->head.pose, hotkeys.eyeDistance());
        const auto eye = relativeEyePose(gameRotation, anchor, scaled);
        eyeCamera.position[0] += eye.position.x;
        eyeCamera.position[1] += eye.position.y;
        eyeCamera.position[2] += eye.position.z;
        const auto orientation = eye.orientation;
        auto forward = rotate(orientation, {0, 0, -1});
        eyeCamera.yaw = std::atan2(forward.x, -forward.z);
        eyeCamera.pitch = std::asin(std::clamp(forward.y, -1.f, 1.f));
        eyeCamera.fov =
            cullingFov(orientation, xr->views[i].fov, (float)renderWidth / renderHeight);
        matrices = cameraMatrices(orientation, xr->views[i].fov, source.nearZ, source.farZ);
        TemporalView temporalView;
        temporalView.unjitteredVP = matrices.viewProjection;
        for (unsigned c = 0; c < 3; ++c)
            temporalView.origin[c] = eyeCamera.position[c];
        temporalView.frame = eyeSchedule.sample(i);
        if (antialiasing) {
            const unsigned sample = (unsigned)(temporalView.frame % 8) + 1;
            temporalView.jitterX = halton(sample, 2) - .5f;
            temporalView.jitterY = halton(sample, 3) - .5f;
            jitterCamera(matrices, temporalView.jitterX, temporalView.jitterY, renderWidth,
                         renderHeight);
        }
        temporalView.inverseJitteredVP = matrices.inverseViewProjection;
        transfer->setView(i, temporalView);
        eyeActive = true;
        activeEyeCamera = &eyeCamera;
        primaryViews = auxiliaryViews = 0;
        auto* list = at<ID3D12GraphicsCommandList*>(cmd, 0x120);
        if (foveationAvailable && list &&
            SUCCEEDED(list->QueryInterface(IID_PPV_ARGS(&rateCommands)))) {
            try {
                rateImage = foveation->prepare(i, cmd, list, renderWidth, renderHeight,
                                               foveationCenter(xr->views[i], gaze));
                foveationCommand = cmd;
                foveationWidth = renderWidth;
                foveationHeight = renderHeight;
            } catch (const std::exception& e) {
                log("Foveation frame: %s", e.what());
            }
        }
        // The desktop renderer normally records postprocessing on a second list.
        // Keep each eye's geometry and postprocessing together before capturing it.
        renderOriginal(renderer, cmd, world, &eyeCamera, time, cmd);
        clearFoveatedPass();
        rateImage = nullptr;
        foveationCommand = nullptr;
        rateCommands.Reset();
        eyeActive = false;
        activeEyeCamera = nullptr;
        if (xr->frameCount < 4 || xr->frameCount % 300 == 1) {
            log("VR View routing: eye=%u primary=%u auxiliary-preserved=%u position=(%.5f %.5f %.5f) tracking-offset=(%.3f %.3f %.3f)",
                i, primaryViews, auxiliaryViews, eyeCamera.position[0], eyeCamera.position[1],
                eyeCamera.position[2], eye.position.x, eye.position.y, eye.position.z);
        }
        void* container = at<void*>(renderer, layout.colorTarget);
        auto* resource = nativeTexture(container);
        if (!resource || !list)
            throw std::runtime_error("Missing native color target or command list");
        const auto usage = at<uint32_t>(container, 8);
        const auto shaderResourceState =
            static_cast<D3D12_RESOURCE_STATES>(D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE |
                                               D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        auto state = (usage & 1) ? shaderResourceState : D3D12_RESOURCE_STATE_RENDER_TARGET;
        try {
            transfer->capture(i, list, resource, state);
            pendingCommand.store(cmd);
            if (antialiasing) {
                void* normalContainer = at<void*>(renderer, layout.normalTarget);
                auto* normals = nativeTexture(normalContainer);
                if (!normals)
                    throw std::runtime_error("Missing native normal/depth target");
                const auto normalUsage = at<uint32_t>(normalContainer, 8);
                auto normalState =
                    (normalUsage & 1) ? shaderResourceState : D3D12_RESOURCE_STATE_RENDER_TARGET;
                transfer->captureDepth(i, list, normals, normalState);
            }
        } catch (const std::exception&) {
            // History may fit while the capture textures do not. Discard this
            // jittered frame and free history before retrying the next capture.
            if (antialiasing) {
                antialiasing = false;
                log("Temporal antialiasing disabled after capture failure");
            }
            throw;
        }
    }
}
void renderHook(void* renderer, void* cmd, void* world, const void* camera, float time,
                void* extra) {
    sceneNumber = ++scenes;
    const uintptr_t caller = reinterpret_cast<uintptr_t>(DT_CALLER) - base;
    // Play-mode view, excluding the animated main menu/site browser cameras.
    if (vrRequested && (caller == gameBuild.playCallers[0] || caller == gameBuild.playCallers[1])) {
        try {
            static void* previousRenderer = nullptr;
            if (previousRenderer != renderer) {
                log("VR gameplay renderer: caller=0x%llx renderer=%p",
                    (unsigned long long)caller, renderer);
                previousRenderer = renderer;
            }
            renderStereo(renderer, cmd, world, camera, time, extra);
        } catch (const std::exception& e) {
            clearFoveatedPass();
            rateImage = nullptr;
            foveationCommand = nullptr;
            rateCommands.Reset();
            eyeActive = false;
            activeEyeCamera = nullptr;
            resetVrFrame("VR rendering error", e);
            renderOriginal(renderer, cmd, world, camera, time, extra);
        }
    } else {
        // Thumbnail/preview renderers can run alongside the playable scene.
        // Only leaving the main renderer invalidates its tracking origin.
        if (xr && !eyeActive && renderer == vrRenderer)
            xr->trackingOrigin.reset();
        renderOriginal(renderer, cmd, world, camera, time, extra);
    }
    sceneNumber = 0;
}
bool install(uintptr_t rva, void* hook, void** original) {
    auto status = MH_CreateHook(reinterpret_cast<void*>(base + rva), hook, original);
    log("Hook RVA %llx: %s", (unsigned long long)rva, MH_StatusToString(status));
    return status == MH_OK;
}

// Camera tuning overrides from controls.ini [game_tuning]. Written before the
// hooks are enabled, then only read on the game's thread.
std::vector<dtvr::TunableOverride> tuningOverrides;
using TunableReader = void (*)(void*, const char*, float*);
TunableReader tunableOriginal = nullptr;
float applyTuning(std::string_view key, float value) {
    const bool camera = key.rfind("cab.", 0) == 0 || key.rfind("chase.", 0) == 0 ||
                        key.rfind("camera.", 0) == 0;
    for (const auto& tuning : tuningOverrides)
        if (key == tuning.name) {
            log("Game tuning %s: %.3f -> %.3f (%s)", tuning.name.c_str(), value, tuning.value,
                tuning.source);
            return tuning.value;
        }
    if (camera)
        log("Game tuning %.*s = %.3f", static_cast<int>(key.size()), key.data(), value);
    return value;
}
void tunableHook(void* table, const char* name, float* value) {
    tunableOriginal(table, name, value);
    if (name && value)
        *value = applyTuning(name, *value);
}
using FloatReader = float (*)(void*, float);
FloatReader floatOriginal = nullptr;
float floatHook(void* node, float fallback) {
    const auto caller = reinterpret_cast<uintptr_t>(DT_CALLER) - base;
    const auto value = floatOriginal(node, fallback);
    // This converter also handles unrelated files. Only inspect the verified loader's frame.
    if (caller < gameBuild.loadControls || caller >= gameBuild.loadControlsEnd)
        return value;
    return applyTuning(dtvr::controlKey(DT_CALLER_STACK), value);
}
// Machine data tables: float reader(table, key, fallback). Shared by most of
// the game's data loading, so keep the common path to a few compares.
using TableReader = float (*)(void*, const char*, float);
TableReader tableOriginal = nullptr;
std::atomic<unsigned> tableLogLines{0};
bool machineOverrides = false;
float tableHook(void* table, const char* key, float fallback) {
    const float value = tableOriginal(table, key, fallback);
    if (!key || (!machineOverrides && key[0] != 's'))
        return value; // Fast path: only "seat_" fields are logged.
    const std::string_view name(key);
    for (const auto& tuning : tuningOverrides)
        if (tuning.name.find('.') == std::string::npos && name == tuning.name) {
            if (tableLogLines++ < 400)
                log("Machine data %s: %.3f -> %.3f (%s)", key, value, tuning.value, tuning.source);
            return tuning.value;
        }
    if (name.rfind("seat_", 0) == 0 && tableLogLines++ < 400)
        log("Machine data %s = %.3f", key, value);
    return value;
}
std::optional<dtvr::TunableOverride> installTuning(std::string_view image) {
    std::vector<wchar_t> section(32768);
    const auto length = GetPrivateProfileSectionW(L"game_tuning", section.data(),
                                                  (DWORD)section.size(), controlsFile.c_str());
    // The API separates entries with NULs. Names and numbers are ASCII; anything
    // else becomes '?' and is rejected by the parser.
    std::string lines;
    for (DWORD i = 0; i < length; ++i)
        lines += section[i] == 0 ? '\n' : section[i] < 128 ? char(section[i]) : '?';
    std::vector<std::string> rejected;
    tuningOverrides = dtvr::parseTuning(lines, &rejected);
    for (const auto& line : rejected)
        log("Ignoring invalid [game_tuning] line in controls.ini: %s", line.c_str());
    log("Game tuning: %zu override(s) in controls.ini", tuningOverrides.size());
    if (gameBuild.readFloat) {
        if (install(gameBuild.readFloat, reinterpret_cast<void*>(floatHook),
                    reinterpret_cast<void**>(&floatOriginal)))
            log("Game tuning: camera tuning reader at %x", gameBuild.readFloat);
        else
            log("Game tuning: camera tuning reader unavailable");
    } else {
        const auto reader = dtvr::findTunableReader(image);
        if (!reader || !install(*reader, reinterpret_cast<void*>(tunableHook),
                                reinterpret_cast<void**>(&tunableOriginal)))
            log("Game tuning: camera tuning reader unavailable");
        else
            log("Game tuning: camera tuning reader at %x", *reader);
    }
    const auto table = dtvr::findTableReader(image);
    if (!table || !install(*table, reinterpret_cast<void*>(tableHook),
                           reinterpret_cast<void**>(&tableOriginal))) {
        log("Game tuning: machine data reader unavailable, machine overrides ignored");
        return std::nullopt;
    }
    log("Game tuning: machine data reader at %x", *table);
    char setting[8]{};
    const bool seatTravelOff =
        GetEnvironmentVariableA("DIRTTOWN_VR_DISABLE_SEAT_TRAVEL", setting, sizeof(setting)) == 1 &&
        setting[0] == '1';
    const auto seat = dtvr::configureSeatTravel(tuningOverrides, seatTravelOff);
    for (const auto& tuning : tuningOverrides)
        machineOverrides |= tuning.name.find('.') == std::string::npos;
    return seat;
}

float readPanelSetting(const wchar_t* key, float fallback, float low, float high) {
    wchar_t text[64]{};
    const auto length =
        GetPrivateProfileStringW(L"headset_ui", key, L"", text, std::size(text), controlsFile.c_str());
    if (!length)
        return fallback;
    wchar_t* end = nullptr;
    const float value = std::wcstof(text, &end);
    if (length == std::size(text) - 1 || end == text || *end || !std::isfinite(value) ||
        value < low || value > high) {
        log("Ignoring invalid [headset_ui] %ls in controls.ini", key);
        return fallback;
    }
    return value;
}

std::string modLoaderReference() {
    // Windows also ships version.dll. Identify the loader by its own exports
    // without loading another DLL or calling into third-party code.
    const auto loader = GetModuleHandleW(L"version.dll");
    if (!loader || !GetProcAddress(loader, "ModLoaderApi") ||
        !GetProcAddress(loader, "ModLoaderVersion"))
        return {};
    wchar_t path[32768];
    const auto length = GetModuleFileNameW(nullptr, path, std::size(path));
    if (!length || length >= std::size(path))
        return {};
    std::unique_ptr<FILE, decltype(&std::fclose)> file(_wfopen(path, L"rb"), std::fclose);
    if (!file || std::fseek(file.get(), 0, SEEK_END))
        return {};
    const long size = std::ftell(file.get());
    if (size <= 0 || size > 128 * 1024 * 1024 || std::fseek(file.get(), 0, SEEK_SET))
        return {};
    std::string bytes(size, '\0');
    if (std::fread(bytes.data(), 1, bytes.size(), file.get()) != bytes.size())
        return {};
    return bytes;
}
}
extern "C" __declspec(dllexport) DWORD WINAPI Initialize(LPVOID modulePointer) {
    auto module = static_cast<HMODULE>(modulePointer);
    wchar_t filename[32768];
    GetModuleFileNameW(module, filename, 32768);
    binaryDirectory = filename;
    binaryDirectory.resize(binaryDirectory.find_last_of(L"\\/") + 1);
    wchar_t directory[32768]{};
    const DWORD dirLength = GetEnvironmentVariableW(L"DIRTTOWN_VR_LOG_DIR", directory, 32768);
    if (dirLength >= 32768)
        return 1;
    outputDirectory = dirLength ? directory : binaryDirectory;
    if (outputDirectory.back() != L'\\' && outputDirectory.back() != L'/')
        outputDirectory += L'\\';
    wchar_t controls[32768]{};
    const DWORD controlsLength = GetEnvironmentVariableW(L"DIRTTOWN_VR_CONTROLS", controls, 32768);
    if (controlsLength >= 32768)
        return 1;
    controlsFile = controlsLength ? controls : (binaryDirectory + L"controls.ini");
    logFile = _wfopen((outputDirectory + L"inject.log").c_str(), L"w");
    panelSettings.distance = readPanelSetting(L"panel_distance", panelSettings.distance, .75f, 4.f);
    panelSettings.scale = readPanelSetting(L"panel_scale", panelSettings.scale, .5f, 2.f);
    panelSettings.hudZoom = readPanelSetting(L"hud_zoom", panelSettings.hudZoom, 1.f, 3.f);
    panelSettings.hudSpread = readPanelSetting(L"hud_spread", panelSettings.hudSpread, .3f, 1.f);
    base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    log("Dirt Town experimental renderer hook; base=%p", reinterpret_cast<void*>(base));
    char scaleText[64];
    const DWORD scaleLength =
        GetEnvironmentVariableA("DIRTTOWN_VR_RESOLUTION_SCALE", scaleText, sizeof(scaleText));
    if (scaleLength) {
        char* end = nullptr;
        if (scaleLength >= sizeof(scaleText))
            return 1;
        const float scale = std::strtof(scaleText, &end);
        if (end == scaleText || *end || !std::isfinite(scale) || scale < .25f || scale > 1.5f) {
            log("Invalid VR resolution scale: %s", scaleText);
            return 1;
        }
        resolutionScale = scale;
    }
    log("Per-eye resolution scale: %.3f of recommended width/height", resolutionScale);
    MODULEINFO game{};
    if (!GetModuleInformation(GetCurrentProcess(), GetModuleHandleW(nullptr), &game,
                              sizeof(game))) {
        log("Cannot read the loaded game module.");
        return 1;
    }
    try {
        gameBuild = dtvr::resolveGame({static_cast<const char*>(game.lpBaseOfDll), game.SizeOfImage},
                                      base, modLoaderReference());
        if (gameBuild.modLoaderUi)
            log("Dirt Town Mod Loader gameplay UI verified");
    } catch (const std::exception& e) {
        log("Unsupported executable: %s. Hooks not installed.", e.what());
        return 1;
    }
    log("%s signatures verified; play callers=%x/%x, SDL API=%x",
        gameBuild.edition == dtvr::GameEdition::full ? "Dirt Town" : "Dirt Town Demo",
        gameBuild.playCallers[0], gameBuild.playCallers[1], gameBuild.sdlApiTable);
    if (MH_Initialize() != MH_OK)
        return 1;
    try {
        dtvr::verifyCameraMath();
        dtvr::verifyControllerMapping();
        log("Camera/mirror math and controller mapping self-checks: passed");
    } catch (const std::exception& e) {
        log("%s", e.what());
        return 1;
    }
    char setting[16]{};
    GetEnvironmentVariableA("DIRTTOWN_VR_TAA", setting, sizeof(setting));
    antialiasing = std::strcmp(setting, "1") == 0;
    alternateEyes = GetEnvironmentVariableA("DIRTTOWN_VR_ALTERNATE_EYES", setting, sizeof(setting)) &&
                    std::strcmp(setting, "1") == 0;
    autoResolution =
        GetEnvironmentVariableA("DIRTTOWN_VR_DYNAMIC_RESOLUTION", setting, sizeof(setting)) &&
        std::strcmp(setting, "1") == 0;
    horizonLock = GetEnvironmentVariableA("DIRTTOWN_VR_HORIZON_LOCK", setting, sizeof(setting)) &&
                  std::strcmp(setting, "1") == 0;
    if (horizonLock && !lookInput.start())
        log("Horizon lock: mouse look listener unavailable; VR and gamepad sticks still adjust pitch");
    log("Horizon lock: %s", horizonLock ? "on (vehicle pitch ignored, look input kept)" : "off");
    if (GetEnvironmentVariableA("DIRTTOWN_VR_FOVEATION", setting, sizeof(setting))) {
        if (std::strcmp(setting, "fixed") == 0)
            foveationMode = FoveationMode::fixed;
        else if (std::strcmp(setting, "tracked") == 0)
            foveationMode = FoveationMode::tracked;
    }
    debugInput = GetEnvironmentVariableA("DIRTTOWN_VR_DEBUG_INPUT", setting, sizeof(setting)) > 0 &&
                 std::strcmp(setting, "1") == 0;
    gameUi.setup(base + gameBuild.sdlApiTable);
    // Optional: camera tuning still loads normally if this is unavailable.
    const auto seat = installTuning({static_cast<const char*>(game.lpBaseOfDll), game.SizeOfImage});
    const auto& hooks = gameBuild.hooks;
    bool ok = install(hooks.render, reinterpret_cast<void*>(renderHook),
                      reinterpret_cast<void**>(&renderOriginal));
    ok = install(hooks.vertex, reinterpret_cast<void*>(vertexHook),
                 reinterpret_cast<void**>(&vertexOriginal)) &&
         ok;
    ok = install(hooks.fragment, reinterpret_cast<void*>(fragmentHook),
                 reinterpret_cast<void**>(&fragmentOriginal)) &&
         ok;
    ok = install(hooks.projection, reinterpret_cast<void*>(projectionHook),
                 reinterpret_cast<void**>(&projectionOriginal)) &&
         ok;
    ok = install(hooks.resize, reinterpret_cast<void*>(resizeHook),
                 reinterpret_cast<void**>(&resizeOriginal)) &&
         ok;
    // Backend submission also catches SDL's submit-and-acquire-fence path.
    ok = install(hooks.submit, reinterpret_cast<void*>(submitHook),
                 reinterpret_cast<void**>(&submitOriginal)) &&
         ok;
    ok = install(hooks.keyboard, reinterpret_cast<void*>(keyboardHook),
                 reinterpret_cast<void**>(&keyboardOriginal)) &&
         ok;
    if (gameBuild.analogHasBindingGroup)
        ok = install(hooks.analog, reinterpret_cast<void*>(groupedAnalogHook),
                     reinterpret_cast<void**>(&groupedAnalogOriginal)) &&
             ok;
    else
        ok = install(hooks.analog, reinterpret_cast<void*>(analogHook),
                     reinterpret_cast<void**>(&analogOriginal)) &&
             ok;
    ok = install(hooks.acquireWindow, reinterpret_cast<void*>(acquireWindowHook),
                 reinterpret_cast<void**>(&acquireWindowOriginal)) &&
         ok;
    ok = install(hooks.drawUi, reinterpret_cast<void*>(drawUiHook),
                 reinterpret_cast<void**>(&drawUiOriginal)) &&
         ok;
    if (foveationMode != FoveationMode::off &&
        !install(hooks.beginRenderPass, reinterpret_cast<void*>(beginRenderPassHook),
                 reinterpret_cast<void**>(&beginRenderPassOriginal))) {
        log("Foveation disabled: SDL render pass hook unavailable");
        foveationMode = FoveationMode::off;
    }
    ok = install(hooks.endRenderPass, reinterpret_cast<void*>(endRenderPassHook),
                 reinterpret_cast<void**>(&endRenderPassOriginal)) &&
         ok;
    ok = install(hooks.uiNewFrame, reinterpret_cast<void*>(uiNewFrameHook),
                 reinterpret_cast<void**>(&uiNewFrameOriginal)) &&
         ok;
    ok = install(hooks.finalizeUi, reinterpret_cast<void*>(finalizeUiHook),
                 reinterpret_cast<void**>(&finalizeUiOriginal)) &&
         ok;
    if (!ok)
        return 1;
    vrRequested = GetEnvironmentVariableW(L"DIRTTOWN_VR_DIAGNOSTIC", nullptr, 0) == 0;
    char controllerSetting[8]{};
    GetEnvironmentVariableA("DIRTTOWN_VR_CONTROLLERS", controllerSetting,
                            sizeof(controllerSetting));
    controllersRequested = std::strcmp(controllerSetting, "0") != 0;
    if (vrRequested) {
        _wfreopen((outputDirectory + L"vr-runtime.log").c_str(), L"w", stdout);
        _dup2(_fileno(stdout), _fileno(stderr));
        setvbuf(stdout, nullptr, _IONBF, 0);
        log("OpenXR will connect when the game window starts rendering; automatic reconnect enabled.");
    }
    auto result = MH_EnableHook(MH_ALL_HOOKS);
    log("Enable hooks: %s", MH_StatusToString(result));
    if (result != MH_OK)
        return 1;
    if (!seat)
        log("Seat travel: game default");
    else if (seat->value == 0)
        log("Seat travel: disabled (%s)", seat->source);
    else
        log("Seat travel: %g (%s)", seat->value, seat->source);
    return 0;
}
BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH)
        DisableThreadLibraryCalls(module);
    if (reason == DLL_PROCESS_DETACH && reserved) {
        // The process is exiting under the loader lock. Let the OS and runtime
        // reclaim resources, including the loader's already-shutting-down state.
        controllers.release();
        foveation.release();
        transfer.release();
        xr.release();
    }
    return TRUE;
}
