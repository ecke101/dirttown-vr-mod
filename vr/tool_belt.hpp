#pragma once
#include <array>

namespace dtvr {
struct ToolBeltView {
    bool full;
    int equipped;

    bool operator==(const ToolBeltView& other) const {
        return full == other.full && equipped == other.equipped;
    }
};

struct ToolSlot {
    int tool;
    const wchar_t* name;
    const wchar_t* label = nullptr;
    int alternate = -1;
    const wchar_t* alternateName = nullptr;
};

// Native on-foot belt order. Anchor and remote share slots with drill and dynamite.
inline constexpr std::array<ToolSlot, 8> fullBelt{{
    {0, L"No tool"},
    {3, L"Tow chain", L"Chain"},
    {4, L"Drill", nullptr, 7, L"Rock anchor"},
    {5, L"Dynamite", nullptr, 6, L"Remote"},
    {1, L"Grade sticks", L"Sticks"},
    {8, L"Spray can", L"Spray"},
    {9, L"Track flags", L"Flags"},
    {2, L"Camera"},
}};
inline constexpr std::array<ToolSlot, 5> demoBelt{{
    {0, L"No tool"},
    {1, L"Grade sticks"},
    {2, L"Drill"},
    {3, L"Dynamite"},
    {4, L"Detonator"},
}};

inline const ToolSlot* toolSlots(ToolBeltView belt) {
    return belt.full ? fullBelt.data() : demoBelt.data();
}

inline int toolSlotCount(ToolBeltView belt) {
    return static_cast<int>(belt.full ? fullBelt.size() : demoBelt.size());
}

inline int selectedToolSlot(ToolBeltView belt) {
    const auto* slots = toolSlots(belt);
    for (int i = 0; i < toolSlotCount(belt); ++i)
        if (slots[i].tool == belt.equipped ||
            (slots[i].alternateName && slots[i].alternate == belt.equipped))
            return i;
    return 0;
}

inline int nextTool(ToolBeltView belt, int step) {
    const int count = toolSlotCount(belt);
    return toolSlots(belt)[(selectedToolSlot(belt) + count + step) % count].tool;
}
} // namespace dtvr
