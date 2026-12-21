#ifndef BLIB_DEBUG_DEBUG_HPP
#define BLIB_DEBUG_DEBUG_HPP

#include <BLIB/Debug/BuiltinPlugins.hpp>
#include <BLIB/Debug/Menu.hpp>
#include <BLIB/Debug/Plugin.hpp>
#include <BLIB/Debug/QuickDisplay.hpp>
#include <BLIB/Engine/Worlds/BasicWorld.hpp>
#include <BLIB/Input/MouseState.hpp>
#include <BLIB/Render/Overlays/Overlay.hpp>
#include <SFML/Window/Event.hpp>
#include <memory>
#include <type_traits>
#include <typeindex>
#include <unordered_map>
#include <vector>

namespace bl
{
/// Collection of debug utilities and plugins
namespace debug
{
/**
 * @brief Top level debug class. Owns the menu, command console, display, and all plugins
 *
 * @ingroup Debug
 */
class Debug {
public:
    using World = engine::BasicWorld<rc::Overlay>;

    /**
     * @brief Gets or creates the debug plugin of the given type
     *
     * @tparam T The type of debug plugin to retrieve
     * @return A reference to the debug plugin
     */
    template<typename T>
    T& getPlugin() {
        static_assert(std::is_base_of_v<Plugin, T>, "Debug plugin must derive from Plugin");

        auto it = plugins.find(std::type_index(typeid(T)));
        if (it == plugins.end()) {
            it = plugins.try_emplace(std::type_index(typeid(T)), std::make_unique<T>()).first;
            it->second->initInternal(*this);

            if (isInitialized) { initPlugin(*it->second); }
        }
        return *static_cast<T*>(it->second.get());
    }

    /**
     * @brief Gets or creates the debug plugin of the given type
     *
     * @tparam T The type of debug plugin to retrieve
     * @return A reference to the debug plugin
     */
    template<typename T>
    T& addPlugin() {
        return getPlugin<T>();
    }

    /**
     * @brief Returns the builtin plugins through a typed interface
     */
    BuiltinPlugins& getBuiltinPlugins() { return builtin; }

    /**
     * @brief Returns the debug display
     */
    QuickDisplay& getQuickDisplay() { return display; }

    /**
     * @brief Returns the debug menu
     */
    Menu& getMenu() { return menu; }

    /**
     * @brief Makes the debug system visible and active
     */
    void makeActive();

    /**
     * @brief Makes the debug system hidden and inactive
     */
    void makeInactive();

    /**
     * @brief Toggles whether the debug system is active
     */
    void toggleActive();

    /**
     * @brief Returns whether the debug system is visible and active
     */
    bool isActive() { return active; }

    /**
     * @brief Returns the observer that debug UI entities should be rendered in
     */
    rc::Observer& getObserver() { return *observer; }

    /**
     * @brief Returns the world that debug UI entities should be created in
     */
    engine::World& getWorld() { return *world; }

    /**
     * @brief Returns the world that debug UI entities should be created in
     */
    engine::World::Ref<World> getWorldRef() { return world; }

    /**
     * @brief Returns the overlay that debug UI entities are rendered in
     */
    rc::Overlay& getOverlay() { return world->typedScene(); }

private:
    engine::Engine&                                              engine;
    rc::Observer*                                                observer;
    cam::OverlayCamera*                                          camera;
    engine::World::Ref<World>                                    world;
    std::unordered_map<std::type_index, std::unique_ptr<Plugin>> plugins;
    QuickDisplay                                                 display;
    Menu                                                         menu;
    BuiltinPlugins                                               builtin;
    bool                                                         isInitialized;
    std::vector<Plugin*>                                         deferredInit;
    bool                                                         active;
    input::MouseState                                            mouseStateBeforeActive;

    Debug(engine::Engine& engine);
    void init();
    void cleanup();
    void preUpdate();
    void update(float dt);
    void initPlugin(Plugin& plugin);
    bool processEvent(const sf::Event& event);

    friend class engine::Engine;
    friend class Plugin;
};

} // namespace debug
} // namespace bl

#endif
