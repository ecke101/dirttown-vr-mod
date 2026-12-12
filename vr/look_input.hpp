#pragma once
#include <windows.h>
#include <xinput.h>
#include <algorithm>
#include <atomic>
#include "controller_mapping.hpp"

namespace dtvr {
// Only pitch input should suspend vehicle compensation. Older dozer builds
// use LB + right stick for the blade.
inline bool vrPitchInput(const PadState& pad) {
    return pad.axes[3] != 0 && !pad.buttons[9];
}
inline bool gamepadPitchInput(const XINPUT_GAMEPAD& pad) {
    return std::abs(int(pad.sThumbRY)) > XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE;
}

class MousePitchInput {
    LONG previousY = 0;
    bool primed = false;

  public:
    bool moved(POINT point, bool focused) {
        const bool vertical = focused && primed && point.y != previousY;
        previousY = point.y;
        primed = focused;
        return vertical;
    }
};

class LookInputMonitor {
    static inline std::atomic<ULONGLONG> lastMouse{0};
    using GetState = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
    GetState getState = nullptr;
    bool connected[XUSER_MAX_COUNT]{};
    ULONGLONG nextScan = 0, lastStick = 0;
    bool started = false;

    static bool gameFocused() {
        DWORD process = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &process);
        return process == GetCurrentProcessId();
    }
    static LRESULT CALLBACK mouseHook(int code, WPARAM message, LPARAM data) {
        static MousePitchInput mouse;
        if (code == HC_ACTION && message == WM_MOUSEMOVE &&
            mouse.moved(reinterpret_cast<const MSLLHOOKSTRUCT*>(data)->pt, gameFocused()))
            lastMouse.store(GetTickCount64(), std::memory_order_relaxed);
        return CallNextHookEx(nullptr, code, message, data);
    }
    static DWORD WINAPI mouseThread(LPVOID) {
        HHOOK hook = SetWindowsHookExW(WH_MOUSE_LL, mouseHook, GetModuleHandleW(nullptr), 0);
        if (!hook)
            return 1;
        MSG message;
        while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        }
        UnhookWindowsHookEx(hook);
        return 0;
    }
    bool gamepadLooking() {
        if (!getState)
            return false;
        const auto now = GetTickCount64();
        // Polling an empty XInput slot is slow; look for new pads every two seconds.
        const bool scan = now >= nextScan;
        if (scan)
            nextScan = now + 2000;
        bool looking = false;
        for (DWORD i = 0; i < XUSER_MAX_COUNT; ++i) {
            if (!connected[i] && !scan)
                continue;
            XINPUT_STATE state{};
            connected[i] = getState(i, &state) == ERROR_SUCCESS;
            if (!connected[i])
                continue;
            looking |= gamepadPitchInput(state.Gamepad);
        }
        return looking;
    }

  public:
    // Returns false if the mouse listener could not start; gamepad checks still work.
    // Safe to call again: only the first call starts anything.
    bool start() {
        if (started)
            return true;
        started = true;
        if (auto xinput = LoadLibraryW(L"xinput1_4.dll"))
            getState = reinterpret_cast<GetState>(GetProcAddress(xinput, "XInputGetState"));
        HANDLE thread = CreateThread(nullptr, 0, mouseThread, nullptr, 0, nullptr);
        if (!thread)
            return false;
        CloseHandle(thread);
        return true;
    }

    // Keep pitch active briefly so the game's camera smoothing can finish.
    bool looking(bool vrStick, ULONGLONG graceMs = 300) {
        const auto now = GetTickCount64();
        if (vrStick || gamepadLooking())
            lastStick = now;
        const auto latest = std::max(lastStick, lastMouse.load(std::memory_order_relaxed));
        return latest && now - latest <= graceMs;
    }
};
} // namespace dtvr
