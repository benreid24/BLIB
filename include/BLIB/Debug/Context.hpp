#ifndef BLIB_DEBUG_CONTEXT_HPP
#define BLIB_DEBUG_CONTEXT_HPP

namespace bl
{
namespace engine
{
class Engine;
}

namespace debug
{
class Debug;
class Menu;
class QuickDisplay;

/**
 * @brief Context passed to plugins for initialization
 *
 * @ingroup Debug
 */
class PluginSetupContext {
public:
    /**
     * @brief Creates the context
     *
     * @param engine The game engine instance
     */
    PluginSetupContext(engine::Engine& engine)
    : engine(engine) {}

    /**
     * @brief Returns the engine instance
     */
    engine::Engine& getEngine() { return engine; }

    /**
     * @brief Returns the debug system instance
     */
    Debug& getDebug();

    /**
     * @brief Returns the debug menu instance
     */
    Menu& getMenu();

    /**
     * @brief Returns the debug display instance
     */
    QuickDisplay& getQuickDisplay();

private:
    engine::Engine& engine;
};

/**
 * @brief Context passed to plugins for them to generate their debug menu
 *
 * @ingroup Debug
 */
class PluginMenuContext {
public:
    //

private:
    //
};

} // namespace debug
} // namespace bl

#endif
