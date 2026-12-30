#pragma once
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace dtvr {
// The game reads named settings through a few shared routines, each called as
// lea rdx, [name]; ...; call reader. Locate a reader from names it is always
// called with, so no fixed address is needed. All names must agree.
inline std::optional<uint32_t> findReader(std::string_view image,
                                          std::initializer_list<const char*> names) {
    auto callAfterLea = [&](std::string_view name) -> std::optional<uint32_t> {
        // Some builds store multiple copies of a key. Match the string at each
        // LEA target so unused copies don't count and all actual calls must agree.
        std::string key(1, '\0');
        key += name;
        key += '\0';
        std::optional<uint32_t> found;
        for (size_t i = 0; i + 7 <= image.size(); ++i) {
            // lea rdx, [rip + disp32]
            if (image[i] != '\x48' || image[i + 1] != '\x8d' || image[i + 2] != '\x15')
                continue;
            int32_t disp;
            std::memcpy(&disp, image.data() + i + 3, 4);
            const int64_t target = int64_t(i) + 7 + disp;
            if (target <= 0 || target >= int64_t(image.size()) ||
                image.substr(size_t(target) - 1, key.size()) != key)
                continue;
            for (size_t j = i + 7; j < i + 7 + 12 && j + 5 <= image.size(); ++j) {
                if (image[j] != '\xe8')
                    continue;
                int32_t rel;
                std::memcpy(&rel, image.data() + j + 1, 4);
                const int64_t call = int64_t(j) + 5 + rel;
                if (call <= 0 || call >= int64_t(image.size()))
                    break;
                if (found && *found != uint32_t(call))
                    return std::nullopt;
                found = uint32_t(call);
                break;
            }
        }
        return found;
    };
    std::optional<uint32_t> reader;
    for (auto name : names) {
        const auto call = callAfterLea(name);
        if (!call || (reader && *reader != *call))
            return std::nullopt;
        reader = call;
    }
    return reader;
}
// Camera tuning from controls.toml: reader(table, "cab.follow_share", float* value).
inline std::optional<uint32_t> findTunableReader(std::string_view image) {
    return findReader(image, {"cab.follow_share", "cab.follow_smooth", "cab.pitch_deg"});
}
// Machine data tables (each vehicle's [cab] and others):
// float reader(table, "seat_travel", float fallback).
inline std::optional<uint32_t> findTableReader(std::string_view image) {
    return findReader(image, {"seat_hz", "seat_damping", "seat_travel"});
}

// In staging5 the controls loader keeps a length and pointer in its frame
// while converting the selected TOML value to a float.
inline std::string_view controlKey(const char* stack) {
    size_t length;
    const char* data;
    std::memcpy(&length, stack + 0x40, sizeof(length));
    std::memcpy(&data, stack + 0x48, sizeof(data));
    return data && length <= 256 ? std::string_view(data, length) : std::string_view{};
}

struct TunableOverride {
    std::string name;
    float value;
    const char* source = "controls.ini";
};

// The first matching entry wins, just as in the machine data hook.
inline std::optional<TunableOverride> configureSeatTravel(std::vector<TunableOverride>& overrides,
                                                          bool disable) {
    for (const auto& tuning : overrides)
        if (tuning.name == "seat_travel")
            return tuning;
    if (!disable)
        return std::nullopt;
    overrides.push_back({"seat_travel", 0, "launcher"});
    return overrides.back();
}

// Parse "name=value" lines from controls.ini [game_tuning]. Invalid lines are
// returned in rejected so the caller can log them.
inline std::vector<TunableOverride> parseTuning(std::string_view section,
                                                std::vector<std::string>* rejected = nullptr) {
    std::vector<TunableOverride> result;
    size_t start = 0;
    while (start < section.size()) {
        auto end = section.find_first_of("\r\n", start);
        if (end == std::string_view::npos)
            end = section.size();
        auto line = section.substr(start, end - start);
        start = end + 1;
        auto trim = [](std::string_view s) {
            const auto first = s.find_first_not_of(" \t");
            if (first == std::string_view::npos)
                return std::string_view{};
            return s.substr(first, s.find_last_not_of(" \t") - first + 1);
        };
        line = trim(line);
        if (line.empty() || line[0] == ';' || line[0] == '#')
            continue;
        const auto equals = line.find('=');
        const auto name = trim(line.substr(0, equals));
        const auto text = equals == std::string_view::npos
                              ? std::string{}
                              : std::string(trim(line.substr(equals + 1)));
        char* stop = nullptr;
        const float value = text.empty() ? NAN : std::strtof(text.c_str(), &stop);
        // Dotted names are controls.toml tuning (cab.follow_share); plain names
        // are machine data fields (seat_travel).
        const bool validName = !name.empty() && name.front() >= 'a' && name.front() <= 'z' &&
                               name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_.") ==
                                   std::string_view::npos;
        if (!validName || !std::isfinite(value) || *stop) {
            if (rejected)
                rejected->emplace_back(line);
            continue;
        }
        result.push_back({std::string(name), value});
    }
    return result;
}
} // namespace dtvr
