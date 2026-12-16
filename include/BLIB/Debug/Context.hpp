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
