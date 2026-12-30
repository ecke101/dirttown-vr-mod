#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace dtvr {
enum class GameEdition { demo, full };

inline constexpr std::string_view steamAppId(GameEdition edition) {
    return edition == GameEdition::full ? "5275590" : "5471710";
}

struct GameHooks {
    uint32_t render, vertex, fragment, projection, resize, submit, keyboard, analog;
    uint32_t acquireWindow, drawUi, beginRenderPass, endRenderPass, uiNewFrame, finalizeUi;
};

inline constexpr unsigned demoViewSize = 0x6d0, fullViewSize = 0x850;
enum class SdlSlot : uint32_t {
    AttachVirtualJoystick = 28,
    BeginGPURenderPass = 32,
    CreateGPUTexture = 102,
    DetachVirtualJoystick = 151,
    EndGPURenderPass = 170,
    GetError = 294,
    GetGPUDeviceDriver = 300,
    GetGPUSwapchainTextureFormat = 303,
    GetKeyboardState = 401,
    GetWindowID = 544,
    GetWindowSize = 558,
    IsGamepad = 608,
    OpenJoystick = 665,
    PushEvent = 682,
    ReleaseGPUTexture = 720,
    SetJoystickVirtualAxis = 825,
    SetJoystickVirtualButton = 827,
    WaitAndAcquireGPUSwapchainTexture = 1204,
};

struct GameLayout {
    uint32_t viewSize, colorTarget, normalTarget, renderWidth;
    uint32_t playerEntity, machines, loaderCollection, secondLoaderCollection, dozerCollection;
    uint32_t equippedTool;
    // Relative to the machine in the full game and the dozer in the demo.
    uint32_t gradeHold, tiltLocked;
    bool countedVectors = false;
};

// Since 27535554 the machine list, jobs and pinned flags store element
// counts instead of end pointers.
template <class T> struct CountedVector {
    const T* first;
    std::size_t size, capacity;

    std::size_t count() const {
        return first && size <= capacity ? size : 0;
    }
};
static_assert(sizeof(CountedVector<uint8_t>) == 24);

struct TaskCardLayout {
    uint32_t worldFromStack, selectionFromStack, jobs;
    // Arguments to the game's task widget, in calling order.
    uint32_t widgetState, active, arg3, arg4, arg5, arg6, arg8;
    // Zero means inline in the world. In staging5 active, args 3, 4 and 8
    // share one parent object, while arg 5 belongs to another.
    uint32_t statePointer = 0, arg5Pointer = 0;
};

struct GameBuild {
    GameEdition edition;
    GameHooks hooks;
    std::array<uint32_t, 2> playCallers;
    uint32_t onFoot, findLoader, findDozer, sdlApiTable, selectTool;
    uint32_t guiContext, setUiScale, nativeUiScale;
    uint32_t loadControls, loadControlsEnd, readFloat;
    uint32_t playUiCaller, finalizePlayUiCaller, taskVisibilityOffset, pauseVisibilityOffset, taskWidget;
    TaskCardLayout taskCard;
    GameLayout layout;
    bool analogHasBindingGroup, directDozerSticks;
    bool modLoaderUi = false;
};

// A file image uses section file offsets. Pass the actual module address for
// a loaded image, where section data and relocated pointers already use RVAs.
// Only supply the on-disk executable when Dirt Town Mod Loader is present.
GameBuild resolveGame(std::string_view image, uintptr_t mappedBase = 0,
                      std::string_view modLoaderFile = {});
} // namespace dtvr
