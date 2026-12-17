#include <BLIB/Debug/Menu.hpp>

#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Interfaces/GUI/Packers/LinePacker.hpp>

namespace bl
{
namespace debug
{
namespace
{
sf::FloatRect getRegion(engine::Engine& engine) {
    const float sx = static_cast<float>(engine.renderer().getWindow().getSfWindow().getSize().x);
    const float w  = sx * 0.3f;
    const float h  = static_cast<float>(engine.renderer().getWindow().getSfWindow().getSize().y) * 0.75f;
    return sf::FloatRect{sf::Vector2f{sx - w, 0.f}, sf::Vector2f{w, h}};
}
} // namespace

Menu::Menu(engine::Engine& engine)
: engine(engine) {}

void Menu::init() {
    gui = gui::GUI::create(
        engine.debug().getWorld(),
        engine.debug().getObserver(),
        gui::LinePacker::create(gui::LinePacker::Vertical),
        getRegion(engine)
    );
    gui->setExpandsWidth(true);
    gui->setExpandsHeight(false);
    gui->setColor(sf::Color(0, 0, 0, 200), sf::Color::Black);
    gui->setOutlineThickness(2.f);
    gui->addToOverlay(&engine.debug().getOverlay(), false);
    gui->setVisible(false);
}

void Menu::cleanup() {
    gui->clearChildren(true);
    gui.release();
}

void Menu::setVisible(bool visible) { gui->setVisible(visible); }

void Menu::update(float dt) { gui->update(dt); }

bool Menu::processEvent(const sf::Event& event) {
    if (event.is<sf::Event::Resized>()) { gui->setRegion(getRegion(engine)); }
    return gui->processEvent(event);
}

gui::Box::Ptr Menu::getSectionForPlugin(const Plugin& plugin) {
    auto it = pluginSections.find(&plugin);
    if (it != pluginSections.end()) { return it->second; }
    gui::Box::Ptr section = gui::Box::create(gui::LinePacker::create());
    section->setRequisition({200.f, 32.f});
    section->setExpandsWidth(true);
    section->setColor(sf::Color(0, 0, 0, 150), sf::Color(0, 0, 40, 255));
    section->setOutlineThickness(1.f);
    gui->pack(section);
    pluginSections[&plugin] = section;
    return section;
}

void Menu::removePluginSection(const Plugin& plugin) {
    auto it = pluginSections.find(&plugin);
    if (it == pluginSections.end()) { return; }
    it->second->remove();
    pluginSections.erase(it);
}

} // namespace debug
} // namespace bl
