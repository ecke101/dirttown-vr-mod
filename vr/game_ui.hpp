#pragma once
#include "game_builds.hpp"
#include "headset_ui.hpp"
#include "controller_mapping.hpp"
#include <cstddef>
#include <cstring>
#include <type_traits>

namespace dtvr {
// ImGui 1.92.9 on both verified editions. The desktop game can own input
// even when the runtime cannot display a second layer or panel capture fails.
inline bool uiCapturesInput(const void* context, bool pauseMenu, const PanelLayout* panel = nullptr) {
    if (pauseMenu || (panel && panel->desktop))
        return true;
    if (!context)
        return false;
    const auto* io = static_cast<const uint8_t*>(context) + 0x30;
    return io[0xc8] || io[0xc9] || io[0xca]; // WantCaptureMouse, WantCaptureKeyboard, WantTextInput
}

// The game links SDL 3.4 statically. These are the fields of the SDL GPU and
// event structs used by the verified dynamic API calls below.
struct SdlTextureInfo {
    uint32_t type, format, usage, width, height, layers, levels, samples, props;
};
struct SdlColorTarget {
    void* texture;
    uint32_t mip, layer;
    float clear[4];
    uint32_t load, store;
    void* resolveTexture;
    uint32_t resolveMip, resolveLayer;
    bool cycle, cycleResolve;
    uint8_t padding[2];
};
static_assert(sizeof(SdlTextureInfo) == 36 && sizeof(SdlColorTarget) == 64);

enum class SdlEventType : uint32_t {
    keyDown = 0x300,
    keyUp,
    motion = 0x400,
    buttonDown,
    buttonUp,
    wheel
};
struct SdlEventHeader {
    SdlEventType type;
    uint32_t reserved;
    uint64_t timestamp;
    uint32_t window, device;
};
union SdlEvent {
    struct {
        SdlEventHeader header;
        uint32_t state;
        float x, y, xrel, yrel;
    } motion;
    struct {
        SdlEventHeader header;
        uint8_t button;
        bool down;
        uint8_t clicks, padding;
        float x, y;
    } button;
    struct {
        SdlEventHeader header;
        float x, y;
        uint32_t direction;
        float mouseX, mouseY;
        int32_t integerX, integerY;
    } wheel;
    struct {
        SdlEventHeader header;
        uint32_t scancode, key;
        uint16_t mod, raw;
        bool down, repeat;
    } key;
    uint8_t padding[128];
};
static_assert(sizeof(SdlEventHeader) == 24 && sizeof(SdlEvent) == 128);

// ImGui 1.92.9 headers read by the fingerprinted SDL GPU renderer. It draws
// from buffers already uploaded for the whole viewport, advancing the index
// and vertex offsets even for lists with no commands.
struct GuiBuffer {
    int32_t size, capacity;
    void* data;
};
struct GuiListHeader {
    GuiBuffer commands, indices, vertices;
};
struct GuiDrawHeader {
    uint32_t valid;
    int32_t count, indices, vertices;
    GuiBuffer lists;
    UiPoint origin, size, scale;
    void* viewport;
};
static_assert(offsetof(GuiListHeader, indices) == 0x10 &&
              offsetof(GuiListHeader, vertices) == 0x20);
static_assert(offsetof(GuiDrawHeader, origin) == 0x20 && offsetof(GuiDrawHeader, viewport) == 0x38);

// Draw each list once, in ImGui order, into the same transparent overlay.
// Changing the local projection also moves its clip rectangles. The game's
// own pipeline blends the actual primitives, including the foreground last.
template <class Draw> void replayHud(const void* data, const PanelLayout& layout, Draw draw) {
    GuiDrawHeader original;
    std::memcpy(&original, data, sizeof(original));
    auto** lists = static_cast<void**>(original.lists.data);
    GuiListHeader prefix{};
    size_t next = 0;
    for (const auto& piece : layout.pieces) {
        if (piece.listIndex >= static_cast<size_t>(original.lists.size))
            return;
        // A command-free prefix accounts for earlier lists without replaying
        // their pixels or modifying the game's draw data.
        while (next < piece.listIndex) {
            GuiListHeader skipped;
            std::memcpy(&skipped, lists[next++], sizeof(skipped));
            prefix.indices.size += skipped.indices.size;
            prefix.vertices.size += skipped.vertices.size;
        }
        void* batch[] = {&prefix, lists[piece.listIndex]};
        auto view = original;
        view.count = 2;
        view.lists = {2, 2, batch};
        const auto& from = piece.source;
        const auto& to = piece.target;
        view.size = {original.size.x * from.width / to.width,
                     original.size.y * from.height / to.height};
        view.origin = {original.origin.x + from.x * original.size.x - to.x * view.size.x,
                       original.origin.y + from.y * original.size.y - to.y * view.size.y};
        view.scale = {original.scale.x * original.size.x / view.size.x,
                      original.scale.y * original.size.y / view.size.y};
        draw(&view);
    }
}

struct JobSelection {
    const uint8_t* first;
    const uint8_t* last;
    const uint8_t* capacity;
};
static_assert(sizeof(JobSelection) == 24);

inline size_t jobVectorSize(const JobSelection& vector, size_t stride, size_t limit) {
    const auto first = reinterpret_cast<uintptr_t>(vector.first);
    const auto last = reinterpret_cast<uintptr_t>(vector.last);
    const auto capacity = reinterpret_cast<uintptr_t>(vector.capacity);
    if (!first || last < first || capacity < last || (last - first) % stride)
        return 0;
    return std::min((last - first) / stride, limit);
}

using CountedJobSelection = CountedVector<uint8_t>;

inline size_t jobVectorSize(const CountedJobSelection& vector, size_t, size_t limit) {
    return std::min(vector.count(), limit);
}

template <class Vector>
inline Vector taskCardSelection(const Vector& pinned, uint8_t* storage, size_t jobs) {
    const auto count = jobVectorSize(pinned, 1, jobs);
    if (count && std::any_of(pinned.first, pinned.first + count, [](uint8_t v) {
            return v != 0;
        }))
        return pinned;
    // The tracker can have no pins even while the site has a current job list.
    std::fill(storage, storage + jobs, uint8_t{1});
    if constexpr (std::is_same_v<Vector, CountedJobSelection>)
        return {storage, jobs, jobs};
    else
        return {storage, storage + jobs, storage + jobs};
}

class GameUi {
    uintptr_t table = 0;
    void* overlay = nullptr;
    void* overlayDevice = nullptr;
    SdlTextureInfo overlayInfo{};
    UiPoint lastPosition{};
    UiPoint lastClickPosition{};
    ULONGLONG lastClick = 0;
    uint32_t pointerWindow = 0;
    bool down = false, backDown = false, previousSelect = true, previousBack = true;
    uint8_t clicks = 0;

    template <class T> T api(SdlSlot slot) const {
        return *reinterpret_cast<T*>(table + static_cast<uint32_t>(slot) * sizeof(void*));
    }
    bool push(SdlEvent& event) const {
        return api<bool (*)(SdlEvent*)>(SdlSlot::PushEvent)(&event);
    }
    bool button(bool press) {
        SdlEvent event{};
        event.button.header = {press ? SdlEventType::buttonDown : SdlEventType::buttonUp, 0, 0,
                               pointerWindow, 0};
        event.button.button = 1;
        event.button.down = press;
        event.button.clicks = clicks;
        event.button.x = lastPosition.x;
        event.button.y = lastPosition.y;
        return push(event);
    }
    bool escape(bool press) {
        SdlEvent event{};
        event.key.header = {press ? SdlEventType::keyDown : SdlEventType::keyUp, 0, 0,
                            pointerWindow, 0};
        event.key.scancode = 41; // SDL_SCANCODE_ESCAPE
        event.key.key = 27;      // SDLK_ESCAPE
        event.key.down = press;
        return push(event);
    }

  public:
    void setup(uintptr_t sdlTable) {
        table = sdlTable;
    }
    const char* driver(void* device) const {
        return api<const char* (*)(void*)>(SdlSlot::GetGPUDeviceDriver)(device);
    }
    uint32_t windowId(void* window) const {
        return api<uint32_t (*)(void*)>(SdlSlot::GetWindowID)(window);
    }
    bool windowSize(void* window, int& width, int& height) const {
        return api<bool (*)(void*, int*, int*)>(SdlSlot::GetWindowSize)(window, &width, &height) &&
               width > 0 && height > 0;
    }
    void* beginOverlay(void* command, void* window, unsigned width, unsigned height) {
        void* device = *static_cast<void**>(command);
        const auto format =
            api<uint32_t (*)(void*, void*)>(SdlSlot::GetGPUSwapchainTextureFormat)(device, window);
        if (!format)
            return nullptr;
        if (overlay && (overlayDevice != device || overlayInfo.width != width ||
                        overlayInfo.height != height || overlayInfo.format != format)) {
            api<void (*)(void*, void*)>(SdlSlot::ReleaseGPUTexture)(overlayDevice, overlay);
            overlay = nullptr;
        }
        if (!overlay) {
            // SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET and SDL_GPU_SAMPLECOUNT_1.
            overlayInfo = {0, format, 2, width, height, 1, 1, 0, 0};
            overlay = api<void* (*)(void*, const SdlTextureInfo*)>(SdlSlot::CreateGPUTexture)(
                device, &overlayInfo);
            overlayDevice = device;
        }
        if (!overlay)
            return nullptr;
        SdlColorTarget target{};
        target.texture = overlay;
        target.load = 1; // SDL_GPU_LOADOP_CLEAR, with transparent black.
        return api<void* (*)(void*, const SdlColorTarget*, uint32_t, const void*)>(
            SdlSlot::BeginGPURenderPass)(command, &target, 1, nullptr);
    }
    void* overlayTexture() const {
        return overlay;
    }
    bool pointerDown() const {
        return down;
    }
    uint64_t keys() const {
        return backDown ? uint64_t{1} << 41 : 0;
    }
    void releasePointer() {
        if (down)
            down = !button(false);
        if (backDown)
            backDown = !escape(false);
        previousSelect = previousBack = true;
    }
    void updatePointer(void* window, std::optional<UiPoint> hit, const HandInput& pointing,
                       const HandInput& scrolling, XrDuration period) {
        const auto id = windowId(window);
        int width = 0, height = 0;
        if (!id || !windowSize(window, width, height)) {
            releasePointer();
            return;
        }
        if (id != pointerWindow) {
            releasePointer();
            pointerWindow = id;
            lastClick = 0;
        }
        if (hit) {
            lastPosition = {hit->x * width, hit->y * height};
            SdlEvent event{};
            event.motion.header = {SdlEventType::motion, 0, 0, id, 0};
            event.motion.state = down;
            event.motion.x = lastPosition.x;
            event.motion.y = lastPosition.y;
            push(event);
            const float scroll = stickAxis(scrolling.y, .24f) / 32767.f;
            if (scroll != 0) {
                event = {};
                event.wheel.header = {SdlEventType::wheel, 0, 0, id, 0};
                event.wheel.y = scroll * 8.f * std::clamp(period / 1e9f, .001f, .1f);
                event.wheel.mouseX = lastPosition.x;
                event.wheel.mouseY = lastPosition.y;
                push(event);
            }
        }
        const bool select = pointing.primary || pointing.trigger > (previousSelect ? .45f : .65f);
        if (select && !previousSelect && hit && !down) {
            const auto now = GetTickCount64();
            const auto close = std::hypot(lastClickPosition.x - lastPosition.x,
                                          lastClickPosition.y - lastPosition.y) <= 8.f;
            clicks = lastClick && now - lastClick <= 400 && close && clicks == 1 ? 2 : 1;
            down = button(true);
            lastClick = now;
            lastClickPosition = lastPosition;
        } else if (!select && down) {
            down = !button(false);
        }
        const bool back = pointing.secondary || pointing.menu || scrolling.menu ||
                          (pointing.click && scrolling.click);
        if (back && !previousBack && !backDown)
            backDown = escape(true);
        else if (!back && backDown)
            backDown = !escape(false);
        previousSelect = select;
        previousBack = back;
    }
};
} // namespace dtvr
