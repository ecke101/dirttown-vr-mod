#pragma once
#include "game_math.hpp"
#include <algorithm>
#include <array>
#include <optional>
#include <vector>

namespace dtvr {
struct UiPoint {
    float x, y;
};

struct UiCrop {
    float x = 0, y = 0, width = 1, height = 1;
};

// One piece of the gameplay HUD: where it is on the game screen (source) and
// where it is drawn (target, as a fraction of the panel). Both normalized.
struct HudPiece {
    UiCrop source, target;
    size_t listIndex = 0;
};

struct PanelLayout {
    XrPosef pose;
    XrExtent2Df size;
    XrExtent2Di pixels;
    bool desktop;
    UiCrop crop;
    std::vector<HudPiece> pieces; // One transform per ImGui list during HUD replay.
};

struct PanelSettings {
    float distance = 1.65f;
    float scale = 1.f;
    float hudZoom = 1.3f;    // Enlarges HUD elements away from the centre.
    float hudSpread = .65f;  // Pulls them toward the centre (1 = screen position).
};

struct HudElement {
    UiCrop area;
    bool fixed; // Keep exactly where the game draws it (the action wheel layer).
    size_t listIndex = 0;
};

// The action wheel's part of the screen. Moved HUD groups never enter it, so
// the wheel stays clear whether or not it is open.
inline constexpr UiCrop hudKeepOut{1.f / 3, .2f, 1.f / 3, .6f};

// Arrange HUD elements on the game screen for reading in VR. Elements in the
// same ninth of the screen move together, so neighbours cannot overlap: each
// group is enlarged by zoom about its centre, and that centre is pulled toward
// the screen centre by spread, then pushed back out of hudKeepOut if needed.
// The middle ninth and fixed elements stay put. Returns target areas on the
// game screen (which may extend past its edges).
inline std::vector<HudPiece> arrangeHud(const std::vector<HudElement>& elements,
                                        const PanelSettings& settings = {}) {
    auto cell = [](const UiCrop& a) {
        const auto third = [](float v) {
            return std::clamp(int(v * 3), 0, 2);
        };
        return third(a.y + a.height / 2) * 3 + third(a.x + a.width / 2);
    };
    std::array<UiCrop, 9> group{};
    std::array<bool, 9> used{};
    for (const auto& e : elements) {
        if (e.fixed)
            continue;
        auto& g = group[cell(e.area)];
        if (!used[cell(e.area)]) {
            g = e.area;
            used[cell(e.area)] = true;
            continue;
        }
        const float right = std::max(g.x + g.width, e.area.x + e.area.width);
        const float bottom = std::max(g.y + g.height, e.area.y + e.area.height);
        g.x = std::min(g.x, e.area.x);
        g.y = std::min(g.y, e.area.y);
        g.width = right - g.x;
        g.height = bottom - g.y;
    }
    // Place the edge groups before the corners. Slide a colliding group
    // outward past the blocker, then check again in case it met another one.
    std::array<UiCrop, 9> placed{};
    std::array<bool, 9> ready{};
    const float z = settings.hudZoom;
    constexpr float gap = .002f;
    for (int c : {4, 1, 7, 3, 5, 0, 2, 6, 8}) {
        if (!used[c])
            continue;
        const auto& g = group[c];
        if (c == 4) {
            placed[c] = g;
            ready[c] = true;
            continue;
        }
        auto inward = [&](float pos, float size) {
            return .5f + (pos + size / 2 - .5f) * settings.hudSpread - size * z / 2;
        };
        UiCrop box{inward(g.x, g.width), inward(g.y, g.height), g.width * z, g.height * z};
        auto avoid = [&](const UiCrop& other, bool sideways) {
            if (box.x >= other.x + other.width || box.x + box.width <= other.x ||
                box.y >= other.y + other.height || box.y + box.height <= other.y)
                return false;
            if (sideways)
                box.x = c % 3 == 0 ? other.x - gap - box.width : other.x + other.width + gap;
            else
                box.y = c < 3 ? other.y - gap - box.height : other.y + other.height + gap;
            return true;
        };
        avoid(hudKeepOut, c % 3 != 1);
        // All subsequent moves are monotonic, so each obstacle is passed at most once.
        bool moved;
        do {
            moved = false;
            for (size_t i = 0; i < placed.size(); ++i)
                if (ready[i] && avoid(placed[i], c == 3 || c == 5))
                    moved = true;
        } while (moved);
        placed[c] = box;
        ready[c] = true;
    }

    std::vector<HudPiece> pieces;
    pieces.reserve(elements.size());
    for (const auto& e : elements) {
        const int c = cell(e.area);
        if (e.fixed || c == 4) {
            pieces.push_back({e.area, e.area, e.listIndex});
            continue;
        }
        const auto& g = group[c];
        pieces.push_back({e.area,
                          {placed[c].x + (e.area.x - g.x) * z, placed[c].y + (e.area.y - g.y) * z,
                           e.area.width * z, e.area.height * z},
                          e.listIndex});
    }
    return pieces;
}

inline constexpr float panelInset = .008f;

inline float headsetUiScale(int width, int height, float nativeScale) {
    // Keep controls at a readable angular size when the window is large or on a 4K monitor.
    const float minimum = std::clamp(std::min(width / 1536.f, height / 864.f), 1.25f, 4.f);
    return std::max(nativeScale, minimum);
}

inline XrPosef menuPanelPose(const XrPosef& head, float distance = PanelSettings{}.distance) {
    const auto forward = rotate(head.orientation, {0, 0, -1});
    const float yaw = std::atan2(-forward.x, -forward.z);
    const XrQuaternionf orientation{0, std::sin(yaw / 2), 0, std::cos(yaw / 2)};
    const auto offset = rotate(orientation, {0, -.07f, -distance});
    return {orientation,
            {head.position.x + offset.x, head.position.y + offset.y, head.position.z + offset.z}};
}

inline PanelLayout panelLayout(const XrPosef& pose, const Eye& target, unsigned width,
                               unsigned height, bool desktop, std::optional<UiCrop> task = {},
                               float scale = PanelSettings{}.scale) {
    const auto crop = task.value_or(UiCrop{});
    const float aspect = width * crop.width / (height * crop.height);
    const float maxWidth = task ? 1.30f : desktop ? 2.15f : 2.0f;
    const float panelWidth = std::min(maxWidth, 1.30f * aspect) * scale;
    const float pixelsWide = std::min<float>(target.width, target.height * aspect);
    return {pose,
            {panelWidth, panelWidth / aspect},
            {std::max(1, (int)std::lround(pixelsWide)),
             std::max(1, (int)std::lround(pixelsWide / aspect))},
            desktop,
            crop};
}

// Gameplay HUD on a head-locked virtual screen 2 m wide at the panel position.
// Pieces come from arrangeHud; the panel covers exactly their target areas.
inline PanelLayout hudPanelLayout(const XrPosef& center, const Eye& target, unsigned width,
                                  unsigned height, std::vector<HudPiece> pieces,
                                  float scale = PanelSettings{}.scale) {
    UiCrop area{1, 1, 0, 0};
    float right = 0, bottom = 0;
    for (const auto& p : pieces) {
        area.x = std::min(area.x, p.target.x);
        area.y = std::min(area.y, p.target.y);
        right = std::max(right, p.target.x + p.target.width);
        bottom = std::max(bottom, p.target.y + p.target.height);
    }
    area.width = std::max(right - area.x, 1e-4f);
    area.height = std::max(bottom - area.y, 1e-4f);
    for (auto& p : pieces)
        p.target = {(p.target.x - area.x) / area.width, (p.target.y - area.y) / area.height,
                    p.target.width / area.width, p.target.height / area.height};
    const float screenWidth = 2.f * scale, screenHeight = screenWidth * height / width;
    XrPosef pose = center;
    const auto offset = rotate(center.orientation,
                               {(area.x + area.width / 2 - .5f) * screenWidth,
                                (.5f - area.y - area.height / 2) * screenHeight, 0});
    pose.position = {pose.position.x + offset.x, pose.position.y + offset.y,
                     pose.position.z + offset.z};
    const float aspect = width * area.width / (height * area.height);
    const float pixelsWide = std::min<float>(target.width, target.height * aspect);
    return {pose,
            {area.width * screenWidth, area.height * screenHeight},
            {std::max(1, (int)std::lround(pixelsWide)),
             std::max(1, (int)std::lround(pixelsWide / aspect))},
            false,
            {}, // The replay already fills the overlay with the arranged HUD.
            std::move(pieces)};
}

inline std::optional<UiPoint> hitPanel(const XrPosef& ray, const PanelLayout& panel) {
    const auto inverse = conjugate(panel.pose.orientation);
    const auto origin = rotate(inverse, {ray.position.x - panel.pose.position.x,
                                         ray.position.y - panel.pose.position.y,
                                         ray.position.z - panel.pose.position.z});
    const auto direction = rotate(product(inverse, ray.orientation), {0, 0, -1});
    if (origin.z <= 0 || direction.z >= -.0001f)
        return {};
    const float distance = -origin.z / direction.z;
    const float inset = panel.desktop ? panelInset : 0;
    const float span = 1 - 2 * inset;
    const UiPoint hit{((origin.x + distance * direction.x) / panel.size.width + .5f - inset) / span,
                      (.5f - (origin.y + distance * direction.y) / panel.size.height - inset) /
                          span};
    if (!(hit.x >= 0 && hit.x < 1 && hit.y >= 0 && hit.y < 1))
        return {};
    return hit;
}

inline constexpr char panelPixelShader[] = R"(
Texture2D image : register(t0);
SamplerState imageSampler : register(s0);
cbuffer Panel : register(b0) {
    float2 extent;
    float inset;
    float desktop;
    float2 cursor;
    float pressed;
    float encodedAlpha;
    float4 crop;
};
float3 linearSrgb(float3 v) {
    return lerp(v / 12.92, pow((v + .055) / 1.055, 2.4), step(.04045, v));
}
float4 ps(float4 position : SV_Position, float2 uv : TEXCOORD) : SV_Target {
    const float span = 1 - 2 * inset;
    const float2 contents = (uv - inset) / span;
    float4 color = image.SampleLevel(imageSampler, crop.xy + saturate(contents) * crop.zw, 0);
    if (desktop > .5) {
        const float2 edge = min(uv, 1 - uv) * extent;
        const float2 margin = inset * extent;
        const float radius = max(4, min(margin.x, margin.y) + 7);
        const float outline = length(max(radius - edge, 0)) - radius + 1;
        const float coverage = saturate(.5 - outline);
        const float inside = step(margin.x, edge.x) * step(margin.y, edge.y);
        const float rim = saturate(1.5 - abs(outline));
        color = float4(lerp(float3(.018, .023, .030), color.rgb, inside)
                       + rim * float3(.048, .058, .068), 1) * coverage;
    } else if (encodedAlpha > .5) {
        // An UNORM ImGui render target has premultiplied sRGB color.
        color.rgb = linearSrgb(saturate(color.rgb / max(color.a, .0001))) * color.a;
    }
    const float distance = length((contents - cursor) * extent * span);
    const float radius = clamp(extent.x * .004, 5, 9);
    const float shadow = saturate(radius + 2.5 - distance);
    const float ring = saturate(radius + .5 - distance) *
                       max(pressed, saturate(distance - radius + 2.5));
    const float dot = saturate(1.7 - distance);
    const float cursorMask = max(ring, dot);
    color = float4(0, 0, 0, shadow * .88) + color * (1 - shadow * .88);
    color = float4(float3(.67, .92, 1) * cursorMask, cursorMask) + color * (1 - cursorMask);
    return color;
}
)";
} // namespace dtvr
