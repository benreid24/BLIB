#include <BLIB/Debug/Debug.hpp>

namespace bl
{
namespace debug
{
Debug::Debug(engine::Engine& engine)
: engine(engine)
, isInitialized(false)
, active(false) {}

void Debug::init() {
    isInitialized = true;

    builtin.init(*this);
    // TODO - other members

    if (!deferredInit.empty()) {
        for (Plugin* plugin : deferredInit) { initPlugin(*plugin); }
        deferredInit.clear();
    }
}

void Debug::cleanup() {
    if (!isInitialized) { return; }

    // TODO - cleanup members
}

void Debug::update(float dt) {
    if (!active) { return; }
    for (auto& [_, plugin] : plugins) { plugin->update(dt); }
}

void Debug::initPlugin(Plugin& plugin) {
    PluginSetupContext context{engine};
    plugin.setup(context);
}

void Debug::makeActive() {
    if (!active) {
        active = true;
        // TODO - show UI
    }
}

void Debug::makeInactive() {
    if (active) {
        active = false;
        // TODO - hide UI
    }
}

void Debug::toggleActive() {
    if (active) { makeInactive(); }
    else { makeActive(); }
}

bool Debug::processEvent(const sf::Event& event) {
    if (!active) { return false; }
    // TODO - process event for debug UI
    return false;
}

} // namespace debug
} // namespace bl
