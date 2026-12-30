#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>

namespace dtvr {
// Dirt Town Mod Loader's kit.cpp redirects two HUD calls and the mouse check
// to three entries on one page. Only normalize a private copy for hashing.
// The caller verifies the original and the normalized function independently.
inline bool normalizeLoaderUi(uint32_t rva, std::string& code, std::string_view original) {
    if (code.size() != original.size())
        return false;
    const auto target = [&](size_t offset, unsigned char opcode) -> int64_t {
        if (offset + 5 > code.size() || static_cast<unsigned char>(code[offset]) != opcode)
            return -1;
        int32_t relative;
        std::memcpy(&relative, code.data() + offset + 1, sizeof(relative));
        return int64_t(rva) + int64_t(offset) + 5 + relative;
    };
    size_t mouse = 0;
    size_t length = 7;
    if (rva == 0x7c18b0) { // 27184849, Mod Loader 2.3.1 classic kit
        const auto page = target(0x7ca696 - rva, 0xe8) - 0x3c0;
        if (page < 0x2804000 || page >= 0x22804000 || (page & 0xffff) != 0x4000)
            return false;
        length = 8;
        bool hud = false;
        for (size_t i = 0; i + length <= code.size(); ++i) {
            if (target(i, 0xe8) == page + 0x40 && original[i] == '\xe8')
                hud = true;
            if (target(i, 0xe9) == page + 0x290) {
                if (mouse)
                    return false;
                mouse = i;
            }
        }
        if (!hud || !mouse)
            return false;
    } else {
        // PatchLight in Mod Loader 4.0.6. Offsets are relative to playUi.
        struct Sites {
            uint32_t routine, mouse, hud, late;
            std::string_view mouseCompare = "\x3a\x9c\x24"; // cmp bl, [rsp + disp32]
        };
        constexpr Sites sites[] = {
            {0x899ef0, 0x5910, 0x8e21, 0x8e66}, // 27290801
            {0x909040, 0x5aa0, 0xf357, 0x91b6}, // 27366926
            {0x985230, 0x5d60, 0xf61a, 0x94c6}, // 27489676
            {0x969d30, 0x7600, 0x10d74, 0xa916}, // 27535554
            {0x919240, 0x6e2f, 0xb74d, 0xb7d8, "\x3a\x84\x24"}, // 27700264 uses al
        };
        for (const auto& site : sites) {
            if (rva != site.routine)
                continue;
            const auto page = target(site.mouse, 0xe9) - 0xa0;
            if (site.mouse + length > code.size() || original.substr(site.mouse, 3) != site.mouseCompare ||
                page < 0x4000000 || page >= 0x60000000 || (page & 0xffff) ||
                target(site.hud, 0xe8) != page + 0x40 || target(site.late, 0xe8) != page + 0x60)
                return false;
            mouse = site.mouse;
        }
        if (!mouse)
            return false;
    }
    for (size_t i = 5; i < length; ++i)
        if (code[mouse + i] != '\x90')
            return false;
    code.replace(mouse, length, original.substr(mouse, length));
    return true;
}
} // namespace dtvr
