#pragma once
#include "platform.hpp"
#include "../vr/game_builds.hpp"
#include <optional>
#include <json.hpp>
namespace launcher {
using Json = nlohmann::json;
std::string readFile(const fs::path& file);
void writeFile(const fs::path& file, const std::string& data);
std::string sha256(const std::string& data);
std::string fileHash(const fs::path& file);
struct Paths {
    fs::path config, cache, logs, binaries, legacy;
};
struct Config {
    std::string game, proton, runtime, graphics = "auto";
    double scale = .75;
    bool controllers = true, antialiasing = false;
    bool alternateEyes = false, dynamicResolution = false, horizonLock = false,
         disableSeatTravel = false;
    std::string foveation = "off";
    Json json() const;
    std::string scaleArgument() const;
    static Config fromJson(const Json& value);
    static Config load(const Paths& dirs);
    void save(const Paths& dirs) const;
    void validate() const;
};
std::vector<fs::path> steamRoots();
std::vector<fs::path> steamLibraries(const std::vector<fs::path>& roots);
std::vector<std::string> vdfPaths(const std::string& data);
std::string discoverGame(const std::vector<fs::path>& roots = steamRoots());
struct Proton {
    fs::path executable, prefix, client;
};
Proton findProton(const Config& config, const std::vector<fs::path>& roots = steamRoots(),
                  std::optional<dtvr::GameEdition> edition = std::nullopt);
std::string windowsPath(const fs::path& file);
dtvr::GameEdition validateGame(const Config& config);
Environment runtimeEnvironment(const Config& config, const Paths& dirs,
                               Environment vars = environment());
Json inspectRuntime(const Paths& dirs, const Environment& vars);
struct Plan {
    std::vector<std::string> command;
    Environment vars;
    fs::path cwd;
};
Plan makePlan(const Config& config, const Paths& dirs, const std::string& command,
              bool diagnostic = false, std::optional<dtvr::GameEdition> edition = std::nullopt);
int run(const Config& config, const Paths& dirs, const std::string& command,
        bool diagnostic = false);
Paths prepare();
int gui(const Paths& dirs, Config config, bool smoke = false);
void selfTest();
} // namespace launcher
