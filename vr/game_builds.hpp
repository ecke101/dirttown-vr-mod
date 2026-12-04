#pragma once
#include <array>
#include <cstdint>
#include <string_view>

namespace dtvr {
enum class GameEdition { demo, full };

inline constexpr std::string_view steamAppId(GameEdition edition) {
    return edition == GameEdition::full ? "5275590" : "5471710";
}

struct GameHooks {
    uint32_t render, vertex, fragment, projection, resize, submit, keyboard, analog;
};

inline constexpr unsigned demoViewSize = 0x6d0, fullViewSize = 0x850;
enum class SdlSlot : uint32_t {
    AttachVirtualJoystick = 28,
    DetachVirtualJoystick = 151,
    GetError = 294,
    GetKeyboardState = 401,
    IsGamepad = 608,
    OpenJoystick = 665,
    SetJoystickVirtualAxis = 825,
    SetJoystickVirtualButton = 827,
};

struct GameLayout {
    uint32_t viewSize, colorTarget, normalTarget, renderWidth;
    uint32_t playerEntity, machines, loaderCollection, secondLoaderCollection, dozerCollection;
};

struct GameBuild {
    GameEdition edition;
    GameHooks hooks;
    std::array<uint32_t, 2> playCallers;
    uint32_t onFoot, findLoader, findDozer, sdlApiTable;
    GameLayout layout;
};

// A file image uses section file offsets. Pass the actual module address for
// a loaded image, where section data and relocated pointers already use RVAs.
GameBuild resolveGame(std::string_view image, uintptr_t mappedBase = 0);
} // namespace dtvr
