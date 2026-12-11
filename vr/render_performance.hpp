#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace dtvr {
inline constexpr unsigned bothEyes = 3;

class EyeSchedule {
    bool primed = false;
    unsigned next = 0;
    std::array<uint64_t, 2> samples{};

  public:
    unsigned select(bool alternate) const {
        return alternate && primed ? 1u << next : bothEyes;
    }
    uint64_t sample(unsigned eye) const {
        return samples[eye];
    }
    void submitted(unsigned mask) {
        for (unsigned eye = 0; eye < 2; ++eye)
            samples[eye] += (mask >> eye) & 1;
        primed = true;
        next = mask == 1 ? 1 : 0;
    }
    void invalidate() {
        primed = false;
    }
};

class DynamicResolution {
    static constexpr int minimum = 65;
    double elapsed = 0, expected = 0, waiting = 0, cooldown = 0;
    unsigned late = 0, slack = 0;
    int scale = 100;

  public:
    int percent() const {
        return scale;
    }
    void resetTiming() {
        elapsed = expected = waiting = 0;
        late = slack = 0;
    }
    // Times are in milliseconds. Use sustained misses and xrWaitFrame headroom
    // so a single expensive frame or a headset-paced frame cannot trigger a resize.
    void observe(double interval, double period, double wait) {
        if (!(interval > 0 && interval < 250 && period > 1 && period < 100)) {
            resetTiming();
            return;
        }
        cooldown = std::max(0., cooldown - interval);
        elapsed += interval;
        expected += period;
        waiting += std::clamp(wait, 0., interval);
        if (elapsed < 1000)
            return;
        const auto load = elapsed / expected;
        late = load > 1.10 ? late + 1 : 0;
        slack = load <= 1.04 && waiting > expected * .22 ? slack + 1 : 0;
        elapsed = expected = waiting = 0;
        if (cooldown > 0)
            return;
        const int before = scale;
        if (late >= 2)
            scale = std::max(minimum, scale - (load > 1.35 ? 10 : 5));
        else if (slack >= 4)
            scale = std::min(100, scale + 5);
        if (before != scale) {
            cooldown = scale < before ? 2000 : 5000;
            late = slack = 0;
        }
    }
    uint32_t extent(uint32_t maximum) const {
        return std::max(1u, maximum * unsigned(scale) / 100);
    }
};

// D3D12 encodes the X rate in bits 2–3 and the Y rate in bits 0–1.
inline uint8_t foveatedRate(float dx, float dy) {
    const float radiusSquared = dx * dx + dy * dy;
    if (radiusSquared <= .22f * .22f)
        return 0; // 1x1
    if (radiusSquared <= .35f * .35f)
        return std::abs(dx) > std::abs(dy) ? 4 : 1; // 2x1 or 1x2
    return 5; // 2x2
}
} // namespace dtvr
