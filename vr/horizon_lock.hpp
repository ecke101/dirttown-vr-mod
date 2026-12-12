#pragma once
#include <algorithm>
#include <cmath>

namespace dtvr {
// The game camera's pitch mixes the player's look input with the vehicle's
// own pitch. Horizon lock removes only the pitch the vehicle adds, so a slope
// cannot tilt the world while the stick and mouse keep their full range.
class HorizonOffset {
    float bias = 0, previous = 0, result = 0;
    bool primed = false;

  public:
    static constexpr float limit = 1.5f;
    // A larger change within one frame is a camera cut (camera mode, seat
    // change), not vehicle motion. Follow it so the view matches the game.
    static constexpr float cut = .06f;
    // Vehicles never pitch further than this; bounds drift from missed input.
    static constexpr float maxVehiclePitch = .7f;

    // Call when the player enters or leaves a machine or the scene changes.
    void reset() {
        bias = 0;
        primed = false;
    }

    float update(float gamePitch, bool looking, bool inVehicle) {
        if (!std::isfinite(gamePitch))
            return result;
        const float delta = gamePitch - previous;
        if (!primed || !inVehicle || (!looking && std::abs(delta) >= cut))
            bias = 0;
        else if (!looking)
            bias = std::clamp(bias + delta, -maxVehiclePitch, maxVehiclePitch);
        primed = true;
        previous = gamePitch;
        result = std::clamp(gamePitch - bias, -limit, limit);
        return result;
    }

    float pitch() const {
        return result;
    }
    float vehiclePitch() const {
        return bias;
    }
};
} // namespace dtvr
