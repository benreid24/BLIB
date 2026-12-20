#include <BLIB/Debug/BuiltinPlugins.hpp>

#include <BLIB/Debug/Debug.hpp>
#include <BLIB/Debug/Plugins/JoltPhysicsPlugin.hpp>
#include <BLIB/Debug/Plugins/NavmeshPlugin.hpp>

namespace bl
{
namespace debug
{
void BuiltinPlugins::init(Debug& owner) {
    navmeshPlugin     = &owner.addPlugin<plugins::NavmeshPlugin>();
    joltPhysicsPlugin = &owner.addPlugin<plugins::JoltPhysicsPlugin>();
}

} // namespace debug
} // namespace bl
