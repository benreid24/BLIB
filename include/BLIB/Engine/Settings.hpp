#ifndef BLIB_ENGINE_SETTINGS_HPP
#define BLIB_ENGINE_SETTINGS_HPP

#include <BLIB/Render/CreationSettings.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <optional>
#include <string>
#include <string_view>

namespace bl
{
namespace engine
{
/**
 * @brief Collection of settings to create an Engine with, organized as a builder
 *
 * @ingroup Engine
 */
class Settings {
public:
    static constexpr std::string_view  DefaultAppName               = "BLIB Project";
    static constexpr std::string_view  DefaultConfigFilePath        = "blib.cfg";
    static constexpr std::string_view  DefaultAssetsPath            = "Assets";
    static constexpr float             DefaultUpdateInterval        = 1.f / 120.f;
    static constexpr float             DefaultMaximumFramerate      = 0.f;
    static constexpr bool              DefaultAllowVariableTimestep = true;
    static constexpr bool              DefaultCreateWindow          = true;
    static constexpr bool              DefaultDebugSystemEnabled    = true;
    static constexpr sf::Keyboard::Key DefaultDebugSystemToggleKey  = sf::Keyboard::Key::Grave;
    static constexpr bool              DefaultDebugPausesSimulation = true;
#ifdef BLIB_DEBUG
    static constexpr bool DefaultLogFps = true;
#else
    static constexpr bool DefaultLogFps = false;
#endif

    static constexpr const char* AppNameKey               = "blib.engine.app_name";
    static constexpr const char* ConfigFileKey            = "blib.engine.config_file";
    static constexpr const char* AssetsPathKey            = "blib.engine.assets_path";
    static constexpr const char* UpdatePeriodKey          = "blib.engine.update_period";
    static constexpr const char* MaxFpsKey                = "blib.engine.max_fps";
    static constexpr const char* VariableTimestepKey      = "blib.engine.variable_timestep";
    static constexpr const char* LogFpsKey                = "blib.engine.log_fps";
    static constexpr const char* MaxEntityKey             = "blib.engine.ecs_entity_count";
    static constexpr const char* DebugSystemEnabledKey    = "blib.engine.debug_system_enabled";
    static constexpr const char* DebugSystemToggleKey     = "blib.engine.debug_system_toggle_key";
    static constexpr const char* DebugPausesSimulationKey = "blib.engine.debug_pauses_simulation";

    /**
     * @brief Creates a new settings object with all default settings
     */
    Settings();

    /**
     * @brief Sets the file path to load the engine config from (local to the app data path)
     * @param path The path to the config file
     * @return A reference to this object
     */
    Settings& withConfigFile(std::string_view path);

    /**
     * @brief Sets the name of the application
     *
     * @param name The name of the application
     * @return Settings& Reference to this object
     */
    Settings& withAppName(std::string_view name);

    /**
     * @brief Sets the update interval to use for fixed physics updates
     *
     * @param interval Fixed timestep interval, in seconds
     * @return Settings& Reference to this object
     */
    Settings& withUpdateInterval(float interval);

    /**
     * @brief Sets the maximum framerate in fps. Pass 0 for no cap
     *
     * @param maxFps Maximum framerate in fps
     * @return Settings& Reference to this object
     */
    Settings& withMaxFramerate(float maxFps);

    /**
     * @brief Sets whether or not the engine may vary the update interval to catchup if the
     *        simulation falls behind. If a variable timestep is allowed, the update interval
     *        will be increased to match how long the updates take on average. The update
     *        interval may be adjusted down if performance improves. If a variable timestep is
     *        not allowed then updates will be skipped in order to catchup to real time.
     *
     * @param allow True to allow a variable timestep, false to skip frames to catchup
     * @return Settings& A reference to this object
     */
    Settings& withAllowVariableTimestep(bool allow);

    /**
     * @brief Sets whether or not to log FPS
     *
     * @param log True to log FPS, false to not
     * @return Settings& A reference to this object
     */
    Settings& withLogFps(bool log);

    /**
     * @brief Provides the creation settings for the renderer. If not set then no window
     *
     * @param settings The renderer creation settings
     * @return A reference to this object
     */
    Settings& withRenderer(const rc::CreationSettings& settings);

    /**
     * @brief Sets the root path of where engine assets are stored
     *
     * @param path The root asset path
     * @return A reference to this object
     */
    Settings& withAssetsPath(std::string_view path);

    /**
     * @brief Sets whether or not the debug system should be enabled
     *
     * @param enabled True to enable the debug system, false to disable it
     * @return A reference to this object
     */
    Settings& withDebugSystemEnabled(bool enabled);

    /**
     * @brief Sets the key to toggle the debug system
     *
     * @param key The key to toggle the debug system
     * @return A reference to this object
     */
    Settings& withDebugSystemToggleKey(sf::Keyboard::Key key);

    /**
     * @brief Sets whether or not the debug system should pause the simulation when open
     *
     * @param pauses True to pause the simulation when the debug system is open, false to not
     * @return A reference to this object
     */
    Settings& withDebugPausesSimulation(bool pauses);

    /**
     * @brief Loads the settings from the global engine config. See Settings.cpp for keys
     *
     * @return Settings& A reference to this object
     */
    Settings& fromConfig();

    /**
     * @brief Saves the settings to the global engine config
     */
    void syncToConfig() const;

    /**
     * @brief Returns the name of the application
     */
    std::string_view applicationName() const;

    /**
     * @brief Returns the path to the engine config file
     */
    std::string_view configFilePath() const;

    /**
     * @brief Returns the fixed physics update interval, in seconds
     */
    float updateTimestep() const;

    /**
     * @brief Returns the fixed physics update interval, in microseconds
     */
    std::uint64_t updateTimestepMicroseconds() const;

    /**
     * @brief Returns the maximum rendering framerate, in fps
     */
    float maximumFramerate() const;

    /**
     * @brief Returns whether or not a variable timestep may be used
     */
    bool allowVariableTimestep() const;

    /**
     * @brief Returns the creation settings of the renderer
     */
    const std::optional<rc::CreationSettings>& getRendererCreationSettings() const;

    /**
     * @brief Returns whether or not a window should be created
     */
    bool createRenderer() const;

    /**
     * @brief Returns whether or not the engine should log the fps
     */
    bool logFps() const;

    /**
     * @brief Returns the path to where engine assets are stored
     */
    std::string_view assetsPath() const;

    /**
     * @brief Returns whether or not the debug system should be enabled
     */
    bool debugSystemEnabled() const;

    /**
     * @brief Returns the key to toggle the debug system
     */
    sf::Keyboard::Key debugSystemToggleKey() const;

    /**
     * @brief Returns whether or not the debug system should pause the simulation when open
     */
    bool debugPausesSimulation() const;

private:
    std::string                         appName;
    std::string                         configFile;
    float                               updateTime;
    float                               maxFps;
    bool                                allowVariableInterval;
    bool                                loggingFps;
    std::optional<rc::CreationSettings> rendererSettings;
    std::string                         assetsDir;
    bool                                debugEnabled;
    int                                 debugToggleKey;
    bool                                debugPauses;
};

} // namespace engine
} // namespace bl

#endif
