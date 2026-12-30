#include "game_builds.hpp"
#include "mod_loader.hpp"

#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <picosha2.h>

namespace dtvr {
struct CodeSignature {
    uint32_t size;
    std::string_view digest, mask;
};
struct SdlApiSignature {
    const char* name;
    SdlSlot slot;
    uint32_t dispatchOperand, initOperand, sourceOperand, storeOperand;
    bool indirectSource;
    CodeSignature wrapper, implementation;
};
} // namespace dtvr
#include "game_signatures.inc"

namespace dtvr {
namespace {
template <class T> T read(std::string_view bytes, size_t offset) {
    if (offset > bytes.size() || sizeof(T) > bytes.size() - offset)
        throw std::runtime_error("Truncated executable");
    T value;
    std::memcpy(&value, bytes.data() + offset, sizeof(value));
    return value;
}

struct Section {
    uint32_t rva, size, offset, flags, mappedSize;
};

struct Function {
    uint32_t rva, size;
};

constexpr uint32_t executable = 0x20000000, readable = 0x40000000, writable = 0x80000000;

class GameImage {
    std::string_view bytes;
    std::vector<Section> sections;

  public:
    uintptr_t base;
    std::vector<Function> functions;

    GameImage(std::string_view image, uintptr_t mappedBase) : bytes(image), base(mappedBase) {
        if (read<uint16_t>(bytes, 0) != 0x5a4d)
            throw std::runtime_error("Expected a Windows PE executable");
        const size_t pe = read<uint32_t>(bytes, 0x3c);
        if (read<uint32_t>(bytes, pe) != 0x4550 || read<uint16_t>(bytes, pe + 4) != 0x8664)
            throw std::runtime_error("Expected an x64 Windows executable");
        const auto count = read<uint16_t>(bytes, pe + 6);
        const auto optionalSize = read<uint16_t>(bytes, pe + 20);
        const size_t optional = pe + 24;
        if (!count || count > 96 || optionalSize < 144 ||
            read<uint16_t>(bytes, optional) != 0x20b || read<uint32_t>(bytes, optional + 108) < 4)
            throw std::runtime_error("Invalid PE headers");
        const auto imageSize = read<uint32_t>(bytes, optional + 56);
        if (mappedBase && imageSize != image.size())
            throw std::runtime_error("PE image size changed during load");
        if (!mappedBase)
            base = read<uint64_t>(bytes, optional + 24);
        for (size_t i = 0; i < count; ++i) {
            const size_t field = optional + optionalSize + i * 40;
            const auto flags = read<uint32_t>(bytes, field + 36);
            const auto rva = read<uint32_t>(bytes, field + 12);
            const auto size = read<uint32_t>(bytes, field + 8);
            if (rva > imageSize || size > imageSize - rva)
                throw std::runtime_error("Invalid PE section range");
            const auto available =
                mappedBase ? size : std::min(size, read<uint32_t>(bytes, field + 16));
            const auto offset = mappedBase ? rva : read<uint32_t>(bytes, field + 20);
            if (available && (offset > bytes.size() || available > bytes.size() - offset))
                throw std::runtime_error("Truncated PE section");
            sections.push_back({rva, available, offset, flags, size});
        }
        const auto entries = region(read<uint32_t>(bytes, optional + 136),
                                    read<uint32_t>(bytes, optional + 140), readable);
        if (entries.empty() || entries.size() % 12)
            throw std::runtime_error("Missing or invalid x64 function table");
        functions.reserve(entries.size() / 12);
        for (size_t i = 0; i < entries.size(); i += 12) {
            const auto begin = read<uint32_t>(entries, i), end = read<uint32_t>(entries, i + 4);
            if (begin >= end || (!functions.empty() && begin <= functions.back().rva) ||
                region(begin, end - begin, executable).empty())
                throw std::runtime_error("Invalid x64 function bounds");
            functions.push_back({begin, end - begin});
        }
    }

    std::string_view region(uint32_t rva, uint32_t size, uint32_t flags) const {
        for (const auto& section : sections) {
            if (rva < section.rva || (section.flags & flags) != flags)
                continue;
            const auto offset = rva - section.rva;
            if (offset < section.size && size <= section.size - offset)
                return bytes.substr(size_t(section.offset) + offset, size);
        }
        return {};
    }

    bool mappedRegion(uint32_t rva, uint32_t size, uint32_t flags) const {
        return std::any_of(sections.begin(), sections.end(), [&](const Section& section) {
            return (section.flags & flags) == flags && rva >= section.rva &&
                   size <= section.mappedSize && rva - section.rva <= section.mappedSize - size;
        });
    }

    uint32_t pointerRva(uint32_t rva) const {
        const auto address = read<uint64_t>(region(rva, 8, readable), 0);
        if (address < base || address - base > UINT32_MAX)
            throw std::runtime_error("Invalid SDL function pointer");
        return static_cast<uint32_t>(address - base);
    }

    uint32_t functionSize(uint32_t rva) const {
        const auto found = std::lower_bound(functions.begin(), functions.end(), rva,
                                            [](auto function, auto value) {
                                                return function.rva < value;
                                            });
        return found != functions.end() && found->rva == rva ? found->size : 0;
    }

    // x64 relative operands are signed and based at the end of the instruction.
    uint32_t relative(uint32_t operand) const {
        const auto data = region(operand, 4, executable);
        const auto target = int64_t(operand) + 4 + read<int32_t>(data, 0);
        if (target <= 0 || target > UINT32_MAX)
            throw std::runtime_error("Invalid relative address");
        return static_cast<uint32_t>(target);
    }
};

bool matchesCode(std::string code, const CodeSignature& signature) {
    constexpr std::string_view alphabet =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t offset = 0;
    for (char c : signature.mask) {
        const auto delta = alphabet.find(c);
        offset += delta;
        if (delta == alphabet.size() - 1)
            continue;
        code.replace(offset, 4, 4, '\0');
        offset += 4;
    }
    return picosha2::hash256_hex_string(code) == signature.digest;
}

bool matches(const GameImage& image, uint32_t rva, const CodeSignature& signature) {
    return image.functionSize(rva) == signature.size &&
           matchesCode(std::string(image.region(rva, signature.size, executable)), signature);
}

uint32_t findOptionalFunction(const GameImage& image, const CodeSignature& signature,
                              const char* name) {
    uint32_t match = 0;
    for (const auto& function : image.functions) {
        if (function.size != signature.size || !matches(image, function.rva, signature))
            continue;
        if (match)
            throw std::runtime_error(std::string("Ambiguous ") + name);
        match = function.rva;
    }
    return match;
}

uint32_t findFunction(const GameImage& image, const CodeSignature& signature, const char* name) {
    const auto match = findOptionalFunction(image, signature, name);
    if (!match)
        throw std::runtime_error(std::string("Missing ") + name);
    return match;
}

void checkTarget(const GameImage& image, uint32_t operand, uint32_t expected, const char* name) {
    if (image.relative(operand) != expected)
        throw std::runtime_error(std::string("Unexpected ") + name + " target");
}

void checkFunction(const GameImage& image, uint32_t rva, const CodeSignature& code,
                   const char* name) {
    if (!matches(image, rva, code))
        throw std::runtime_error(std::string("Changed ") + name);
}

void resolveSdl(const GameImage& image, GameBuild& build) {
    const auto init = findFunction(image, sdlInitCode, "SDL dynamic API initialization");
    const auto table = image.relative(init + 0x106);
    checkTarget(image, init + 0xa8, table, "SDL API table");
    const auto populate = image.relative(init + 0x119);
    checkFunction(image, populate, sdlPopulateCode, "SDL built-in API table writer");
    constexpr auto tableBytes =
        (static_cast<uint32_t>(SdlSlot::WaitAndAcquireGPUSwapchainTexture) + 1) * 8;
    if (table % 8 || image.region(table, tableBytes, readable | writable).empty())
        throw std::runtime_error("Invalid SDL API table");

    for (const auto& api : sdlApis) {
        const auto slot = static_cast<uint32_t>(api.slot);
        const auto entry = table + slot * 8;
        const auto wrapper = image.pointerRva(entry);
        checkFunction(image, wrapper, api.wrapper, api.name);
        checkTarget(image, wrapper + api.dispatchOperand, entry, api.name);
        checkTarget(image, wrapper + api.initOperand, init, api.name);

        // The built-in initializer writes pairs of pointers. Verify the pair's
        // destination and the actual implementation supplied for this lane.
        checkTarget(image, populate + api.storeOperand, table + (slot & ~1u) * 8, api.name);
        const auto source = image.relative(populate + api.sourceOperand);
        const auto implementation = api.indirectSource ? image.pointerRva(source) : source;
        checkFunction(image, implementation, api.implementation, api.name);
        if (api.slot == SdlSlot::WaitAndAcquireGPUSwapchainTexture)
            build.hooks.acquireWindow = implementation;
        if (api.slot == SdlSlot::BeginGPURenderPass)
            build.hooks.beginRenderPass = implementation;
        if (api.slot == SdlSlot::EndGPURenderPass)
            build.hooks.endRenderPass = implementation;
    }
    uint32_t keyboard = 0;
    for (const auto& function : image.functions) {
        if (function.size != 7)
            continue;
        const auto thunk = image.region(function.rva, function.size, executable);
        if (thunk.substr(0, 3) != "\x48\xff\x25" ||
            image.relative(function.rva + 3) !=
                table + static_cast<uint32_t>(SdlSlot::GetKeyboardState) * 8)
            continue;
        if (keyboard)
            throw std::runtime_error("Ambiguous SDL keyboard thunk");
        keyboard = function.rva;
    }
    if (!keyboard)
        throw std::runtime_error("Missing SDL keyboard thunk");
    build.sdlApiTable = table;
    build.hooks.keyboard = keyboard;
}

// Each renderer fingerprint selects a coherent set of code and layout checks.
// Call operands are offsets within the corresponding fingerprinted functions.
struct GameProfile {
    GameEdition edition;
    CodeSignature render, resize, targets, view, submit;
    CodeSignature analog, onFoot, walkerLookup, findLoader, findDozer, selectTool;
    CodeSignature play1, play2, playUi, syncUiScale, taskWidget;
    CodeSignature bindingDefaults;
    uint32_t firstRenderCall, secondRenderCall, projectionCall, viewCall;
    uint32_t newFrameCall, finalizeCall, taskCall, taskVisibility, pauseVisibility;
    uint32_t bindingTableOperand, defaultRowsOperand;
    std::array<uint32_t, 4> bindingRows;
    GameLayout layout;
    TaskCardLayout taskCard;
    bool analogHasBindingGroup = false;
    uint32_t seatedDozerCall = 0;
    std::array<uint32_t, 4> dozerStickBindingRows{};
    int32_t secondLoaderLookupDelta = 0;
    uint32_t walkerLookupCall = 0x4d;
    bool inlineVehicleLookups = false;
    uint32_t secondLoaderField = 0x1dd;
    // When onFoot inlines the search, selectTool still calls the walker lookup.
    uint32_t onFootCall = 0, selectToolCall = 0;
    uint32_t alternateDefaultsCall = 0;
    CodeSignature loadControls{}, readFloat{};
};

constexpr GameProfile profiles[]{
    {GameEdition::demo,
     demoRenderCode, demoResizeCode, demoTargetsCode, {}, submitCode,
     demoAnalogCode, demoOnFootCode, {}, demoFindLoaderCode, demoFindDozerCode, demoSelectToolCode,
     demoPlay1Code, demoPlay2Code, demoPlayUiCode, syncUiScaleCode, {},
     {},
     0x152, 0x2e7, 0x1e9, 0,
     0x4d94, 0x5612, 0, 0x5be, 0x5ba,
     0xc4, 0,
     {0x380, 0x3b8, 0x968, 0x9a0},
     {demoViewSize, 0x100, 0x9f0, 0x108, 0xeaa0, 0xe8c0, 0xc618, 0xc620, 0xc748, 0x948,
      0xe10, 0xe19},
     {}},
    {GameEdition::full, // 27140130
     fullRenderCode, fullResizeCode, fullTargetsCode, fullViewCode, submitCode,
     fullAnalogCode, fullOnFootCode, fullWalkerLookupCode, fullFindLoaderCode, fullFindDozerCode,
     fullSelectToolCode,
     fullPlay1Code, fullPlay2Code, fullPlayUiCode, syncUiScaleCode, fullTaskWidgetCode,
     {},
     0x258, 0x153, 0x7b5, 0x3faa,
     0x7ca6, 0x874b, 0x11c44, 0x9ff, 0x9fa,
     0x126, 0,
     {0x480, 0x4c8, 0xe58, 0xea0},
     {fullViewSize, 0x138, 0xb40, 0x140, 0x1506c, 0x14c60, 0x11808, 0x11810, 0x119a8, 0xa68,
      0x5bc, 0x5cc},
     {0x1b0cf, 0xd90, 0x5d38, 0x5c68, 0x15b68, 0x15b48, 0x23d0, 0x15dd8, 0x11560, 0x2328}},
    {GameEdition::full, // 27184849
     build27184849RenderCode, fullResizeCode, build27184849TargetsCode, build27184849ViewCode,
     submitCode,
     build27184849AnalogCode, build27184849OnFootCode, build27184849WalkerLookupCode,
     build27184849FindLoaderCode, build27184849FindDozerCode, build27184849SelectToolCode,
     build27184849Play1Code, build27184849Play2Code, build27184849PlayUiCode,
     build27184849SyncUiScaleCode, fullTaskWidgetCode,
     {},
     0x258, 0x293, 0x7ce, 0x4008,
     0x7f0b, 0x97ab, 0x110b9, 0xa4e, 0xa49,
     0x126, 0,
     {0x600, 0x660, 0x1380, 0x13e0},
     {fullViewSize, 0x138, 0xb88, 0x140, 0x152ec, 0x14ee0, 0x119e0, 0x119e8, 0x11bb0, 0xa68,
      0x5bc, 0x5cc},
     {0x1ac5f, 0xda0, 0x5d98, 0x5cc8, 0x15f08, 0x15ee8, 0x23d0, 0x16360, 0x1173c, 0x2328}},
    {GameEdition::full, // 27290801
     build27290801RenderCode, fullResizeCode, build27290801TargetsCode, build27290801ViewCode,
     build27290801SubmitCode,
     build27290801AnalogCode, build27290801OnFootCode, build27290801WalkerLookupCode,
     build27290801FindLoaderCode, build27290801FindDozerCode, build27290801SelectToolCode,
     build27290801Play1Code, build27290801Play2Code, build27290801PlayUiCode,
     build27290801SyncUiScaleCode, build27290801TaskWidgetCode,
     build27290801BindingDefaultsCode,
     0x2e1, 0x153, 0x74a, 0x3b09,
     0x8b80, 0xd727, 0x11652, 0xa6b, 0xa65,
     0xc1, 0xf9,
     {0x680, 0x6e8, 0x1450, 0x14b8},
     {fullViewSize, 0x138, 0xba0, 0x140, 0x15b5c, 0x15770, 0x11c98, 0x11ca0, 0x11e48, 0xa58,
      0x5bc, 0x5cc},
     {0x1b23f, 0xd00, 0x5f28, 0x5e58, 0x16788, 0x16768, 0x24c0, 0x16be0, 0x119e0, 0x23c8},
     true, 0x66f7, {0x12b0, 0x1318, 0x1380, 0x13e8}},
    {GameEdition::full, // 27366926
     build27366926RenderCode, fullResizeCode, build27290801TargetsCode, build27366926ViewCode,
     build27290801SubmitCode,
     build27290801AnalogCode, build27366926OnFootCode, build27366926WalkerLookupCode,
     build27366926FindLoaderCode, build27366926FindDozerCode, build27366926SelectToolCode,
     build27366926Play1Code, build27366926Play2Code, build27366926PlayUiCode,
     build27290801SyncUiScaleCode, build27290801TaskWidgetCode,
     build27290801BindingDefaultsCode,
     0x2e1, 0x153, 0x74a, 0x3b09,
     0x8f67, 0x9c87, 0x12631, 0xa5b, 0xa55,
     0xc1, 0xf9,
     {0x680, 0x6e8, 0x1450, 0x14b8},
     {fullViewSize, 0x138, 0xba0, 0x140, 0x154ec, 0x15110, 0x11800, 0x11808, 0x117e0, 0xa58,
      0x5bc, 0x5cc},
     {0x1b22f, 0xcf0, 0x5f48, 0x5e78, 0x16128, 0x16108, 0x24c0, 0x16580, 0x11380, 0x23c8},
     true, 0x6917, {0x12b0, 0x1318, 0x1380, 0x13e8}, -0x440},
    {GameEdition::full, // 27489676 (staging3)
     build27489676RenderCode, fullResizeCode, build27489676TargetsCode, build27489676ViewCode,
     build27290801SubmitCode,
     build27489676AnalogCode, build27489676OnFootCode, build27489676WalkerLookupCode,
     build27489676FindLoaderCode, build27489676FindDozerCode, build27489676SelectToolCode,
     build27489676Play1Code, build27489676Play2Code, build27489676PlayUiCode,
     build27290801SyncUiScaleCode, build27290801TaskWidgetCode,
     build27489676BindingDefaultsCode,
     0x2e1, 0x153, 0x7aa, 0x3ab9,
     0x9283, 0x9ff7, 0x13f45, 0xacb, 0xac5,
     0xe1, 0xf9,
     {0x700, 0x770, 0x1570, 0x15e0},
     {fullViewSize, 0x138, 0xba8, 0x140, 0x1589c, 0x154a0, 0x11ae0, 0x11ae8, 0x11ac0, 0xa88,
      0x5ec, 0x5fc},
     {0x1b0cf, 0xd60, 0x5fe8, 0x5f18, 0x16578, 0x16558, 0x2500, 0x169d0, 0x11660, 0x2408},
     true, 0x6bc0, {0x13b0, 0x1420, 0x1490, 0x1500}, -0x440},
    {GameEdition::full, // 27535554 (staging3)
     build27535554RenderCode, fullResizeCode, build27489676TargetsCode, build27489676ViewCode,
     build27290801SubmitCode,
     build27535554AnalogCode, build27535554OnFootCode, build27535554WalkerLookupCode,
     build27535554FindLoaderCode, build27535554FindDozerCode, build27535554SelectToolCode,
     build27535554Play1Code, build27535554Play2Code, build27535554PlayUiCode,
     build27290801SyncUiScaleCode, build27535554TaskWidgetCode,
     build27535554BindingDefaultsCode,
     0x299, 0x153, 0x7fb, 0x33d1,
     0xa6d3, 0xb3a7, 0x155ed, 0xab3, 0xaad,
     0xb1, 0x15c,
     {0x700, 0x770, 0x1570, 0x15e0},
     {fullViewSize, 0x138, 0xba8, 0x140, 0x15b5c, 0x15760, 0x11da0, 0x11da8, 0x11d80, 0xa88,
      0x5ec, 0x5fc, true},
     {0x1b0af, 0xd40, 0x5f78, 0x5ea8, 0x16838, 0x16818, 0x2500, 0x16c90, 0x11920, 0x2408},
     true, 0x8490, {0x13b0, 0x1420, 0x1490, 0x1500}, 0, 0x43, true},
    {GameEdition::full, // 27700264 (staging5)
     build27700264RenderCode, fullResizeCode, build27489676TargetsCode, build27700264ViewCode,
     build27290801SubmitCode,
     build27700264AnalogCode, build27700264OnFootCode, build27535554WalkerLookupCode,
     build27700264FindLoaderCode, build27700264FindDozerCode, build27700264SelectToolCode,
     build27700264Play1Code, build27700264Play2Code, build27700264PlayUiCode,
     build27290801SyncUiScaleCode, build27700264TaskWidgetCode,
     build27700264BindingDefaultsCode,
     0x297, 0x15d, 0x81b, 0x3493,
     0xb48e, 0xc3cb, 0x14180, 0xe28, 0xe22,
     0x253, 0xec,
     {0x7f8, 0x870, 0x1860, 0x18d8},
     {fullViewSize, 0x138, 0xba8, 0x140, 0x11a4c, 0x11820, 0xe790, 0xe798, 0xe770, 0x820,
      0x5ec, 0x5fc, true},
     {0x1b7af, 0x10a0, 0x4128, 0x4058, 0x200, 0x1e0, 0x120, 0x450, 0xe328, 0x28, 0xae8, 0x12498},
     true, 0x861f, {0x1680, 0x16f8, 0x1770, 0x17e8}, 0, 0x5e, true, 0x1cd, 0x8576, 0x14ac9, 0x47d,
     build27700264LoadControlsCode, build27700264ReadFloatCode},
};

void checkBinding(const GameImage& image, uint32_t row, std::string_view name, uint8_t channel) {
    const auto entry = image.region(row, 0x2b, readable);
    const auto address = read<uint64_t>(entry, 0);
    if (address < image.base || address - image.base > UINT32_MAX)
        throw std::runtime_error("Invalid vehicle binding name address");
    const auto actual = image.region(static_cast<uint32_t>(address - image.base),
                                      static_cast<uint32_t>(name.size() + 1), readable);
    if (actual.empty() || actual.back() != '\0' || actual.substr(0, name.size()) != name ||
        entry[0x2a] != static_cast<char>(channel))
        throw std::runtime_error("Changed vehicle binding: " + std::string(name));
}

void checkBindings(const GameImage& image, uint32_t analog, const GameProfile& profile) {
    // Following the analog routine's table reference confirms the channels
    // consumed by the controller hook even if data and code moved separately.
    auto table = image.relative(analog + profile.bindingTableOperand);
    if (profile.bindingDefaults.size) {
        // The game now copies the default rows into a vector on first use.
        checkFunction(image, table, profile.bindingDefaults, "default input binding initializer");
        if (profile.alternateDefaultsCall) {
            // Both grouped and ungrouped paths initialize and read the same vector.
            checkTarget(image, analog + profile.alternateDefaultsCall, table, "binding initializer");
            const auto vector = image.relative(table + 0xf3);
            checkTarget(image, analog + 0x106, vector, "grouped bindings");
            checkTarget(image, analog + 0x26f, vector, "ungrouped bindings");
        }
        table = image.relative(table + profile.defaultRowsOperand) + 8;
    }
    constexpr std::array<std::string_view, 4> names{"loader.lift", "loader.curl",
                                                    "dozer.blade_angle", "dozer.blade_pitch"};
    for (size_t i = 0; i < names.size(); ++i)
        checkBinding(image, table - 8 + profile.bindingRows[i], names[i], 4 + i);
    if (profile.dozerStickBindingRows[0]) {
        const auto& rows = profile.dozerStickBindingRows;
        checkBinding(image, table - 8 + rows[0], "dozer.throttle", 10);
        checkBinding(image, table - 8 + rows[1], "dozer.steer", 11);
        checkBinding(image, table - 8 + rows[2], "dozer.lift", 4);
        checkBinding(image, table - 8 + rows[3], "dozer.curl", 5);
    }
}

uint32_t findGameplayUi(const GameImage& image, const CodeSignature& signature,
                        std::string_view modLoaderFile, GameBuild& build) {
    if (const auto match = findOptionalFunction(image, signature, "gameplay UI"))
        return match;
    if (!modLoaderFile.empty() && build.edition == GameEdition::full) {
        const GameImage disk(modLoaderFile, 0);
        const auto rva = findFunction(disk, signature, "gameplay UI");
        if (image.functionSize(rva) == signature.size) {
            std::string copy(image.region(rva, signature.size, executable));
            if (normalizeLoaderUi(rva, copy, disk.region(rva, signature.size, executable)) &&
                matchesCode(std::move(copy), signature)) {
                build.modLoaderUi = true;
                return rva;
            }
        }
    }
    throw std::runtime_error("Missing gameplay UI");
}

GameBuild resolveHooks(const GameImage& image, const GameProfile& profile, uint32_t renderer,
                       std::string_view modLoaderFile) {
    const bool full = profile.edition == GameEdition::full;
    GameBuild build{};
    build.edition = profile.edition;
    build.layout = profile.layout;
    build.taskCard = profile.taskCard;
    build.analogHasBindingGroup = profile.analogHasBindingGroup;
    auto& hooks = build.hooks;
    hooks.render = renderer;
    hooks.vertex = findFunction(image, vertexCode, "vertex uniforms");
    hooks.fragment = findFunction(image, fragmentCode, "fragment uniforms");
    hooks.projection = findFunction(image, projectionCode, "camera projection");
    hooks.submit = findFunction(image, profile.submit, "D3D12 submission");
    hooks.resize = findFunction(image, profile.resize, "render resize");
    hooks.analog = findFunction(image, profile.analog, "analog input");
    hooks.drawUi = findFunction(image, drawUiCode, "ImGui GPU draw");
    // Both getters in the verified draw function must point to the same ImGui context.
    const auto contextGetter = image.relative(hooks.drawUi + 0xbe);
    const auto ioGetter = image.relative(hooks.drawUi + 0xdc);
    const auto contextCode = image.region(contextGetter, 8, executable);
    const auto ioCode = image.region(ioGetter, 12, executable);
    if (contextCode.substr(0, 3) != "\x48\x8b\x05" || contextCode.substr(7) != "\xc3" ||
        ioCode.substr(0, 3) != "\x48\x8b\x05" || ioCode.substr(7) != "\x48\x83\xc0\x30\xc3" ||
        image.relative(contextGetter + 3) != image.relative(ioGetter + 3))
        throw std::runtime_error("Unexpected ImGui context getters");
    build.guiContext = image.relative(contextGetter + 3);
    if (!image.mappedRegion(build.guiContext, 8, readable | writable))
        throw std::runtime_error("Invalid ImGui context pointer");
    hooks.uiNewFrame = findFunction(image, uiNewFrameCode, "ImGui SDL frame");
    hooks.finalizeUi = findFunction(image, finalizeUiCode, "ImGui frame finalization");
    const auto playUi = findGameplayUi(image, profile.playUi, modLoaderFile, build);
    const auto newFrameOperand = playUi + profile.newFrameCall;
    checkTarget(image, newFrameOperand, hooks.uiNewFrame, "gameplay ImGui frame");
    const auto finalizeOperand = playUi + profile.finalizeCall;
    checkTarget(image, finalizeOperand, hooks.finalizeUi, "gameplay ImGui finalization");
    build.playUiCaller = newFrameOperand + 4;
    build.finalizePlayUiCaller = finalizeOperand + 4;
    build.taskVisibilityOffset = profile.taskVisibility;
    build.pauseVisibilityOffset = profile.pauseVisibility;
    if (full) {
        build.taskWidget = findFunction(image, profile.taskWidget, "gameplay task widget");
        checkTarget(image, playUi + profile.taskCall, build.taskWidget, "gameplay task widget");
    }
    const auto syncUiScale = findFunction(image, profile.syncUiScale, "UI scale update");
    build.setUiScale = image.relative(syncUiScale + 0x78);
    checkFunction(image, build.setUiScale, setUiScaleCode, "UI scale setter");
    build.nativeUiScale = image.relative(syncUiScale + 0xa5);
    if (image.relative(syncUiScale + 0x4f) != build.nativeUiScale ||
        !image.mappedRegion(build.nativeUiScale, sizeof(float), readable | writable))
        throw std::runtime_error("Invalid native UI scale cache");
    build.onFoot = findFunction(image, profile.onFoot, "walker check");
    build.selectTool = findFunction(image, profile.selectTool, "tool selection");
    build.findLoader = findFunction(image, profile.findLoader, "loader lookup");
    build.findDozer = findFunction(image, profile.findDozer, "dozer lookup");
    if (profile.seatedDozerCall)
        checkTarget(image, playUi + profile.seatedDozerCall, build.findDozer, "seated dozer lookup");

    const auto first = findFunction(image, profile.play1, "play render caller");
    const auto second = findFunction(image, profile.play2, "alternate play render caller");
    const auto firstOperand = first + profile.firstRenderCall;
    const auto secondOperand = second + profile.secondRenderCall;
    checkTarget(image, firstOperand, hooks.render, "play renderer");
    checkTarget(image, secondOperand, hooks.render, "alternate play renderer");
    build.playCallers = {firstOperand + 4, secondOperand + 4};

    checkTarget(image, hooks.render + profile.projectionCall, hooks.projection, "projection");
    const auto targets = image.relative(hooks.resize + 0x80);
    checkFunction(image, targets, profile.targets, "render target setup");
    // Verify the stores of the two full-resolution texture handles. The nearby
    // device pointer is also used during texture creation but is not a texture.
    const auto targetStore = [&](uint32_t offset) {
        const auto store = image.region(targets + offset, 7, executable);
        if (store.substr(0, 3) != "\x48\x89\x83")
            throw std::runtime_error("Unexpected render target store");
        return read<uint32_t>(store, 3);
    };
    if (targetStore(0x11b) != build.layout.colorTarget ||
        targetStore(0x225) != build.layout.normalTarget)
        throw std::runtime_error("Render target layout differs from texture stores");
    if (full) {
        checkFunction(image, image.relative(hooks.render + profile.viewCall), profile.view,
                      "view uniforms");
        auto walkerCaller = build.onFoot;
        if (profile.selectToolCall) {
            checkTarget(image, playUi + profile.onFootCall, build.onFoot, "on-foot check");
            checkTarget(image, playUi + profile.selectToolCall, build.selectTool, "tool selection");
            walkerCaller = build.selectTool;
        }
        checkFunction(image, image.relative(walkerCaller + profile.walkerLookupCall),
                      profile.walkerLookup, "walker collection lookup");
    }
    if (profile.inlineVehicleLookups) {
        // Both searches are part of the fingerprinted functions. Check the
        // collection loads against the offsets used by the controller hook.
        const auto field = [&](uint32_t operand) {
            return read<uint32_t>(image.region(operand, 4, executable), 0);
        };
        if (field(build.findLoader + 0x26) != build.layout.loaderCollection ||
            field(build.findLoader + profile.secondLoaderField) != build.layout.secondLoaderCollection ||
            field(build.findDozer + 0x6) != build.layout.dozerCollection)
            throw std::runtime_error("Vehicle collection layout differs from lookup code");
    } else if (full) {
        const auto loader = image.relative(build.findLoader + 0x14);
        checkFunction(image, loader, fullLoaderLookupCode, "loader collection lookup");
        // Earlier builds share one lookup. Builds since 27366926 have two copies with
        // identical fingerprints, as do several unrelated machine lookups.
        const auto secondLoader = image.relative(build.findLoader + 0x39);
        if (int64_t(secondLoader) - loader != profile.secondLoaderLookupDelta)
            throw std::runtime_error("Unexpected second loader collection target");
        if (secondLoader != loader)
            checkFunction(image, secondLoader, fullLoaderLookupCode, "second loader collection lookup");
        checkFunction(image, image.relative(build.findDozer + 0x8), fullDozerLookupCode,
                      "dozer collection lookup");
    }

    checkBindings(image, hooks.analog, profile);
    if (profile.loadControls.size) {
        // Optional controls.toml overrides. Verify the caller's stack layout and
        // the float reader used for pitch, follow share and follow smoothing.
        const auto caller = findOptionalFunction(image, profile.loadControls, "controls loader");
        if (caller) {
            const auto reader = image.relative(caller + 0x15e4);
            if (matches(image, reader, profile.readFloat) &&
                image.relative(caller + 0x16bf) == reader && image.relative(caller + 0x1708) == reader) {
                build.loadControls = caller;
                build.loadControlsEnd = caller + profile.loadControls.size;
                build.readFloat = reader;
            }
        }
    }
    build.directDozerSticks = profile.dozerStickBindingRows[0] != 0;
    resolveSdl(image, build);
    return build;
}
} // namespace

GameBuild resolveGame(std::string_view bytes, uintptr_t mappedBase, std::string_view modLoaderFile) {
    const GameImage image(bytes, mappedBase);
    const GameProfile* selected = nullptr;
    uint32_t renderer = 0;
    for (const auto& profile : profiles) {
        const auto candidate = findOptionalFunction(image, profile.render, "world renderer");
        if (!candidate)
            continue;
        if (selected)
            throw std::runtime_error("Ambiguous world renderer");
        selected = &profile;
        renderer = candidate;
    }
    if (!selected)
        throw std::runtime_error("VR signatures did not match. Missing world renderer.");
    return resolveHooks(image, *selected, renderer, mappedBase ? modLoaderFile : std::string_view{});
}
} // namespace dtvr
