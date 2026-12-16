#ifndef BLIB_DEBUG_CONTEXT_HPP
#define BLIB_DEBUG_CONTEXT_HPP

#include <BLIB/Interfaces/GUI.hpp>

namespace bl
{
namespace engine
{
class Engine;
}

namespace debug
{
class PluginSetupContext {
public:
    PluginSetupContext(engine::Engine& engine);

    engine::Engine& getEngine() { return engine; }

    void requestMenu();

    bool wasMenuRequested() const { return menuRequested; }

    // TODO - methods to register commands

private:
    engine::Engine& engine;
    bool            menuRequested;
};

class PluginMenuContext {
public:
    //

private:
    //
};

} // namespace debug
} // namespace bl

#endif
