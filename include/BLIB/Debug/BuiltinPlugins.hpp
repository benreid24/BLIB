#ifndef BLIB_DEBUG_BUILTINPLUGINS_HPP
#define BLIB_DEBUG_BUILTINPLUGINS_HPP

namespace bl
{
namespace debug
{
class Debug;

namespace plugins
{
class NavmeshPlugin;
class JoltPhysicsPlugin;
} // namespace plugins

/**
 * @brief Collection of builtin debug plugins
 *
 * @ingroup Debug
 */
class BuiltinPlugins {
public:
    /**
     * @brief Returns the navmesh debug plugin
     */
    plugins::NavmeshPlugin& getNavmeshPlugin() { return *navmeshPlugin; }

    /**
     * @brief Returns the jolt physics debug plugin
     */
    plugins::JoltPhysicsPlugin& getJoltPhysicsPlugin() { return *joltPhysicsPlugin; }

private:
    plugins::NavmeshPlugin*     navmeshPlugin = nullptr;
    plugins::JoltPhysicsPlugin* joltPhysicsPlugin;

    BuiltinPlugins() = default;
    void init(Debug& owner);

    friend class Debug;
};

} // namespace debug
} // namespace bl

#endif
