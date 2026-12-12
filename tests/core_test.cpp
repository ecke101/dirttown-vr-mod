#include "game_math.hpp"
#include "controller_mapping.hpp"
#include "eye_distance.hpp"
#include "foveation.hpp"
#include "headset_hud.hpp"
#include "headset_ui.hpp"
#include "game_ui.hpp"
#include "horizon_lock.hpp"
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
void verifyHeadsetUi() {
    using namespace dtvr;
    const XrPosef head{{0, 0, 0, 1}, {0, 1.65f, 0}};
    Eye target;
    target.width = 2560;
    target.height = 1600;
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
    require(!taskShortcut(input, settings), "Gripping alone revealed the gameplay HUD");
    input.hands[1].primary = true;
    require(taskShortcut(input, settings), "The two-hand gesture did not reveal the gameplay HUD");
    settings.swapHands = true;
    require(!taskShortcut(input, settings), "HUD gesture used the wrong hands");
    std::swap(input.hands[0], input.hands[1]);
    require(taskShortcut(input, settings), "HUD gesture did not follow hand swapping");
    input.focused = false;
    require(!taskShortcut(input, settings), "HUD gesture stayed active after focus loss");
    const uint8_t pinned[] = {0, 1, 0}, unpinned[] = {0, 0, 0};
    uint8_t fallback[3]{};
    const auto selected = taskCardSelection({pinned, pinned + 3, pinned + 3}, fallback, 3);
    require(selected.first == pinned, "The task card ignored the native pinned jobs");
    const auto all = taskCardSelection({unpinned, unpinned + 3, unpinned + 3}, fallback, 3);
    require(all.first == fallback && jobVectorSize(all, 1, 3) == 3 &&
                std::all_of(all.first, all.last,
                            [](uint8_t v) {
                                return v == 1;
                            }),
            "The task card treated an unpinned site as empty");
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
    TrackingOrigin origin;
    require(!origin.update(head, trackedEyes, 1), "Invalid head pose accepted as origin");
    head.locationFlags = validHead;
    require(!origin.update(head, trackedEyes, 2), "Untracked startup head accepted as origin");
    head.locationFlags = trackedHead;
    require(!origin.update(head, validEyes, 3), "Untracked startup eyes accepted as origin");
    require(origin.generation == 0, "Startup captured a stale origin");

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
    require(!origin.update(head, trackedEyes, 6), "Tracking loss did not invalidate origin");
    head.locationFlags = trackedHead;
    head.pose = {gameOrientation(-.4f, .1f), {-5.f, 1.7f, 8.f}};
    require(origin.update(head, trackedEyes, 7) && origin.generation == 2,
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
    require(origin.update(head, trackedEyes, 19) && origin.generation == 2,
            "Future space change reset the origin early");
    head.pose.position.x += 4;
    require(origin.update(head, trackedEyes, 20) && origin.generation == 3,
            "Space change did not reset at its effective time");
    verifyCenteredStereo();
    head.pose.position.x += .1f;
    require(origin.update(head, trackedEyes, 21) && origin.generation == 3,
            "Space change reset more than once");
    origin.reset(); // F9, scene, controlled-entity or VR enable transition.
    require(origin.update(head, trackedEyes, 30) && origin.generation == 4,
            "Explicit recenter did not capture a new origin");
    head.pose.position.z -= 7;
    require(origin.update(head, trackedEyes, 40) && origin.generation == 5,
            "Explicit recenter discarded a pending runtime space change");
    verifyCenteredStereo();
    require(origin.update(head, trackedEyes, 41) && origin.generation == 5,
            "Consumed space changes remained pending");

    require(!origin.update(head, validEyes, 42), "Eye tracking loss did not reset origin");
    require(origin.update(head, trackedEyes, 43) && origin.generation == 6,
            "Eye tracking recovery did not recenter");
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
    require(close(horizon.update(game -= .5f, false, true), -.25f),
            "A camera cut must follow the game camera");
    for (int i = 0; i < 100; ++i)
        horizon.update(game += .05f, false, true);
    require(close(horizon.vehiclePitch(), HorizonOffset::maxVehiclePitch),
            "Removed vehicle pitch was not bounded");
    const float before = horizon.pitch();
    horizon.update(std::numeric_limits<float>::quiet_NaN(), true, true);
    require(close(horizon.pitch(), before), "A non-finite game pitch changed the horizon");
    require(close(horizon.update(game, false, false), std::min(game, HorizonOffset::limit)),
            "Leaving a vehicle must drop the removed vehicle pitch");
}
void verifyEyeDistance() {
    using namespace dtvr;
    VrHotkeys keys;
    require(keys.eyeDistance() == 1.f, "Eye distance does not default to OpenXR spacing");
    auto event = keys.update(true, false, true, false);
    require(event.eyeDistanceChanged && event.showEyeDistance && !event.toggleVr &&
                !event.recenter && std::abs(keys.eyeDistance() - 1.1f) < 1e-6f,
            "Shift+F10 changed VR state instead of eye distance");
    event = keys.update(false, false, true, false);
    require(!event.toggleVr && !event.eyeDistanceChanged,
            "Releasing Shift while holding F10 toggled VR");
    keys.update(false, false, false, false);
    event = keys.update(false, false, true, false);
    require(event.toggleVr && !event.showEyeDistance, "Unmodified F10 stopped toggling VR");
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
} // namespace

int main() {
    try {
        dtvr::verifyCameraMath();
        dtvr::verifyControllerMapping();
        verifyTrackingOrigin();
        verifyRenderPerformance();
        verifyEyeDistance();
        verifyHorizonLock();
        verifyHorizonOffset();
        verifyHeadsetUi();
        verifyToolBelt();
        std::puts(
            "PASS: eye projection, alternate-eye submission, dynamic resolution, foveation, tracking, UI and controller mapping");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "FAIL: %s\n", e.what());
        return 1;
    }
}
