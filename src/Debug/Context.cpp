#include <BLIB/Debug/Context.hpp>

#include <BLIB/Engine/Engine.hpp>

namespace bl
{
namespace debug
{
Debug& PluginSetupContext::getDebug() { return engine.debug(); }

Menu& PluginSetupContext::getMenu() { return engine.debug().getMenu(); }

QuickDisplay& PluginSetupContext::getQuickDisplay() { return engine.debug().getQuickDisplay(); }

} // namespace debug
} // namespace bl
