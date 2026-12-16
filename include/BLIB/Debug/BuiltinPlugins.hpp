#ifndef BLIB_DEBUG_BUILTINPLUGINS_HPP
#define BLIB_DEBUG_BUILTINPLUGINS_HPP

#include <BLIB/Debug/Plugins/NavmeshPlugin.hpp>

namespace bl
{
namespace debug
{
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

private:
    plugins::NavmeshPlugin* navmeshPlugin = nullptr;

    BuiltinPlugins() = default;
    void init(Debug& owner);

    friend class Debug;
};

} // namespace debug
} // namespace bl

#endif
