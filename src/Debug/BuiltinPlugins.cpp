#include <BLIB/Debug/BuiltinPlugins.hpp>

#include <BLIB/Debug/Debug.hpp>

namespace bl
{
namespace debug
{
void BuiltinPlugins::init(Debug& owner) { navmeshPlugin = &owner.addPlugin<plugins::NavmeshPlugin>(); }

} // namespace debug
} // namespace bl
