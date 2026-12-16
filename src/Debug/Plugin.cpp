#include <BLIB/Debug/Plugin.hpp>

#include <BLIB/Engine/Engine.hpp>

namespace bl
{
namespace debug
{
Plugin::Plugin(std::string_view name)
: name(name)
, engine(nullptr) {}

Debug& Plugin::getDebug() {
    if (!engine) { throw std::runtime_error("Plugin not initialized"); }
    return engine->debug();
}

QuickDisplay& Plugin::getQuickDisplay() {
    if (!engine) { throw std::runtime_error("Plugin not initialized"); }
    return engine->debug().getQuickDisplay();
}

void Plugin::initInternal(Debug& debug) { engine = &debug.engine; }

} // namespace debug
} // namespace bl
