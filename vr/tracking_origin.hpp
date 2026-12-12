#pragma once
#include <openxr/openxr.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace dtvr {
inline constexpr auto validHeadFlags =
    XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_POSITION_VALID_BIT;
inline constexpr auto validEyeFlags =
    XR_VIEW_STATE_ORIENTATION_VALID_BIT | XR_VIEW_STATE_POSITION_VALID_BIT;

inline bool validPose(const XrPosef& pose) {
    const auto& p = pose.position;
    const auto& q = pose.orientation;
    const float norm = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) && std::isfinite(norm) &&
           std::abs(norm - 1.f) < .01f;
}

inline bool validHeadPose(const XrSpaceLocation& head) {
    return (head.locationFlags & validHeadFlags) == validHeadFlags && validPose(head.pose);
}

inline bool validStereoViews(const std::array<XrView, 2>& views, XrViewStateFlags flags) {
    if ((flags & validEyeFlags) != validEyeFlags)
        return false;
    return std::all_of(views.begin(), views.end(), [](const XrView& view) {
        const auto& fov = view.fov;
        return validPose(view.pose) && std::isfinite(fov.angleLeft) &&
               std::isfinite(fov.angleRight) && std::isfinite(fov.angleUp) &&
               std::isfinite(fov.angleDown) && fov.angleLeft < fov.angleRight &&
               fov.angleDown < fov.angleUp;
    });
}

// When VIEW cannot be located, use the midpoint of the two valid stereo views.
// Average rotations along the shorter arc so opposite quaternion signs agree.
inline XrSpaceLocation stereoHeadPose(const std::array<XrView, 2>& views, XrViewStateFlags flags) {
    const auto& left = views[0].pose;
    const auto& right = views[1].pose;
    const auto& a = left.orientation;
    const auto& b = right.orientation;
    const float sign = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0.f ? -1.f : 1.f;
    XrQuaternionf q{a.x + sign * b.x, a.y + sign * b.y, a.z + sign * b.z, a.w + sign * b.w};
    const float length = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    XrSpaceLocation head{XR_TYPE_SPACE_LOCATION};
    head.locationFlags = validHeadFlags;
    if (flags & XR_VIEW_STATE_ORIENTATION_TRACKED_BIT)
        head.locationFlags |= XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT;
    if (flags & XR_VIEW_STATE_POSITION_TRACKED_BIT)
        head.locationFlags |= XR_SPACE_LOCATION_POSITION_TRACKED_BIT;
    head.pose = {{q.x / length, q.y / length, q.z / length, q.w / length},
                 {.5f * left.position.x + .5f * right.position.x,
                  .5f * left.position.y + .5f * right.position.y,
                  .5f * left.position.z + .5f * right.position.z}};
    return head;
}

// A saved pose belongs to one definition of LOCAL space. Never subtract it
// from a pose located after the runtime has changed that space's origin.
class TrackingOrigin {
  public:
    XrPosef pose{{0, 0, 0, 1}, {0, 0, 0}};
    uint64_t generation = 0;

    void reset() {
        anchored = false;
    }

    void spaceChangePending(XrTime changeTime) {
        changes.push_back(changeTime);
    }

    bool update(const XrSpaceLocation& head, XrViewStateFlags eyes, XrTime displayTime,
                bool fromEyes = false) {
        changes.erase(std::remove_if(changes.begin(), changes.end(),
                                     [&](XrTime changeTime) {
                                         if (displayTime < changeTime)
                                             return false;
                                         reset();
                                         return true;
                                     }),
                      changes.end());
        constexpr auto headTracked =
            XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT | XR_SPACE_LOCATION_POSITION_TRACKED_BIT;
        constexpr auto eyesTracked =
            XR_VIEW_STATE_ORIENTATION_TRACKED_BIT | XR_VIEW_STATE_POSITION_TRACKED_BIT;
        // VALID poses remain usable for rendering even when the runtime infers
        // them or omits TRACKED flags. Do not blank gameplay in that case.
        if (!validHeadPose(head) || (eyes & validEyeFlags) != validEyeFlags) {
            reset();
            return false;
        }
        // VIEW and the eye midpoint share LOCAL coordinates but can report
        // different TRACKED bits. Switching sources alone must preserve lean.
        const auto headTracking = head.locationFlags & headTracked;
        const auto eyeTracking = eyes & eyesTracked;
        const bool switched = fromEyes != previousFromEyes;
        const bool trackingChanged =
            headTracking != previousHeadTracking || eyeTracking != previousEyeTracking;
        if (anchored && (switched ? discontinuous(previousPose, head.pose) : trackingChanged))
            reset();
        previousPose = head.pose;
        previousFromEyes = fromEyes;
        previousHeadTracking = headTracking;
        previousEyeTracking = eyeTracking;
        if (!anchored) {
            pose = head.pose;
            anchored = true;
            ++generation;
        }
        return true;
    }

  private:
    static bool discontinuous(const XrPosef& a, const XrPosef& b) {
        // Compare adjacent samples, never the accumulated lean from the origin.
        // A half-metre or 60-degree jump at a handoff indicates a space mismatch.
        const auto dx = a.position.x - b.position.x, dy = a.position.y - b.position.y,
                   dz = a.position.z - b.position.z;
        const auto& p = a.orientation;
        const auto& q = b.orientation;
        const float dot = p.x * q.x + p.y * q.y + p.z * q.z + p.w * q.w;
        return dx * dx + dy * dy + dz * dz >= .25f || dot * dot <= .75f;
    }
    bool anchored = false;
    bool previousFromEyes = false;
    XrPosef previousPose{};
    XrSpaceLocationFlags previousHeadTracking = 0;
    XrViewStateFlags previousEyeTracking = 0;
    std::vector<XrTime> changes;
};
} // namespace dtvr
