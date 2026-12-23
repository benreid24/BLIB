#include <BLIB/Debug/Plugins/JoltPhysicsPlugin.hpp>

#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Systems/Physics3D.hpp>

namespace bl
{
namespace debug
{
namespace plugins
{
JoltPhysicsPlugin::JoltPhysicsPlugin()
: Plugin("Jolt Physics") {}

void JoltPhysicsPlugin::setup(PluginSetupContext& context) {
    // initializes global Jolt physics allocator etc
    context.getEngine().systems().registerSystemIfNotExists<sys::Physics3D>();

    renderer.init(context.getEngine());
    // TODO - setup UI
}

void JoltPhysicsPlugin::update(float) {}

} // namespace plugins
} // namespace debug
} // namespace bl
