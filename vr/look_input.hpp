#pragma once
#include <windows.h>
#include <xinput.h>
#include <algorithm>
#include <atomic>

namespace dtvr {
// Reports recent camera-look input that the VR mod does not generate itself:
// mouse movement over the focused game and a physical XInput right stick.
// Used only by horizon lock to tell look input apart from vehicle motion.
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
        // Low-level hooks see relative mouse motion even while the cursor is captured.
        if (code == HC_ACTION && message == WM_MOUSEMOVE && gameFocused())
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
            const int x = state.Gamepad.sThumbRX, y = state.Gamepad.sThumbRY;
            constexpr int deadzone = XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE;
            looking |= x * x + y * y > deadzone * deadzone;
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

    // True while the player moves a camera input, and briefly afterwards so
    // the game's camera smoothing can finish. vrStick reports the VR right stick.
    bool looking(bool vrStick, ULONGLONG graceMs = 300) {
        const auto now = GetTickCount64();
        if (vrStick || gamepadLooking())
            lastStick = now;
        const auto latest = std::max(lastStick, lastMouse.load(std::memory_order_relaxed));
        return latest && now - latest <= graceMs;
    }
};
} // namespace dtvr
