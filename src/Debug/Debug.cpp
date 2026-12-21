#include <BLIB/Debug/Debug.hpp>

#include <BLIB/Engine/Engine.hpp>

namespace bl
{
namespace debug
{
Debug::Debug(engine::Engine& engine)
: engine(engine)
, menu(engine)
, isInitialized(false)
, active(false)
, mouseStateBeforeActive(input::MouseState::Default) {}

void Debug::init() {
    const VkRect2D region = engine.renderer().getFullRenderRegion();
    observer              = &engine.renderer().addVirtualObserver(region);
    world                 = engine.createWorld<engine::BasicWorld<rc::Overlay>>();
    observer->pushScene(world->scene());
    camera = &observer->getOverlayCamera();
    camera->setCoordinateSpaceOverride(glm::vec2(region.extent.width, region.extent.height));

    menu.init();
    // TODO - other members
    isInitialized = true;

    builtin.init(*this);

    if (!deferredInit.empty()) {
        for (Plugin* plugin : deferredInit) { initPlugin(*plugin); }
        deferredInit.clear();
    }
}

void Debug::cleanup() {
    if (!isInitialized) { return; }

    plugins.clear();

    menu.cleanup();
    // TODO - cleanup members

    world.release();
}

void Debug::preUpdate() {
    if (!active) { return; }
    for (auto& [_, plugin] : plugins) { plugin->preUpdate(); }
}

void Debug::update(float dt) {
    if (!active) { return; }
    for (auto& [_, plugin] : plugins) { plugin->update(dt); }
    menu.update(dt);
}

void Debug::initPlugin(Plugin& plugin) {
    PluginSetupContext context{engine};
    plugin.setup(context);
}

void Debug::makeActive() {
    if (!active) {
        active = true;
        menu.setVisible(true);
        mouseStateBeforeActive = engine.inputSystem().getMouseState();
        if (mouseStateBeforeActive != input::MouseState::Default) { engine.inputSystem().releaseMouse(); }
    }
}

void Debug::makeInactive() {
    if (active) {
        active = false;
        menu.setVisible(false);
        engine.inputSystem().setMouseState(mouseStateBeforeActive);
    }
}

void Debug::toggleActive() {
    if (active) { makeInactive(); }
    else { makeActive(); }
}

bool Debug::processEvent(const sf::Event& event) {
    if (!active) { return false; }

    if (event.is<sf::Event::Resized>()) {
        const VkRect2D region = engine.renderer().getFullRenderRegion();
        observer->assignRegion(region);
        camera->setCoordinateSpaceOverride(glm::vec2(region.extent.width, region.extent.height));
    }

    if (menu.processEvent(event)) { return true; }
    return false;
}

} // namespace debug
} // namespace bl
