#ifndef BLIB_DEBUG_MENU_HPP
#define BLIB_DEBUG_MENU_HPP

#include <BLIB/Interfaces/GUI/GUI.hpp>
#include <unordered_map>

namespace bl
{
namespace engine
{
class Engine;
}

namespace debug
{
class Debug;
class Plugin;

/**
 * @brief The engine debug menu. Plugins can add to it
 *
 * @ingroup Debug
 */
class Menu {
public:
    /**
     * @brief Gets or creates the menu section for the given plugin
     *
     * @param plugin The plugin requesting a menu section
     * @return The section the plugin should add its UI to
     */
    gui::Box::Ptr getSectionForPlugin(const Plugin& plugin);

    /**
     * @brief Destroys and removes the UI section for the given plugin
     *
     * @param plugin The plugin to remove the UI for
     */
    void removePluginSection(const Plugin& plugin);

private:
    engine::Engine&                                  engine;
    gui::GUI::Ptr                                    gui;
    std::unordered_map<const Plugin*, gui::Box::Ptr> pluginSections;

    Menu(engine::Engine& engine);
    void init();
    void cleanup();
    void setVisible(bool visible);
    void update(float dt);
    bool processEvent(const sf::Event& event);

    friend class Debug;
};

} // namespace debug
} // namespace bl

#endif
