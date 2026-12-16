#ifndef BLIB_DEBUG_NAVMESHPLUGIN_HPP
#define BLIB_DEBUG_NAVMESHPLUGIN_HPP

#include <BLIB/Debug/Plugin.hpp>

namespace bl
{
namespace debug
{
/// Collection of builtin debug plugins
namespace plugins
{
/**
 * @brief Plugin that provides debug rendering for navmeshes
 *
 * @ingroup Debug
 */
class NavmeshPlugin : public Plugin {
public:
    /**
     * @brief Creates the plugin
     */
    NavmeshPlugin();

    /**
     * @brief Destroys the plugin
     */
    virtual ~NavmeshPlugin() = default;

private:
    virtual void setup(PluginSetupContext& context) override;
    virtual void setupMenu(PluginMenuContext& context) override;
    virtual void update(float dt) override;
};

} // namespace plugins
} // namespace debug
} // namespace bl

#endif
