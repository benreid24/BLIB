#ifndef BLIB_DEBUG_DEBUG_HPP
#define BLIB_DEBUG_DEBUG_HPP

#include <BLIB/Debug/BuiltinPlugins.hpp>
#include <BLIB/Debug/Menu.hpp>
#include <BLIB/Debug/Plugin.hpp>
#include <BLIB/Debug/QuickDisplay.hpp>
#include <memory>
#include <typeindex>
#include <unordered_map>
#include <vector>

namespace bl
{
/// Collection of debug utilities and plugins
namespace debug
{
class Debug {
public:
    template<typename T>
    T& getPlugin() {
        auto it = plugins.find(std::type_index(typeid(T)));
        if (it == plugins.end()) {
            it = plugins.try_emplace(std::type_index(typeid(T)), std::make_unique<T>()).first;
            it->second->initInternal(*this);

            PluginSetupContext context{engine};
            it->second->setup(context);
            if (context.wasMenuRequested()) { menuRequested.push_back(it->second.get()); }
        }
        return *static_cast<T*>(it->second.get());
    }

    template<typename T>
    T& addPlugin() {
        return getPlugin<T>();
    }

    BuiltinPlugins& getBuiltinPlugins() { return builtin; }

    QuickDisplay& getQuickDisplay() { return display; }

    Menu& getMenu() { return menu; }

private:
    engine::Engine&                                              engine;
    std::unordered_map<std::type_index, std::unique_ptr<Plugin>> plugins;
    QuickDisplay                                                 display;
    Menu                                                         menu;
    BuiltinPlugins                                               builtin;
    std::vector<Plugin*>                                         menuRequested;

    Debug(engine::Engine& engine);

    friend class engine::Engine;
};

} // namespace debug
} // namespace bl

#endif
