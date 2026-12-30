#include "game_math.hpp"
#include "controller_mapping.hpp"
#include "controller_settings.hpp"
#include "eye_distance.hpp"
#include "foveation.hpp"
#include "headset_hud.hpp"
#include "headset_ui.hpp"
#include "game_ui.hpp"
#include "horizon_lock.hpp"
#include "look_input.hpp"
#include "game_tuning.hpp"
#include "mod_loader.hpp"
#include <cstdio>
#include <limits>

namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
std::array<XrCompositionLayerProjectionView, 2> submittedProjections;
XrResult XRAPI_CALL captureProjection(XrSession, const XrFrameEndInfo* end) {
    if (end->layerCount != 1 || end->layers[0]->type != XR_TYPE_COMPOSITION_LAYER_PROJECTION)
        return XR_ERROR_LAYER_INVALID;
    const auto* layer = reinterpret_cast<const XrCompositionLayerProjection*>(end->layers[0]);
    if (layer->viewCount != 2)
        return XR_ERROR_LAYER_INVALID;
    std::copy_n(layer->views, 2, submittedProjections.begin());
    return XR_SUCCESS;
}

void verifyModLoaderUi() {
    using namespace dtvr;
    struct Fixture {
        uint32_t rva, mouse, hud, late, page;
        bool classic;
    };
    // The classic kit locates the HUD and mouse by their linked destinations.
    // Use synthetic sites for those two instructions, as their offsets can vary.
    const Fixture fixtures[] = {
        {0x7c18b0, 0x5300, 0x8db0, 0x8de6, 0x2804000, true},
        {0x899ef0, 0x5910, 0x8e21, 0x8e66, 0x4000000, false},
        {0x909040, 0x5aa0, 0xf357, 0x91b6, 0x4500000, false},
        {0x985230, 0x5d60, 0xf61a, 0x94c6, 0x4800000, false},
        {0x969d30, 0x7600, 0x10d74, 0xa916, 0x4900000, false},
        {0x919240, 0x6e2f, 0xb74d, 0xb7d8, 0x4900000, false},
    };
    for (const auto& f : fixtures) {
        const unsigned length = f.classic ? 8 : 7;
        std::string original(0x11000, '\0');
        original[f.hud] = original[f.late] = '\xe8';
        original.replace(f.mouse, length, f.classic ? "\x40\x3a\xb4\x24\x90\x02\0\0"
                                                     : "\x3a\x9c\x24\xf0\x02\0\0",
                         length);
        if (f.rva == 0x919240)
            original.replace(f.mouse, length, "\x3a\x84\x24\x60\x04\0\0", length);
        auto patched = original;
        auto branch = [&](uint32_t at, char opcode, uint32_t entry) {
            patched[at] = opcode;
            const uint32_t displacement = f.page + entry - (f.rva + at + 5);
            std::memcpy(patched.data() + at + 1, &displacement, 4);
        };
        branch(f.hud, '\xe8', 0x40);
        branch(f.late, '\xe8', f.classic ? 0x3c0 : 0x60);
        const auto callsOnly = patched;
        branch(f.mouse, '\xe9', f.classic ? 0x290 : 0xa0);
        patched.replace(f.mouse + 5, length - 5, length - 5, '\x90');
        auto normalized = patched;
        require(normalizeLoaderUi(f.rva, normalized, original) && normalized == callsOnly,
                "Mod Loader UI comparison changed more than the mouse instruction");
        for (auto offset : {f.hud + 1, f.late + 1, f.mouse, f.mouse + 2, f.mouse + length - 1}) {
            auto invalid = patched;
            invalid[offset] ^= 1;
            require(!normalizeLoaderUi(f.rva, invalid, original), "Accepted unrelated UI patch");
        }
        require(!normalizeLoaderUi(f.rva + 1, patched, original), "Accepted unknown UI layout");
    }
}

void verifyDefaultDozerSticks() {
    using namespace dtvr;
    wchar_t folder[MAX_PATH + 1]{}, file[MAX_PATH + 1]{};
    const auto length = GetTempPathW(MAX_PATH + 1, folder);
    require(length && length <= MAX_PATH && GetTempFileNameW(folder, L"dvr", 0, file),
            "Cannot create temporary controls file");
    const auto legacy = readControllerSettings(file);
    DeleteFileW(file);
    for (const auto& settings : {ControllerSettings{}, legacy}) {
        require(!settings.dozerBladeOnLeft, "The dozer stick swap must be opt-in");
        ControllerInput input{};
        input.focused = input.seated = input.dozer = input.directDozerSticks = true;
        input.hands[0] = {1, 1, 0, 0, true};
        input.hands[1].active = true;
        auto pad = mapControllers(input, settings);
        require(vehicleAnalogControl(pad, 10, 1, 0) == 1 &&
                    vehicleAnalogControl(pad, 11, 1, 0) == 1 &&
                    pad.dozerBladeStick == std::array<float, 2>{},
                "The left dozer stick must only drive and steer by default");
        std::swap(input.hands[0], input.hands[1]);
        pad = mapControllers(input, settings);
        require(vehicleAnalogControl(pad, 4, 1, 0) == -1 &&
                    vehicleAnalogControl(pad, 5, 1, 0) == -1 &&
                    pad.dozerDriveStick == std::array<float, 2>{},
                "The right dozer stick must only lift and roll the blade by default");
    }
}

void verifyRenderPerformance() {
    using namespace dtvr;
    EyeSchedule schedule;
    require(schedule.select(true) == bothEyes, "Alternate eyes must start with a stereo pair");
    schedule.submitted(bothEyes);
    require(schedule.select(true) == 1 && schedule.select(false) == bothEyes,
            "The default mode must keep rendering both eyes");
    schedule.submitted(1);
    require(schedule.select(true) == 2 && schedule.sample(0) == 2 && schedule.sample(1) == 1,
            "The unrendered eye must keep its temporal sample number");
    schedule.submitted(2);
    schedule.invalidate();
    require(schedule.select(true) == bothEyes, "Tracking and resize must refresh both eyes");

    XrBridge xr;
    xr.requirements.minFeatureLevel = D3D_FEATURE_LEVEL_10_0;
    require(xr.minimumD3D12Level() == D3D_FEATURE_LEVEL_11_0,
            "D3D11 runtimes must not lower the D3D12 device minimum below 11_0");
    xr.requirements.minFeatureLevel = D3D_FEATURE_LEVEL_12_0;
    require(xr.minimumD3D12Level() == D3D_FEATURE_LEVEL_12_0,
            "Higher OpenXR GPU requirements must be preserved");
    xr.xrEndFrame = captureProjection;
    xr.views[0].fov.angleLeft = -.8f;
    xr.views[1].fov.angleLeft = -.7f;
    xr.views[1].pose.position.x = .035f;
    xr.frameBegun = true;
    xr.endFrame(true);
    xr.views[0].fov.angleLeft = -.82f;
    xr.views[1].fov.angleLeft = -.72f;
    xr.views[1].pose.position.x = .041f;
    xr.frameBegun = true;
    xr.endFrame(true, nullptr, 1);
    require(submittedProjections[0].fov.angleLeft == -.82f &&
                submittedProjections[1].fov.angleLeft == -.7f &&
                submittedProjections[1].pose.position.x == .035f,
            "Reused eye images must keep their original OpenXR pose and field of view");

    DynamicResolution resolution;
    for (unsigned i = 0; i < 50; ++i)
        resolution.observe(20, 10, 0);
    require(resolution.percent() == 100, "A single late interval caused resolution to drop");
    for (unsigned i = 0; i < 2000; ++i)
        resolution.observe(20, 10, 0);
    require(resolution.percent() == 65 && resolution.extent(2000) == 1300,
            "Dynamic resolution did not respect its minimum render extent");
    for (unsigned i = 0; i < 2500; ++i)
        resolution.observe(10, 10, 0);
    require(resolution.percent() == 65, "Dynamic resolution increased without wait headroom");
    for (unsigned i = 0; i < 2500; ++i)
        resolution.observe(10, 10, 5);
    require(resolution.percent() > 65 && resolution.percent() <= 100,
            "Dynamic resolution did not recover under sustained headroom");
    require(foveatedRate(0, 0) == 0 && foveatedRate(.29f, 0) == 4 &&
                foveatedRate(0, .29f) == 1 && foveatedRate(.4f, .4f) == 5,
            "Incorrect foveated shading rate bands");
    XrView eye{XR_TYPE_VIEW};
    eye.pose.orientation.w = 1.f;
    eye.fov = {-.8f, .8f, .8f, -.8f};
    const auto center = foveationCenter(eye, {});
    const XrQuaternionf right{0, -.2f, 0, std::sqrt(.96f)};
    require(std::abs(center.x - .5f) < 1e-5f && foveationCenter(eye, right).x > center.x,
            "Eye gaze did not shift shading in the rendered eye's coordinates");
}
void verifyGameplayHudControl() {
    using namespace dtvr;
    GameplayHudControl hud;
    ControllerInput input;
    ControllerSettings settings;
    require(!hud.visible(), "Gameplay HUD should start hidden");
    require(hud.update(true, true, input, settings) && hud.visible(),
            "F4 did not show the HUD without controllers");
    require(!hud.update(true, true, input, settings) && hud.visible(), "Held F4 repeated");
    hud.update(true, false, input, settings);
    require(hud.update(true, true, input, settings) && !hud.visible(), "F4 did not hide the HUD");

    input.focused = input.hands[0].active = input.hands[1].active = true;
    input.hands[0].grip = 1;
    input.hands[1].secondary = true;
    auto sample = input;
    require(hud.update(true, false, sample, settings) && hud.visible() &&
                !mapControllers(sample).buttons[1],
            "HUD shortcut failed or triggered grade hold");
    input.hands[0].grip = 0;
    sample = input;
    require(!hud.update(true, false, sample, settings) && !mapControllers(sample).buttons[1],
            "Releasing the grip before B leaked a grade hold press");
    input.hands[1].secondary = false;
    hud.update(true, false, input, settings);
    input.hands[1].secondary = true;
    require(!hud.update(true, false, input, settings) && mapControllers(input).buttons[1],
            "B alone stopped toggling grade hold");
    input.hands[1].secondary = false;
    hud.update(true, false, input, settings);
    input.hands[0].grip = input.hands[1].grip = 1;
    input.hands[1].secondary = true;
    require(!hud.update(true, false, input, settings) &&
                (mapControllers(input).keys & (uint64_t{1} << 11)),
            "HUD shortcut interfered with free tilt");
    input.hands[1].grip = 0;
    input.hands[1].secondary = false;
    hud.update(true, false, input, settings);
    settings.swapHands = true;
    std::swap(input.hands[0], input.hands[1]);
    input.hands[0].secondary = true;
    require(!hud.update(false, true, input, settings) && input.hands[0].secondary &&
                !hud.update(true, true, input, settings) && hud.visible(),
            "A menu input toggled the HUD or swallowed the back button");
    input.hands[0].secondary = false;
    hud.update(true, false, input, settings);
    input.hands[0].secondary = true;
    require(hud.update(true, false, input, settings) && !hud.visible() &&
                !input.hands[0].secondary,
            "HUD shortcut did not follow hand swapping");
}

void verifyHudReplay() {
    using namespace dtvr;
    // The foreground has marks in opposite corners. Cropping its bounding
    // rectangle from a combined texture used to duplicate the machine window.
    GuiListHeader machine{}, hidden{}, foreground{};
    machine.indices.size = 12;
    machine.vertices.size = 8;
    hidden.indices.size = 6;
    hidden.vertices.size = 4;
    void* lists[] = {&machine, &hidden, &foreground};
    GuiDrawHeader data{1, 3, 30, 20, {3, 3, lists}, {32, 16}, {800, 600}, {2, 2}, nullptr};
    Eye target;
    target.width = 2560;
    target.height = 1600;
    const auto layout =
        hudPanelLayout({{0, 0, 0, 1}, {0, 0, -1.65f}}, target, 1600, 1200,
                       arrangeHud({{{0, .85f, .10f, .15f}, false, 0}, {{0, 0, 1, 1}, true, 2}}));
    int calls = 0;
    replayHud(&data, layout, [&](const GuiDrawHeader* view) {
        auto** batch = static_cast<void**>(view->lists.data);
        const auto* prefix = static_cast<const GuiListHeader*>(batch[0]);
        require(calls < 2 && view->lists.size == 2 && prefix->commands.size == 0 &&
                    batch[1] == (calls ? &foreground : &machine) &&
                    prefix->indices.size == (calls ? 18 : 0) &&
                    prefix->vertices.size == (calls ? 12 : 0),
                "HUD replay duplicated a list or lost its uploaded buffer offsets");
        const auto& piece = layout.pieces[calls++];
        const auto x = data.origin.x + piece.source.x * data.size.x;
        const auto y = data.origin.y + piece.source.y * data.size.y;
        require(std::abs((x - view->origin.x) / view->size.x - piece.target.x) < 1e-5f &&
                    std::abs((y - view->origin.y) / view->size.y - piece.target.y) < 1e-5f &&
                    std::abs(view->scale.x * piece.source.width * 800 - piece.target.width * 1600) <
                        .01f &&
                    std::abs(view->scale.y * piece.source.height * 600 -
                             piece.target.height * 1200) < .01f,
                "HUD projection and clip rectangles disagree");
    });
    require(calls == 2 && data.lists.data == lists && data.size.x == 800 &&
                layout.crop.width == 1 && layout.crop.height == 1,
            "HUD replay changed the original viewport or cropped the arranged overlay");
}

void verifyMenuButton() {
    using namespace dtvr;
    std::array<void*, size_t(SdlSlot::PushEvent) + 1> table{};
    table[size_t(SdlSlot::GetWindowID)] = reinterpret_cast<void*>(+[](void*) { return 1u; });
    table[size_t(SdlSlot::GetWindowSize)] = reinterpret_cast<void*>(+[](void*, int* w, int* h) {
        *w = 1280;
        *h = 720;
        return true;
    });
    table[size_t(SdlSlot::PushEvent)] = reinterpret_cast<void*>(+[](SdlEvent*) { return true; });
    for (bool swap : {false, true}) {
        GameUi ui;
        ui.setup(reinterpret_cast<uintptr_t>(table.data()));
        ControllerSettings settings;
        settings.swapHands = swap;
        ControllerInput input{};
        input.focused = input.hands[0].active = input.hands[1].active = true;
        const auto sample = [&](bool pressed) {
            input.hands[0].menu = pressed;
            require(mapControllers(input, settings).buttons[6] == pressed,
                    "Physical Menu did not control pause");
            const unsigned pointer = swap ? 0 : 1;
            ui.updatePointer(nullptr, {}, input.hands[pointer], input.hands[pointer ^ 1], 0);
            require(ui.keys() == (pressed ? uint64_t{1} << 41 : 0),
                    "Physical Menu did not control Back");
        };
        sample(false);
        sample(true);
        sample(true);
        sample(false);
    }
}

void verifyUiFocus() {
    using namespace dtvr;
    std::array<uint8_t, 0x30 + 0xcb> context{};
    PanelLayout panel{};
    require(!uiCapturesInput(nullptr, false) && !uiCapturesInput(context.data(), false, &panel),
            "A passive gameplay HUD blocked controllers");
    require(uiCapturesInput(nullptr, true), "A pause menu without a VR panel leaked input");
    for (unsigned flag : {0xc8, 0xc9, 0xca}) {
        context[0x30 + flag] = 1;
        require(uiCapturesInput(context.data(), false) &&
                    uiCapturesInput(context.data(), false, &panel),
                "A dialog did not block gameplay with and without a panel");
        context[0x30 + flag] = 0;
        require(!uiCapturesInput(context.data(), false), "Closing the dialog kept input blocked");
    }
    panel.desktop = true;
    require(uiCapturesInput(nullptr, false, &panel), "Desktop menus lost pointer input");
}

void verifyHeadsetUi() {
    using namespace dtvr;
    const XrPosef head{{0, 0, 0, 1}, {0, 1.65f, 0}};
    Eye target;
    target.width = 2560;
    target.height = 1600;
    // Gameplay HUD: the wheel layer keeps its place on the line of sight.
    const XrPosef locked{{0, 0, 0, 1}, {0, 0, -1.65f}};
    const auto wheel = hudPanelLayout(locked, target, 3840, 2160,
                                      arrangeHud({{{.36f, .25f, .28f, .5f}, true}}));
    require(std::abs(wheel.pose.position.x) < 1e-4f && std::abs(wheel.pose.position.y) < 1e-4f &&
                wheel.pose.position.z == -1.65f && std::abs(wheel.size.width - .56f) < 1e-4f &&
                std::abs(wheel.size.height - .5625f) < 1e-4f && !wheel.desktop &&
                wheel.pieces.size() == 1,
            "A centred HUD element moved off the line of sight");
    // Corner elements, as the full game draws them, are enlarged and pulled
    // inward as groups without overlapping each other or the prompt bar.
    const std::vector<HudElement> hud{{{.38f, .91f, .24f, .07f}, true},   // prompts
                                      {{.79f, 0, .21f, .24f}, false},     // job tracker
                                      {{.86f, .73f, .14f, .27f}, false},  // levers
                                      {{.91f, .94f, .09f, .06f}, false},  // balance
                                      {{0, .85f, .10f, .15f}, false},     // machine
                                      {{0, 0, .10f, .06f}, false}};       // dump
    const auto arranged = arrangeHud(hud);
    require(arranged.size() == hud.size(), "HUD elements were dropped");
    auto center = [](const UiCrop& a) { return UiPoint{a.x + a.width / 2, a.y + a.height / 2}; };
    auto overlap = [](const UiCrop& a, const UiCrop& b) {
        return a.x < b.x + b.width && b.x < a.x + a.width && a.y < b.y + b.height &&
               b.y < a.y + a.height;
    };
    require(arranged[0].target.x == hud[0].area.x && arranged[0].target.y == hud[0].area.y &&
                arranged[0].target.width == hud[0].area.width,
            "The fixed HUD layer moved");
    for (size_t i = 1; i < arranged.size(); ++i) {
        const auto from = center(arranged[i].source), to = center(arranged[i].target);
        require(std::abs(to.x - .5f) <= std::abs(from.x - .5f) + 1e-4f &&
                    std::abs(to.y - .5f) <= std::abs(from.y - .5f) + 1e-4f &&
                    std::abs(arranged[i].target.width -
                             arranged[i].source.width * PanelSettings{}.hudZoom) < 1e-4f &&
                    !overlap(arranged[i].target, hudKeepOut),
                "A corner HUD element was not enlarged, pulled inward and kept off the wheel");
    }
    // Levers and balance share a corner: their relative layout scales together.
    require(std::abs((arranged[3].target.x - arranged[2].target.x) -
                     (hud[3].area.x - hud[2].area.x) * PanelSettings{}.hudZoom) < 1e-4f,
            "A HUD corner group lost its internal layout");
    const size_t groups[] = {0, 1, 2, 2, 3, 4}; // Same-corner pieces may touch.
    for (size_t i = 0; i < arranged.size(); ++i)
        for (size_t j = i + 1; j < arranged.size(); ++j)
            require(groups[i] == groups[j] || !overlap(arranged[i].target, arranged[j].target),
                    "Rearranged HUD elements overlap");
    // At minimum spread the tracker and levers used to overlap vertically.
    // Also cover the largest zoom, where both extend past the screen edges.
    for (float zoom : {1.f, 1.3f, 3.f}) {
        for (float spread : {.3f, .65f, 1.f}) {
            PanelSettings settings;
            settings.hudZoom = zoom;
            settings.hudSpread = spread;
            const auto dense = arrangeHud(hud, settings);
            for (size_t i = 1; i < dense.size(); ++i) {
                require(!overlap(dense[i].target, hudKeepOut), "HUD covers the wheel");
                for (size_t j = 0; j < i; ++j)
                    require(groups[i] == groups[j] || !overlap(dense[i].target, dense[j].target),
                            "HUD groups overlap at a supported zoom and spread");
            }
        }
    }
    const auto full = hudPanelLayout(locked, target, 3840, 2160, arranged);
    for (const auto& piece : full.pieces)
        require(piece.target.x >= -1e-4f && piece.target.y >= -1e-4f &&
                    piece.target.x + piece.target.width <= 1 + 1e-4f &&
                    piece.target.y + piece.target.height <= 1 + 1e-4f,
                "A HUD piece falls outside its panel");
    const auto panel = panelLayout(menuPanelPose(head), target, 3840, 2160, true);
    require(panel.pixels.width == 2560 && panel.pixels.height == 1440,
            "The menu panel changed the window aspect ratio");
    const auto larger = panelLayout(menuPanelPose(head, 2.5f), target, 3840, 2160, true, {}, 1.5f);
    require(larger.pose.position.z == -2.5f && larger.size.width == panel.size.width * 1.5f &&
                std::abs(larger.size.height - panel.size.height * 1.5f) < 1e-5f &&
                larger.pixels.width == panel.pixels.width &&
                larger.pixels.height == panel.pixels.height,
            "Panel preferences did not preserve the aspect ratio and pixel extent");
    XrPosef pointer = head;
    pointer.position.y = panel.pose.position.y;
    auto hit = hitPanel(pointer, panel);
    require(hit && std::abs(hit->x - .5f) < 1e-5f && std::abs(hit->y - .5f) < 1e-5f,
            "The controller ray missed the panel center");
    pointer.position.x += panel.size.width / 2;
    require(!hitPanel(pointer, panel), "Panel decoration accepted a game click");
    pointer.position = panel.pose.position;
    pointer.position.z -= .1f;
    require(!hitPanel(pointer, panel), "The controller ray accepted a hit from behind");
    require(headsetUiScale(3840, 2160, 1.f) == 2.5f && headsetUiScale(1920, 1080, 2.f) == 2.f,
            "VR UI scaling failed to enlarge small controls or preserve larger native settings");
    ControllerInput input;
    ControllerSettings settings;
    input.focused = input.hands[0].active = input.hands[1].active = true;
    input.hands[0].grip = 1.f;
    require(!taskShortcut(input, settings), "Gripping alone revealed the task card");
    input.hands[1].primary = true;
    require(taskShortcut(input, settings), "The two-hand gesture did not reveal the task card");
    settings.swapHands = true;
    require(!taskShortcut(input, settings), "Task gesture used the wrong hands");
    std::swap(input.hands[0], input.hands[1]);
    require(taskShortcut(input, settings), "Task gesture did not follow hand swapping");
    input.focused = false;
    require(!taskShortcut(input, settings), "Task gesture stayed active after focus loss");
    const uint8_t pinned[] = {0, 1, 0}, unpinned[] = {0, 0, 0};
    uint8_t fallback[3]{};
    const auto selected = taskCardSelection(JobSelection{pinned, pinned + 3, pinned + 3}, fallback, 3);
    require(selected.first == pinned, "The task card ignored the native pinned jobs");
    const auto all = taskCardSelection(JobSelection{unpinned, unpinned + 3, unpinned + 3}, fallback, 3);
    require(all.first == fallback && jobVectorSize(all, 1, 3) == 3 &&
                std::all_of(all.first, all.last,
                            [](uint8_t v) {
                                return v == 1;
                            }),
            "The task card treated an unpinned site as empty");
    const CountedJobSelection counted{pinned, 3, 5};
    require(jobVectorSize(counted, 0xd0, 1024) == 3 && jobVectorSize(counted, 1, 2) == 2 &&
                taskCardSelection(counted, fallback, 3).first == pinned,
            "The task card misread element counts or discarded pinned jobs");
    std::fill_n(fallback, 3, 0);
    const auto flags = taskCardSelection(CountedJobSelection{unpinned, 3, 3}, fallback, 3);
    require(flags.first == fallback && flags.size == 3 && flags.capacity == 3 &&
                fallback[0] && fallback[1] && fallback[2],
            "The task card did not return a counted selection for an unpinned site");
    require(!CountedJobSelection{nullptr, 3, 3}.count() && !CountedJobSelection{pinned, 4, 3}.count(),
            "Invalid counted vectors must be treated as empty");
}
void verifyToolBelt() {
    using namespace dtvr;
    ToolBeltControl belt;
    ControllerInput input;
    ControllerSettings settings;
    auto& right = input.hands[1];
    input.focused = right.active = true;
    PadState pad;
    const auto sample = [&](bool onFoot = true) {
        pad = mapControllers(input, settings);
        return belt.update(input, settings, onFoot, pad);
    };
    right.grip = .9f;
    right.x = .9f;
    require(sample(false) == 0 && !belt.visible() && pad.buttons[10] && pad.axes[2],
            "The tool belt changed vehicle controls");
    require(sample() == 0 && belt.visible() && !pad.buttons[10] && !pad.axes[2],
            "Opening the belt with the stick deflected changed tools or moved the camera");
    right.x = 0.f;
    require(sample() == 0, "A centered stick changed tools");
    right.x = .8f;
    require(sample() == 1 && sample() == 0, "A held right flick must advance the belt once");
    right.x = -.8f;
    require(sample() == 0, "Crossing sides before recentering changed tools");
    right.x = 0.f;
    require(sample() == 0, "Recentering changed tools");
    right.x = -.8f;
    require(sample() == -1, "A left flick did not select the previous tool");
    right.grip = 0.f;
    require(sample() == 0 && !belt.visible() && !pad.axes[2],
            "Grip release moved the camera before recentering");
    right.x = 0.f;
    require(sample() == 0, "Recentering after grip release changed tools");
    right.x = .9f;
    require(sample() == 0 && pad.axes[2], "Grip release did not restore camera input");
    settings.swapHands = true;
    input.hands[0].active = true;
    input.hands[0].grip = .9f;
    require(sample() == 0 && belt.visible(), "The tool belt did not follow hand swapping");
    input.focused = false;
    require(sample() == 0 && !belt.visible(), "Focus loss left the tool belt open");
    require(nextTool({true, 0}, 1) == 3 && nextTool({true, 0}, -1) == 2 &&
                nextTool({true, 7}, 1) == 5 && nextTool({true, 6}, -1) == 4,
            "The full game did not cycle tools in belt order");
    require(nextTool({false, 0}, -1) == 4 && nextTool({false, 4}, 1) == 0,
            "The demo belt did not wrap between its first and last tools");
}
void verifyFrameCleanup() {
    using namespace dtvr;
    for (bool panel : {false, true}) {
        XrBridge xr;
        xr.running = xr.frameBegun = true;
        (panel ? xr.panel : xr.eyes[1]).ready = true;
        xr.xrReleaseSwapchainImage = [](XrSwapchain, const XrSwapchainImageReleaseInfo*) {
            return XR_ERROR_SESSION_LOST;
        };
        bool failed = false;
        try {
            xr.endFrame(false);
        } catch (const std::runtime_error&) {
            failed = true;
        }
        require(failed && xr.quit && !xr.frameBegun,
                "A failed image release left the session in a started frame");
        xr.endFrame(false); // Cleanup must not retry a release on the lost session.
    }

    XrBridge xr;
    xr.running = xr.frameBegun = true;
    xr.xrAcquireSwapchainImage = [](XrSwapchain, const XrSwapchainImageAcquireInfo*, uint32_t*) {
        return XR_SUCCESS;
    };
    xr.xrWaitSwapchainImage = [](XrSwapchain, const XrSwapchainImageWaitInfo*) {
        return XR_ERROR_INSTANCE_LOST;
    };
    try {
        xr.acquireImage(xr.panel);
    } catch (const std::runtime_error&) {
    }
    require(xr.quit && !xr.frameBegun && !xr.panel.ready,
            "An interrupted image wait left a reusable session");
}

void verifyStereoFrameTracking() {
    using namespace dtvr;
    XrBridge xr;
    xr.running = true;
    xr.xrPollEvent = [](XrInstance, XrEventDataBuffer*) { return XR_EVENT_UNAVAILABLE; };
    xr.xrWaitFrame = [](XrSession, const XrFrameWaitInfo*, XrFrameState* frame) {
        ++frame->predictedDisplayTime;
        frame->shouldRender = XR_TRUE;
        return XR_SUCCESS;
    };
    xr.xrBeginFrame = [](XrSession, const XrFrameBeginInfo*) { return XR_SUCCESS; };
    xr.xrEndFrame = [](XrSession, const XrFrameEndInfo* end) {
        if (end->displayTime == 1)
            require(end->layerCount == 1 &&
                        end->layers[0]->type == XR_TYPE_COMPOSITION_LAYER_QUAD,
                    "The menu frame did not submit a quad layer");
        if (end->displayTime == 2) {
            require(end->layerCount == 1 &&
                        end->layers[0]->type == XR_TYPE_COMPOSITION_LAYER_PROJECTION,
                    "The first gameplay frame did not submit a projection layer");
            const auto& projection =
                *reinterpret_cast<const XrCompositionLayerProjection*>(end->layers[0]);
            require(projection.viewCount == 2 &&
                        std::abs(projection.views[1].pose.position.x -
                                 projection.views[0].pose.position.x - .064f) < 1e-5f &&
                        projection.views[0].pose.orientation.y == -.05f &&
                        projection.views[1].pose.orientation.y == -.05f,
                    "The projection layer lost the runtime's individual eye poses");
        }
        return XR_SUCCESS;
    };
    xr.xrLocateViews = [](XrSession, const XrViewLocateInfo* info, XrViewState* state, uint32_t,
                          uint32_t* count, XrView* views) {
        const auto time = info->displayTime;
        *count = 2;
        state->viewStateFlags = validEyeFlags;
        if (time == 5)
            state->viewStateFlags &= ~XR_VIEW_STATE_POSITION_VALID_BIT;
        if (time >= 7 && time != 12)
            state->viewStateFlags |= XR_VIEW_STATE_POSITION_TRACKED_BIT |
                                     XR_VIEW_STATE_ORIENTATION_TRACKED_BIT;
        const float center = time >= 7 ? .01f * time + (time >= 17 ? 3.f : 0.f) : .25f * time;
        views[0].pose = {{0, -.05f, 0, std::sqrt(1.f - .05f * .05f)}, {center - .032f, 1, 0}};
        views[1].pose = {{0, -.05f, 0, -std::sqrt(1.f - .05f * .05f)}, {center + .032f, 1, 0}};
        views[0].fov = views[1].fov = {-.8f, .8f, .7f, -.7f};
        if (time == 6)
            views[1].fov.angleRight = std::numeric_limits<float>::quiet_NaN();
        return XR_SUCCESS;
    };
    xr.xrLocateSpace = [](XrSpace, XrSpace, XrTime time, XrSpaceLocation* head) {
        if (time == 3)
            return XR_ERROR_TIME_INVALID;
        const bool missing = time == 2 || (time >= 7 && time % 2);
        head->locationFlags = missing ? XR_SPACE_LOCATION_ORIENTATION_VALID_BIT : validHeadFlags;
        head->pose = {{0, 0, 0, 1}, {time >= 7 ? .01f * time : .25f * time, 1, 0}};
        return XR_SUCCESS;
    };
    auto anchor = [&] {
        return xr.updateTrackingOrigin();
    };
    require(xr.beginFrame() && !xr.headFromEyes && anchor() && xr.trackingOrigin.generation == 1,
            "The menu frame did not use the located head pose");
    XrCompositionLayerQuad menu{XR_TYPE_COMPOSITION_LAYER_QUAD};
    xr.endFrame(false, &menu);
    require(xr.beginFrame() && xr.headFromEyes && anchor() && xr.trackingOrigin.generation == 1,
            "Valid stereo with a missing head position blanked gameplay");
    require(std::abs(xr.head.pose.position.x - .5f) < 1e-5f &&
                std::abs(xr.head.pose.orientation.w - 1.f) < 1e-5f &&
                xr.head.locationFlags == validHeadFlags,
            "The fallback head pose did not center the canted eyes");
    xr.endFrame(true);
    require(xr.beginFrame() && xr.headFromEyes && anchor() && xr.trackingOrigin.generation == 1,
            "A failed head lookup with valid eyes disrupted the derived tracking origin");
    xr.endFrame(false);
    require(xr.beginFrame() && !xr.headFromEyes && anchor() && xr.trackingOrigin.generation == 1,
            "The camera recentered when the continuous head pose returned");
    xr.endFrame(false);
    require(!xr.beginFrame() && validHeadPose(xr.head),
            "A missing eye position should block stereo while leaving the menu pose available");
    xr.endFrame(false);
    require(!xr.beginFrame() && validHeadPose(xr.head),
            "An invalid field of view should block stereo while leaving the menu pose available");
    xr.endFrame(false);
    // Alternate inferred VIEW and tracked stereo every frame during a lean.
    for (int time = 7; time <= 16; ++time) {
        require(xr.beginFrame() && xr.headFromEyes == bool(time % 2) && anchor() &&
                    xr.trackingOrigin.generation == 2,
                "Changing pose sources repeatedly recentered the camera");
        const auto relative = relativeEyePose(gameOrientation(0, 0), xr.trackingOrigin.pose,
                                              xr.head.pose);
        require(std::abs(relative.position.x - .01f * (time - 7)) < 1e-5f,
                "Switching between head and stereo poses lost the player's lean");
        xr.endFrame(true);
    }
    require(xr.beginFrame() && xr.headFromEyes && anchor() && xr.trackingOrigin.generation == 3,
            "A discontinuous stereo fallback kept the old origin");
    xr.endFrame(true);
    XrSpaceLocation head = xr.head;
    head.pose.orientation.w = -head.pose.orientation.w;
    require(xr.trackingOrigin.update(head, xr.viewStateFlags, 18, false) &&
                xr.trackingOrigin.generation == 3,
            "Equivalent quaternion signs reset the tracking origin");
    head.pose.orientation = gameOrientation(1.6f, 0);
    require(xr.trackingOrigin.update(head, xr.viewStateFlags, 19, true) &&
                xr.trackingOrigin.generation == 4,
            "An abrupt orientation change during fallback kept the old origin");
}

void verifyTrackingOrigin() {
    using namespace dtvr;
    constexpr auto validHead =
        XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_POSITION_VALID_BIT;
    constexpr auto trackedHead = validHead | XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT |
                                 XR_SPACE_LOCATION_POSITION_TRACKED_BIT;
    constexpr auto validEyes =
        XR_VIEW_STATE_ORIENTATION_VALID_BIT | XR_VIEW_STATE_POSITION_VALID_BIT;
    constexpr auto trackedEyes =
        validEyes | XR_VIEW_STATE_ORIENTATION_TRACKED_BIT | XR_VIEW_STATE_POSITION_TRACKED_BIT;
    XrSpaceLocation head{XR_TYPE_SPACE_LOCATION};
    head.pose = {{0, 0, 0, 1}, {0, 0, 0}};
    TrackingOrigin startup;
    require(!startup.update(head, trackedEyes, 1), "Invalid head pose accepted as origin");
    head.locationFlags = validHead;
    require(startup.update(head, validEyes, 2) && startup.generation == 1,
            "Valid startup poses without TRACKED flags blanked gameplay");
    head.pose.position.x = .25f;
    require(startup.update(head, validEyes, 3) && startup.generation == 1 &&
                startup.pose.position.x == 0,
            "Valid-only head movement kept recentering");
    head.locationFlags = trackedHead;
    head.pose.position.x = 5.f;
    require(startup.update(head, validEyes, 4) && startup.generation == 2 &&
                startup.pose.position.x == 5.f,
            "Head tracking recovery with valid-only eyes did not recenter");
    head.pose.position.x = 10.f;
    require(startup.update(head, trackedEyes, 5) && startup.generation == 3 &&
                startup.pose.position.x == 10.f,
            "Eye tracking recovery retained the inferred startup origin");
    require(!startup.update(head, XR_VIEW_STATE_ORIENTATION_VALID_BIT, 6),
            "Invalid eye position accepted for rendering");
    require(!startup.update(head, XR_VIEW_STATE_POSITION_VALID_BIT, 7),
            "Invalid eye orientation accepted for rendering");

    TrackingOrigin origin;
    head.pose = {gameOrientation(.7f, -.2f), {3.5f, 1.6f, -4.f}};
    require(origin.update(head, trackedEyes, 4), "Tracked startup pose rejected");
    const auto initial = origin.pose;
    // Ordinary leaning must retain its displacement, rather than recentering
    // every frame. Mouse orbit rotates it with the game camera as before.
    head.pose.position.x += .25f;
    require(origin.update(head, trackedEyes, 5) && origin.generation == 1 &&
                origin.pose.position.x == initial.position.x,
            "Normal head movement changed the origin");
    auto lean = relativeEyePose(gameOrientation(0, 0), origin.pose, head.pose).position;
    require(std::abs(lean.x * lean.x + lean.y * lean.y + lean.z * lean.z - .0625f) < 1e-5f,
            "Normal head translation was lost");

    // WiVRn/runtime tracking recovery may move LOCAL coordinates by meters.
    // Valid last-known poses must not leave that movement as an orbit radius.
    head.locationFlags = validHead;
    require(origin.update(head, trackedEyes, 6) && origin.generation == 2 &&
                origin.pose.position.x == head.pose.position.x,
            "Valid inferred pose did not render with a fresh origin");
    head.locationFlags = trackedHead;
    head.pose = {gameOrientation(-.4f, .1f), {-5.f, 1.7f, 8.f}};
    require(origin.update(head, trackedEyes, 7) && origin.generation == 3,
            "Tracking recovery did not capture a new origin");
    auto verifyCenteredStereo = [&] {
        for (float yaw : {-3.f, -1.5f, 0.f, 1.5f, 3.f}) {
            XrVector3f center{};
            for (float ipd : {-.034f, .034f}) {
                XrPosef eye = head.pose;
                const auto offset = rotate(head.pose.orientation, {ipd, 0, 0});
                eye.position.x += offset.x;
                eye.position.y += offset.y;
                eye.position.z += offset.z;
                const auto relative =
                    relativeEyePose(gameOrientation(yaw, -.15f), origin.pose, eye);
                const auto p = relative.position;
                require(std::abs(p.x * p.x + p.y * p.y + p.z * p.z - ipd * ipd) < 1e-6f,
                        "Recovered eye retained a large orbit radius");
                center.x += p.x;
                center.y += p.y;
                center.z += p.z;
            }
            require(std::abs(center.x) + std::abs(center.y) + std::abs(center.z) < 1e-5f,
                    "Recovered stereo center missed the native camera");
        }
    };
    verifyCenteredStereo();

    // Reset only when the predicted display time reaches a space change.
    // Queue out of order to ensure a later event cannot hide an earlier one.
    origin.spaceChangePending(40);
    origin.spaceChangePending(20);
    require(origin.update(head, trackedEyes, 19) && origin.generation == 3,
            "Future space change reset the origin early");
    head.pose.position.x += 4;
    require(origin.update(head, trackedEyes, 20) && origin.generation == 4,
            "Space change did not reset at its effective time");
    verifyCenteredStereo();
    head.pose.position.x += .1f;
    require(origin.update(head, trackedEyes, 21) && origin.generation == 4,
            "Space change reset more than once");
    origin.reset(); // F9, scene, controlled-entity or VR enable transition.
    require(origin.update(head, trackedEyes, 30) && origin.generation == 5,
            "Explicit recenter did not capture a new origin");
    head.pose.position.z -= 7;
    require(origin.update(head, trackedEyes, 40) && origin.generation == 6,
            "Explicit recenter discarded a pending runtime space change");
    verifyCenteredStereo();
    require(origin.update(head, trackedEyes, 41) && origin.generation == 6,
            "Consumed space changes remained pending");

    require(origin.update(head, validEyes, 42) && origin.generation == 7,
            "Valid-only eyes blanked gameplay during tracking loss");
    head.pose.position.z += 3.f;
    require(origin.update(head, trackedEyes, 43) && origin.generation == 8,
            "Eye tracking recovery did not recenter");
    verifyCenteredStereo();
    head.pose.position.x = std::numeric_limits<float>::quiet_NaN();
    require(!origin.update(head, trackedEyes, 44), "Nonfinite origin accepted");
    head.pose.position.x = 0;
    head.pose.orientation = {0, 0, 0, 0};
    require(!origin.update(head, trackedEyes, 45), "Invalid origin orientation accepted");
}

void verifyHorizonLock() {
    using namespace dtvr;
    auto axis = [](float x, float y, float z, float angle) {
        return XrQuaternionf{x * std::sin(angle / 2), y * std::sin(angle / 2),
                             z * std::sin(angle / 2), std::cos(angle / 2)};
    };
    auto same = [](XrVector3f a, XrVector3f b) {
        return std::abs(a.x - b.x) < 1e-4f && std::abs(a.y - b.y) < 1e-4f &&
               std::abs(a.z - b.z) < 1e-4f;
    };
    for (float yaw : {-3.f, -1.2f, 0.f, .4f, 2.5f})
        for (float pitch : {-1.5707963f, -1.1f, -.3f, 0.f, .5f, 1.5707963f})
            for (float roll : {-.6f, 0.f, .35f}) {
                // Looking straight up or down, roll and yaw are the same rotation.
                if (std::abs(pitch) > 1.57f && roll != 0)
                    continue;
                const auto head = product(product(axis(0, 1, 0, yaw), axis(1, 0, 0, pitch)),
                                          axis(0, 0, 1, roll));
                const auto level = levelHeading(head);
                require(level.x == 0 && level.z == 0 &&
                            same(rotate(level, {0, 0, -1}), rotate(axis(0, 1, 0, yaw), {0, 0, -1})),
                        "Horizon lock must keep only the recentered head heading");
            }
    // The vehicle pitches, and the head was tilted at recenter. With horizon lock
    // the rendered world up must still match the real head tilt exactly.
    const XrPosef anchor{product(product(axis(0, 1, 0, .7f), axis(1, 0, 0, -.4f)),
                                 axis(0, 0, 1, .25f)),
                         {0, 1.6f, 0}};
    XrPosef levelAnchor = anchor;
    levelAnchor.orientation = levelHeading(anchor.orientation);
    for (float vehiclePitch : {-.5f, 0.f, .3f})
        for (float headPitch : {-.8f, 0.f, .6f}) {
            const XrPosef eye{product(axis(0, 1, 0, -.2f), axis(1, 0, 0, headPitch)),
                              {.03f, 1.6f, -.1f}};
            const auto locked = relativeEyePose(gameOrientation(1.1f, 0), levelAnchor, eye);
            require(std::abs(rotate(locked.orientation, {0, 1, 0}).y -
                             rotate(eye.orientation, {0, 1, 0}).y) < 1e-4f &&
                        std::abs(rotate(locked.orientation, {0, 0, -1}).y -
                                 rotate(eye.orientation, {0, 0, -1}).y) < 1e-4f,
                    "Horizon lock let vehicle pitch or recenter tilt reach the headset");
            const auto unlocked =
                relativeEyePose(gameOrientation(1.1f, vehiclePitch), anchor, anchor);
            require(same(rotate(unlocked.orientation, {0, 0, -1}),
                         rotate(gameOrientation(1.1f, vehiclePitch), {0, 0, -1})),
                    "Default mode must keep following the game camera");
        }
}
void verifyHorizonOffset() {
    using namespace dtvr;
    auto close = [](float a, float b) {
        return std::abs(a - b) < 1e-5f;
    };
    HorizonOffset horizon;
    // On foot there is no vehicle pitch: follow the game's full look range.
    require(close(horizon.update(.3f, false, false), .3f) &&
                close(horizon.update(1.4f, false, false), 1.4f),
            "On foot, horizon lock must follow the game camera pitch");
    // Entering a vehicle starts from the game's camera pitch.
    horizon.reset();
    require(close(horizon.update(.2f, false, true), .2f),
            "Entering a vehicle must start from the game camera");
    float game = .2f;
    for (int i = 0; i < 10; ++i) // The vehicle climbs a slope, a little per frame.
        require(close(horizon.update(game += .03f, false, true), .2f),
                "Vehicle pitch without look input tilted the horizon");
    require(close(horizon.vehiclePitch(), .3f), "Vehicle pitch was not tracked");
    require(close(horizon.update(game += .05f, true, true), .25f),
            "Look input did not tilt the view");
    require(close(horizon.update(game -= .03f, false, true), .25f),
            "The look angle did not stay put while the vehicle pitched");
    game -= .5f;
    require(close(horizon.update(game, false, true), game) && horizon.vehiclePitch() == 0,
            "A camera cut retained the previous camera's vehicle pitch");
    for (int i = 0; i < 100; ++i)
        horizon.update(game += .05f, false, true);
    require(close(horizon.vehiclePitch(), HorizonOffset::maxVehiclePitch),
            "Removed vehicle pitch was not bounded");
    const float before = horizon.pitch();
    horizon.update(std::numeric_limits<float>::quiet_NaN(), true, true);
    require(close(horizon.pitch(), before), "A non-finite game pitch changed the horizon");
    require(close(horizon.update(game, false, false), std::min(game, HorizonOffset::limit)),
            "Leaving a vehicle must drop the removed vehicle pitch");

    MousePitchInput mouse;
    mouse.moved({0, 20}, true);
    XINPUT_GAMEPAD gamepad{};
    gamepad.sThumbRX = -32768;
    PadState pad;
    pad.axes[2] = 32767;
    horizon.reset();
    horizon.update(0, false, true);
    for (int i = 1; i <= 10; ++i) {
        const bool pitch = mouse.moved({i, 20}, true) || gamepadPitchInput(gamepad) ||
                           vrPitchInput(pad);
        require(close(horizon.update(i * .02f, pitch, true), 0),
                "Horizontal look let the vehicle tilt the horizon");
    }
    for (int i = 9; i >= 0; --i)
        require(close(horizon.update(i * .02f, false, true), 0),
                "Looking sideways on a slope left a permanent tilt");
    gamepad.sThumbRY = -32768;
    pad.axes[3] = 10000;
    require(mouse.moved({10, 21}, true) && gamepadPitchInput(gamepad) && vrPitchInput(pad),
            "Vertical look input was ignored");
    pad.buttons[9] = true;
    require(!vrPitchInput(pad) && !mouse.moved({10, 50}, false) && !mouse.moved({10, 80}, true),
            "Implement or unfocused mouse motion triggered pitch input");
}
void verifyEyeDistance() {
    using namespace dtvr;
    VrHotkeys keys;
    require(keys.eyeDistance() == 1.f, "Eye distance does not default to OpenXR spacing");
    auto event = keys.update(true, false, true, false);
    require(event.eyeDistanceChanged && event.showEyeDistance && !event.toggleVr &&
                !event.recenter && std::abs(keys.eyeDistance() - 1.1f) < 1e-6f,
            "Shift+F5 changed VR state instead of eye distance");
    event = keys.update(false, false, true, false);
    require(!event.toggleVr && !event.eyeDistanceChanged,
            "Releasing Shift while holding F5 toggled VR");
    keys.update(false, false, false, false);
    event = keys.update(false, false, true, false);
    require(event.toggleVr && !event.showEyeDistance, "Unmodified F5 stopped toggling VR");
    for (int i = 0; i < 30; ++i) {
        keys.update(false, false, false, false);
        event = keys.update(true, true, false, false);
        require(!event.recenter && !event.toggleVr,
                "Scale decrease triggered recenter or VR toggle");
    }
    require(keys.eyeDistance() == .5f && event.showEyeDistance && !event.eyeDistanceChanged,
            "Eye distance did not clamp at 0.5x");
    for (int i = 0; i < 30; ++i) {
        keys.update(false, false, false, false);
        keys.update(true, false, true, false);
    }
    require(keys.eyeDistance() == 2.f, "Eye distance did not clamp at 2x");
    keys.update(false, false, false, false);
    event = keys.update(true, true, true, false);
    require(!event.eyeDistanceChanged && !event.toggleVr && !event.recenter,
            "Simultaneous scale keys changed the distance or VR state");
    keys.update(false, false, false, false);
    event = keys.update(false, true, false, true);
    require(event.recenter && event.toggleAA && !event.showEyeDistance,
            "Unmodified recenter/antialiasing keys stopped working");

    XrPosef anchor{gameOrientation(.7f, -.2f), {3.5f, 1.6f, -4.f}};
    XrPosef head = anchor;
    head.position.x += .25f;
    head.position.y += .1f;
    head.orientation = gameOrientation(-.4f, .3f);
    for (float yaw : {-2.f, 0.f, 2.f})
        for (float scale : {.5f, 1.f, 2.f}) {
            const auto game = gameOrientation(yaw, .1f);
            const auto expectedCenter = relativeEyePose(game, anchor, head).position;
            std::array<XrVector3f, 2> positions;
            for (unsigned i = 0; i < 2; ++i) {
                XrPosef eye = head;
                // Include rotated and asymmetric eye components, not a fixed X offset.
                const auto baseline = rotate(head.orientation, {i ? .034f : -.034f, 0, 0});
                eye.position.x += baseline.x;
                eye.position.y += baseline.y;
                eye.position.z += baseline.z;
                const auto scaled = scaledEyePose(eye, head, scale);
                require(std::memcmp(&eye.orientation, &scaled.orientation,
                                    sizeof(eye.orientation)) == 0,
                        "Eye distance changed the runtime eye orientation");
                if (scale == 1.f)
                    require(std::memcmp(&eye, &scaled, sizeof(eye)) == 0,
                            "1x did not preserve the exact OpenXR eye pose");
                positions[i] = relativeEyePose(game, anchor, scaled).position;
            }
            const XrVector3f center{(positions[0].x + positions[1].x) / 2,
                                    (positions[0].y + positions[1].y) / 2,
                                    (positions[0].z + positions[1].z) / 2};
            require(std::abs(center.x - expectedCenter.x) + std::abs(center.y - expectedCenter.y) +
                            std::abs(center.z - expectedCenter.z) <
                        1e-5f,
                    "Eye-distance effect scaled leaning or introduced an orbit radius");
            const XrVector3f delta{positions[1].x - positions[0].x, positions[1].y - positions[0].y,
                                   positions[1].z - positions[0].z};
            require(std::abs(std::sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z) -
                             .068f * scale) < 1e-5f,
                    "Eye separation did not scale from the runtime baseline");
        }
    const auto label = headsetNoticeImage(1.2f);
    const auto other = headsetNoticeImage(.5f);
    require(label != other && label[0] == (label[0] & 0x00ffffff) &&
                (label[(hudHeight / 2) * hudWidth + hudWidth / 2] >> 24) == 235,
            "Headset scale label did not render its value and rounded panel");
    require(headsetNoticeImage({}, {}, true) != headsetNoticeImage({}, {}, false) &&
                headsetNoticeImage({}, {}, true) != headsetNoticeImage({}),
            "Horizon lock label did not render its state");
    unsigned letters = 0;
    for (auto pixel : label)
        letters += (pixel & 255) > 100;
    require(letters > 200, "Headset scale label has no readable text");
}
void verifyGameTuning() {
    using namespace dtvr;
    std::array<char, 0x50> frame{};
    const char* key = "cab.pitch_deg.trailing";
    size_t length = 13;
    std::memcpy(frame.data() + 0x40, &length, sizeof(length));
    require(controlKey(frame.data()).empty(), "Accepted a null controls key");
    std::memcpy(frame.data() + 0x48, &key, sizeof(key));
    require(controlKey(frame.data()) == "cab.pitch_deg", "Ignored the controls key length");

    // Synthetic image: tuning names, then the game's registration pattern
    // "lea rdx, [rip+name]; mov rcx, rbp; call reader" for each name.
    std::string image(0x400, '\xcc');
    const char* names[] = {"cab.pitch_deg", "cab.follow_share", "cab.follow_smooth",
                           "seat_hz",       "seat_damping",     "seat_travel"};
    std::vector<size_t> strings;
    size_t at = 0x300;
    auto addName = [&](const char* name) {
        image[at++] = '\0';
        const auto start = at;
        image.replace(at, std::strlen(name) + 1, std::string(name) + '\0');
        at += std::strlen(name) + 1;
        return start;
    };
    for (auto name : names)
        strings.push_back(addName(name));
    auto emit = [&](size_t code, size_t string, size_t reader) {
        const int32_t disp = int32_t(string - (code + 7));
        const int32_t rel = int32_t(reader - (code + 10 + 5));
        image.replace(code, 3, "\x48\x8d\x15");
        std::memcpy(&image[code + 3], &disp, 4);
        image.replace(code + 7, 3, "\x48\x89\xe9");
        image[code + 10] = '\xe8';
        std::memcpy(&image[code + 11], &rel, 4);
    };
    for (size_t i = 0; i < 6; ++i)
        emit(0x100 + i * 0x20, strings[i], i < 3 ? 0x40 : 0x60);
    const auto reader = findTunableReader(image);
    require(reader && *reader == 0x40, "Tuning reader was not found from its call sites");
    const auto table = findTableReader(image);
    require(table && *table == 0x60, "Machine data reader was not found from its call sites");
    const auto duplicate = addName("seat_hz");
    require(findTableReader(image) == table, "Unused duplicate seat key hid the reader");
    emit(0x160, duplicate, 0x60);
    require(findTableReader(image) == table, "Only the first copy of a seat key was checked");
    emit(0x1c0, strings[3], 0x60);
    require(findTableReader(image) == table, "Matching calls through duplicate keys were rejected");
    emit(0x1c0, strings[3], 0x80);
    require(!findTableReader(image), "Conflicting calls through duplicate keys were accepted");
    emit(0x1c0, strings[3], 0x60);
    emit(0x1a0, strings[3], 0x60);
    require(!findTableReader(image), "Missing seat_travel call was accepted");
    emit(0x120, strings[1], 0x80);
    require(!findTunableReader(image), "Inconsistent tuning reader calls were accepted");
    require(!findTunableReader(std::string(0x400, '\0')), "Tuning reader found without names");

    std::vector<std::string> rejected;
    const auto tuning = parseTuning(
        "cab.follow_share = 1\n; comment\n\ncab.follow_smooth=0.05\r\nbad line\nchase.floor=abc\n"
        "Cab.Upper=1\nseat_travel = 0\n_bad=1\nair_lean_dps2=2\nbelt_area_m2=3\n2bad=1\n",
        &rejected);
    require(tuning.size() == 5 && tuning[0].name == "cab.follow_share" && tuning[0].value == 1 &&
                tuning[1].name == "cab.follow_smooth" && std::abs(tuning[1].value - .05f) < 1e-6f &&
                tuning[2].name == "seat_travel" && tuning[2].value == 0 &&
                tuning[3].name == "air_lean_dps2" && tuning[3].value == 2 &&
                tuning[4].name == "belt_area_m2" && tuning[4].value == 3,
            "Tuning overrides were not parsed");
    require(rejected.size() == 5, "Invalid tuning lines were not rejected");

    std::vector<TunableOverride> overrides;
    require(!configureSeatTravel(overrides, false) && overrides.empty(),
            "Default launcher setting changed seat travel");
    const auto disabled = configureSeatTravel(overrides, true);
    require(disabled && disabled->value == 0 && std::string_view(disabled->source) == "launcher" &&
                overrides.size() == 1 && overrides[0].name == "seat_travel",
            "Launcher did not disable seat travel");
    overrides = parseTuning("seat_travel=0.02\n");
    const auto custom = configureSeatTravel(overrides, true);
    require(custom && custom->value == .02f && std::string_view(custom->source) == "controls.ini" &&
                overrides.size() == 1,
            "Launcher overrode explicit seat travel");
}
} // namespace

int main() {
    try {
        dtvr::verifyCameraMath();
        dtvr::verifyControllerMapping();
        verifyModLoaderUi();
        verifyDefaultDozerSticks();
        verifyFrameCleanup();
        verifyStereoFrameTracking();
        verifyTrackingOrigin();
        verifyRenderPerformance();
        verifyEyeDistance();
        verifyHorizonLock();
        verifyHorizonOffset();
        verifyGameTuning();
        verifyMenuButton();
        verifyUiFocus();
        verifyHeadsetUi();
        verifyGameplayHudControl();
        verifyHudReplay();
        verifyToolBelt();
        std::puts(
            "PASS: eye projection, alternate-eye submission, dynamic resolution, foveation, tracking, UI and controller mapping");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "FAIL: %s\n", e.what());
        return 1;
    }
}
