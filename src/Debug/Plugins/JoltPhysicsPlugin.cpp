#include <BLIB/Debug/Plugins/JoltPhysicsPlugin.hpp>

namespace bl
{
namespace debug
{
namespace plugins
{
JoltPhysicsPlugin::JoltPhysicsPlugin()
: Plugin("Jolt Physics") {}

void JoltPhysicsPlugin::setup(PluginSetupContext& context) {
    renderer.init(context.getEngine());
    // TODO - setup UI
}

void JoltPhysicsPlugin::update(float) {}

} // namespace plugins
} // namespace debug
} // namespace bl
