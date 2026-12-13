#include "core.hpp"
#include <clocale>
#include <cmath>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace launcher {
void selfTest() {
    auto require = [](bool ok, const char* test) {
        if (!ok)
            throw std::runtime_error(std::string("Launcher check failed: ") + test);
    };
    auto rejects = [&](auto action, const char* test) {
        bool rejected = false;
        try {
            action();
        } catch (const std::exception&) {
            rejected = true;
        }
        require(rejected, test);
    };
    require(sha256("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
            "SHA-256 vector");
    const auto root = fs::temp_directory_path() /
                      path("dirttown-launcher-" + std::to_string(processId()) + "-å space $()");
    privateDirectory(root);
    struct Cleanup {
        fs::path p;
        ~Cleanup() {
            std::error_code e;
            fs::remove_all(p, e);
        }
    } cleanup{root};
    Paths dirs{root / "config", root / "cache", root / "logs", root / "bin", root / "legacy"};
    Config c;
    constexpr auto demo = dtvr::GameEdition::demo, full = dtvr::GameEdition::full;
    require(!c.antialiasing && !Config::fromJson(Json::object()).antialiasing,
            "antialiasing defaults off");
    require(Config::fromJson({{"antialiasing", true}}).antialiasing,
            "explicit antialiasing opt-in preserved");
    require(!c.horizonLock && Config::fromJson({{"horizon_lock", true}}).horizonLock,
            "horizon lock defaults off and preserves opt-in");
    require(!c.disableSeatTravel && Config::fromJson({{"disable_seat_travel", true}}).disableSeatTravel,
            "seat travel setting defaults off and preserves opt-in");
    c.game = text(root / "Steam Library/steamapps/common/Dirt Town Demo");
    c.scale = 1;
    c.controllers = false;
    writeFile(dirs.legacy / "config.json", c.json().dump());
    auto loaded = Config::load(dirs);
    require(loaded.game == c.game && loaded.scale == 1 && !loaded.controllers,
            "migrate preferences");
    loaded.scale = .625;
    loaded.save(dirs);
    require(Config::load(dirs).scale == .625, "save/read preferences");
    for (double scale : {0., .1, 2., std::numeric_limits<double>::quiet_NaN(),
                         std::numeric_limits<double>::infinity()}) {
        auto invalid = c;
        invalid.scale = scale;
        rejects(
            [&] {
                invalid.validate();
            },
            "resolution validation");
    }
    auto invalid = c;
    invalid.graphics = "unknown";
    rejects(
        [&] {
            invalid.validate();
        },
        "graphics validation");
    const auto vdf = vdfPaths(
        "\"libraryfolders\" { \"0\" { \"path\" \"D:\\\\Steam Library\" } \"1\" { \"path\" \"/games/å\" } }");
    require(vdf.size() == 2 && vdf[0] == "D:\\Steam Library" && vdf[1] == "/games/å", "VDF paths");
    auto steam = root / "Steam", other = root / "Other Library";
    writeFile(steam / "steamapps/libraryfolders.vdf", "\"path\" " + Json(text(other)).dump());
    auto libraries = steamLibraries({steam});
    require(libraries.size() == 2 && libraries[1] == other, "secondary Steam libraries");
    const auto demoInstall = steam / "steamapps/common/Dirt Town Demo";
    const auto fullInstall = other / "steamapps/common/Dirt Town";
    writeFile(demoInstall / "dirttown.exe", "fixture");
    require(fs::equivalent(path(discoverGame({steam})), demoInstall), "discover demo");
    writeFile(fullInstall / "dirttown.exe", "fixture");
    require(fs::equivalent(path(discoverGame({steam})), fullInstall),
            "prefer full game in secondary library");
    writeFile(path(c.game) / "dirttown.exe", "unknown game");
    rejects(
        [&] {
            validateGame(c);
        },
        "unsupported game rejection");
    require(readFile(path(c.game) / "dirttown.exe") == "unknown game", "game remains read-only");
    for (const char* file :
         {"vr-launch.exe", "openxr_loader.dll", "dirttown-vr.dll", "core-test.exe"})
        writeFile(dirs.binaries / file, "fixture");
#ifndef _WIN32
    auto proton = root / "Recorded Proton/proton";
    writeFile(proton, "fixture");
    auto prefix = path(c.game).parent_path().parent_path() / "compatdata" / dtvr::steamAppId(demo);
    writeFile(prefix / "config_info", text(proton.parent_path()) + "/files/share/fonts/\n");
    require(findProton(c, {steam}).executable == proton, "recorded Proton");
    c.proton = text(proton);
    auto diagnostics = c;
    diagnostics.game.clear();
    auto diagnosticProton = findProton(diagnostics, {steam});
    require(diagnosticProton.executable == proton && diagnosticProton.prefix.empty(),
            "explicit Proton without a game folder");
    auto installedProton = steam / "steamapps/common/Proton - Experimental/proton";
    writeFile(installedProton, "fixture");
    diagnostics.proton.clear();
    require(findProton(diagnostics, {steam}).executable == installedProton,
            "discover Proton without a game folder");
#endif
    c.antialiasing = false;
    c.graphics = "d3d11";
    auto plan = [&] {
        struct NumericLocale {
            std::string previous = std::setlocale(LC_NUMERIC, nullptr);
            ~NumericLocale() {
                std::setlocale(LC_NUMERIC, previous.c_str());
            }
        } numericLocale;
        // Reproduce GTK's decimal-comma locale where installed. The same
        // checks also run on hosts that only provide the default C locale.
        for (const char* name : {"sv_SE.UTF-8", "sv_SE.utf8", "Swedish_Sweden.1252"})
            if (std::setlocale(LC_NUMERIC, name))
                break;
        c.scale = .625;
        require(c.scaleArgument() == "0.625", "locale-independent GUI scale argument");
        return makePlan(c, dirs, "launch", false, demo);
    }();
    require(plan.vars.at("DIRTTOWN_VR_RESOLUTION_SCALE") == "0.625",
            "locale-independent injected scale");
    require(plan.vars.at("DIRTTOWN_VR_CONTROLLERS") == "0" &&
                plan.vars.at("DIRTTOWN_VR_TAA") == "0" &&
                plan.vars.at("DIRTTOWN_VR_HORIZON_LOCK") == "0" &&
                plan.vars.at("DIRTTOWN_VR_DISABLE_SEAT_TRAVEL") == "0" &&
                plan.vars.at("DIRTTOWN_VR_GRAPHICS") == "d3d11",
            "per-launch settings");
#ifdef _WIN32
    require(plan.command.size() == 3 && plan.command[0] == text(dirs.binaries / "vr-launch.exe"),
            "native Windows plan");
#else
    require(plan.command.size() == 5 && plan.command[0] == c.proton && plan.command[1] == "run" &&
                plan.command[3].find("Z:") == 0,
            "Proton plan");
    require(
        plan.vars.at("STEAM_COMPAT_DATA_PATH") ==
            text(path(c.game).parent_path().parent_path() / "compatdata" / dtvr::steamAppId(demo)),
        "correct game prefix");
#endif
    require(plan.vars.at("SteamAppId") == "5471710" && plan.vars.at("SteamGameId") == "5471710",
            "demo Steam identity");
    auto fullPlan = makePlan(c, dirs, "launch", false, full);
    require(fullPlan.vars.at("SteamAppId") == "5275590" &&
                fullPlan.vars.at("SteamGameId") == "5275590",
            "use verified full-game edition even in a renamed folder");
#ifndef _WIN32
    require(fullPlan.vars.at("STEAM_COMPAT_DATA_PATH") ==
                text(path(c.game).parent_path().parent_path() / "compatdata" / "5275590"),
            "full game prefix");
#endif
    const auto hookTest = makePlan(c, dirs, "hook-test", false, full);
    require(hookTest.command.back() == "--verify-hooks" &&
                hookTest.vars.at("DIRTTOWN_VR_DIAGNOSTIC") == "1",
            "suspended hook verification plan");
    auto offline = c;
    offline.runtime = text(root / "absent-runtime.json");
    require(!makePlan(offline, dirs, "core-test").command.empty(),
            "offline tests must not load a configured headset runtime");
    rejects(
        [&] {
            makePlan(offline, dirs, "launch", false, full);
        },
        "game launch must validate the configured headset runtime");
    fs::remove(dirs.binaries / "dirttown-vr.dll");
    rejects(
        [&] {
            makePlan(c, dirs, "launch", false, demo);
        },
        "missing binary validation");
    auto manifest = root / "runtime/custom.json";
    Json data = {
        {"runtime", {{"library_path", "lib/runtime.so"}, {"MND_libmonado_path", "lib/monado.so"}}}};
    writeFile(manifest, data.dump());
    c.runtime = text(manifest);
    Environment base{{"KEEP", "yes"}, {"XDG_CONFIG_HOME", text(root / "user-config")}};
    writeFile(root / "user-config/openvr/openvrpaths.vrpath", "{}");
    const auto selected = runtimeEnvironment(c, dirs, base);
    require(readFile(manifest) == data.dump() && base.size() == 2,
            "runtime source/environment preserved");
#ifdef _WIN32
    require(fs::equivalent(path(selected.at("XR_RUNTIME_JSON")), manifest),
            "Windows runtime override");
#else
    auto overlay = path(selected.at("XDG_CONFIG_HOME")) / "openxr/1/active_runtime.json";
    auto rewritten = Json::parse(readFile(overlay));
    require(rewritten["runtime"]["library_path"] == text(root / "runtime/lib/runtime.so") &&
                rewritten["runtime"]["MND_libmonado_path"] == text(root / "runtime/lib/monado.so"),
            "relative runtime libraries");
    require(selected.at("VR_PATHREG_OVERRIDE") ==
                    text(root / "user-config/openvr/openvrpaths.vrpath") &&
                !selected.count("XR_RUNTIME_JSON"),
            "preserve Proton bridge/bootstrap");
    data["runtime"]["name"] = "WiVRn";
    writeFile(manifest, data.dump());
    const bool xrizerInstalled = fs::is_regular_file("/opt/xrizer/openvrpaths.vrpath") &&
                                 fs::is_regular_file("/opt/xrizer/bin/linux64/vrclient.so");
    require(runtimeEnvironment(c, dirs, base).at("VR_PATHREG_OVERRIDE") ==
                (xrizerInstalled ? "/opt/xrizer/openvrpaths.vrpath"
                                 : selected.at("VR_PATHREG_OVERRIDE")),
            "WiVRn bootstraps Proton through XRizer when available");
    base["VR_OVERRIDE"] = "/custom/runtime";
    require(runtimeEnvironment(c, dirs, base).at("VR_PATHREG_OVERRIDE") ==
                selected.at("VR_PATHREG_OVERRIDE"),
            "explicit OpenVR runtime takes precedence");
    base.erase("VR_OVERRIDE");
    base["VR_PATHREG_OVERRIDE"] = "/custom/vrpath";
    require(runtimeEnvironment(c, dirs, base).at("VR_PATHREG_OVERRIDE") == "/custom/vrpath",
            "explicit bootstrap override");
    for (const char* invalid : {"", "relative-path"}) {
        base["XDG_CONFIG_HOME"] = invalid;
        const auto fallback = runtimeEnvironment(c, dirs, base);
        require(fallback.at("XDG_CONFIG_DIRS").find(text(homePath() / ".config") + ":") == 0,
                "runtime overlay ignores invalid XDG config directories");
    }
#endif
    require(quoteWindows(L"a b") == L"\"a b\"" && quoteWindows(L"a\\") == L"\"a\\\\\"" &&
                quoteWindows(L"a\"b") == L"\"a\\\"b\"",
            "Windows argument escaping");
    LaunchLock lock(root / "launch.lock");
    rejects(
        [&] {
            LaunchLock second(root / "launch.lock");
        },
        "concurrent launch exclusion");
    Process child;
    child.start({text(executablePath()), "--help"}, environment(), root, root / "child.log");
    require(child.wait() == 0 &&
                readFile(root / "child.log").find("Dirt Town VR") != std::string::npos,
            "child process and Unicode paths");
}
} // namespace launcher
