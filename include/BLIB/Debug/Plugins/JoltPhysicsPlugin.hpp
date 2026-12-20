#ifndef BLIB_DEBUG_PLUGINS_JOLTPHYSICSPLUGIN_HPP
#define BLIB_DEBUG_PLUGINS_JOLTPHYSICSPLUGIN_HPP

#include <BLIB/Debug/Plugin.hpp>
#include <BLIB/Debug/Plugins/Detail/JoltRenderer.hpp>

namespace bl
{
namespace debug
{
namespace plugins
{
/**
 * @brief Plugin for Jolt physics debugging
 *
 * @ingroup Debug
 */
class JoltPhysicsPlugin : public Plugin {
public:
    /**
     * @brief Creates the plugin
     */
    JoltPhysicsPlugin();

    /**
     * @brief Destroys the plugin
     */
    virtual ~JoltPhysicsPlugin() = default;

private:
    detail::JoltRenderer renderer;

    virtual void setup(PluginSetupContext& context) override;
    virtual void update(float dt) override;
};

} // namespace plugins
} // namespace debug
} // namespace bl

#endif
