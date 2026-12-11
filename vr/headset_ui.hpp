#pragma once
#include "game_math.hpp"
#include <optional>

namespace dtvr {
struct UiPoint {
    float x, y;
};

struct UiCrop {
    float x = 0, y = 0, width = 1, height = 1;
};

struct PanelLayout {
    XrPosef pose;
    XrExtent2Df size;
    XrExtent2Di pixels;
    bool desktop;
    UiCrop crop;
};

struct PanelSettings {
    float distance = 1.65f;
    float scale = 1.f;
};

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
