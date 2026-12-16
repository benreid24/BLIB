#include <BLIB/Engine/Settings.hpp>

#include <BLIB/Engine/Configuration.hpp>
#include <BLIB/Logging.hpp>

namespace bl
{
namespace engine
{
namespace
{
constexpr const char* RendererCreateKey = "blib.engine.create_renderer";
constexpr const char* RendererPrefix    = "blib.engine.renderer.0";
} // namespace

Settings::Settings()
: appName(DefaultAppName)
, configFile(DefaultConfigFilePath)
, updateTime(DefaultUpdateInterval)
, maxFps(DefaultMaximumFramerate)
, allowVariableInterval(DefaultAllowVariableTimestep)
, loggingFps(DefaultLogFps)
, rendererSettings()
, assetsDir(DefaultAssetsPath)
, debugEnabled(DefaultDebugSystemEnabled)
, debugToggleKey(static_cast<int>(DefaultDebugSystemToggleKey))
, debugPauses(DefaultDebugPausesSimulation) {}

Settings& Settings::withConfigFile(std::string_view path) {
    configFile = path;
    return *this;
}

Settings& Settings::withAppName(std::string_view name) {
    appName = name;
    return *this;
}

Settings& Settings::withMaxFramerate(float fps) {
    maxFps = fps;
    return *this;
}

Settings& Settings::withUpdateInterval(float interval) {
    updateTime = interval;
    return *this;
}

Settings& Settings::withAllowVariableTimestep(bool allow) {
    allowVariableInterval = allow;
    return *this;
}

Settings& Settings::withLogFps(bool log) {
    loggingFps = log;
    return *this;
}

Settings& Settings::withRenderer(const rc::CreationSettings& settings) {
    rendererSettings = settings;
    return *this;
}

Settings& Settings::withAssetsPath(std::string_view path) {
    assetsDir = path;
    return *this;
}

Settings& Settings::withDebugSystemEnabled(bool enabled) {
    debugEnabled = enabled;
    return *this;
}

Settings& Settings::withDebugSystemToggleKey(sf::Keyboard::Key key) {
    debugToggleKey = static_cast<int>(key);
    return *this;
}

Settings& Settings::withDebugPausesSimulation(bool pauses) {
    debugPauses = pauses;
    return *this;
}

Settings& Settings::fromConfig() {
    appName               = Configuration::getOrDefault<std::string>(AppNameKey, appName);
    configFile            = Configuration::getOrDefault<std::string>(ConfigFileKey, configFile);
    updateTime            = Configuration::getOrDefault<float>(UpdatePeriodKey, updateTime);
    maxFps                = Configuration::getOrDefault<float>(MaxFpsKey, maxFps);
    allowVariableInterval = Configuration::getOrDefault<bool>(VariableTimestepKey, allowVariableInterval);
    loggingFps            = Configuration::getOrDefault<bool>(LogFpsKey, loggingFps);
    assetsDir             = Configuration::getOrDefault<std::string>(AssetsPathKey, assetsDir);
    debugEnabled          = Configuration::getOrDefault<bool>(DebugSystemEnabledKey, debugEnabled);
    debugToggleKey        = Configuration::getOrDefault<int>(DebugSystemToggleKey, debugToggleKey);
    debugPauses           = Configuration::getOrDefault<bool>(DebugPausesSimulationKey, debugPauses);

    if (Configuration::getOrDefault<bool>(RendererCreateKey, false) || rendererSettings.has_value()) {
        if (!rendererSettings.has_value()) { rendererSettings.emplace(); }
        rendererSettings.value().fromConfig(RendererPrefix);
    }

    return *this;
}

void Settings::syncToConfig() const {
    Configuration::set<std::string>(AppNameKey, appName);
    Configuration::set<std::string>(ConfigFileKey, configFile);
    Configuration::set<float>(UpdatePeriodKey, updateTime);
    Configuration::set<float>(MaxFpsKey, maxFps);
    Configuration::set<bool>(VariableTimestepKey, allowVariableInterval);
    Configuration::set<bool>(LogFpsKey, loggingFps);
    Configuration::set<std::string>(AssetsPathKey, assetsDir);
    Configuration::set<bool>(DebugSystemEnabledKey, debugEnabled);
    Configuration::set<int>(DebugSystemToggleKey, debugToggleKey);
    Configuration::set<bool>(DebugPausesSimulationKey, debugPauses);
    if (rendererSettings.has_value()) { rendererSettings.value().syncToConfig(RendererPrefix); }
}

float Settings::updateTimestep() const { return updateTime; }

std::uint64_t Settings::updateTimestepMicroseconds() const {
    return static_cast<std::uint64_t>(updateTime * 1'000'000.f);
}

float Settings::maximumFramerate() const { return maxFps; }

bool Settings::allowVariableTimestep() const { return allowVariableInterval; }

bool Settings::createRenderer() const { return rendererSettings.has_value(); }

bool Settings::logFps() const { return loggingFps; }

const std::optional<rc::CreationSettings>& Settings::getRendererCreationSettings() const { return rendererSettings; }

std::string_view Settings::assetsPath() const { return assetsDir; }

std::string_view Settings::applicationName() const { return appName; }

std::string_view Settings::configFilePath() const { return configFile; }

bool Settings::debugSystemEnabled() const { return debugEnabled; }

sf::Keyboard::Key Settings::debugSystemToggleKey() const { return static_cast<sf::Keyboard::Key>(debugToggleKey); }

bool Settings::debugPausesSimulation() const { return debugPauses; }

} // namespace engine
} // namespace bl
