#include <BLIB/Debug/Plugins/NavmeshPlugin.hpp>

#include <BLIB/Debug/Menu.hpp>
#include <BLIB/Interfaces/GUI.hpp>

namespace bl
{
namespace debug
{
namespace plugins
{
NavmeshPlugin::NavmeshPlugin()
: Plugin("Navmesh") {}

void NavmeshPlugin::setup(PluginSetupContext& context) {
    auto box = context.getMenu().getSectionForPlugin(*this);

    box->pack(gui::Label::create("Navmesh Debug"));

    // TODO - setup navmesh debug rendering
}

void NavmeshPlugin::setupMenu(PluginMenuContext& context) {
    // TODO - setup navmesh debug menu
}

void NavmeshPlugin::update(float dt) {
    // TODO - update navmesh debug rendering
}

} // namespace plugins
} // namespace debug
} // namespace bl
