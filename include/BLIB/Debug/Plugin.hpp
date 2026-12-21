#ifndef BLIB_DEBUG_PLUGIN_HPP
#define BLIB_DEBUG_PLUGIN_HPP

#include <BLIB/Debug/Context.hpp>
#include <string_view>

namespace bl
{
namespace engine
{
class Engine;
}

namespace debug
{
class Debug;
class QuickDisplay;

/**
 * @brief Base class for all debug plugins
 *
 * @ingroup Debug
 */
class Plugin {
public:
    /**
     * @brief Creates the plugin
     *
     * @param name The display name of the plugin
     */
    Plugin(std::string_view name);

    /**
     * @brief Destroys the plugin
     */
    virtual ~Plugin() = default;

    /**
     * @brief Returns the name of the plugin
     */
    std::string_view getName() const { return name; }

protected:
    /**
     * @brief Derived classes should perform their initialization here
     *
     * @param context The initialization context
     */
    virtual void setup(PluginSetupContext& context) = 0;

    /**
     * @brief Called once per engine update loop before any system updates are dispatched
     */
    virtual void preUpdate() {}

    /**
     * @brief Derived classes should put any per-tick update logic in here. Called after all per-tick system updates
     *        complete and before the render thread is unblocked
     *
     * @param dt Elapsed engine time in seconds
     */
    virtual void update(float dt) = 0;

    /**
     * @brief Returns the game engine instance
     */
    engine::Engine& getEngine() { return *engine; }

    /**
     * @brief Returns the debug system
     */
    Debug& getDebug();

    /**
     * @brief Returns the debug quick display
     */
    QuickDisplay& getQuickDisplay();

private:
    const std::string_view name;
    engine::Engine*        engine;

    void initInternal(Debug& owner);

    friend class Debug;
};

} // namespace debug
} // namespace bl

#endif
