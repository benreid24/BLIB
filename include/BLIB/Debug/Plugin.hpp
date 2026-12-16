#ifndef BLIB_DEBUG_PLUGIN_HPP
#define BLIB_DEBUG_PLUGIN_HPP

#include <BLIB/Debug/Context.hpp>
#include <string_view>

namespace bl
{
namespace engine
{
class Engine;
}

namespace debug
{
class Debug;
class QuickDisplay;

class Plugin {
public:
    Plugin(std::string_view name);

    virtual ~Plugin() = default;

    std::string_view getName() const { return name; }

protected:
    virtual void setup(PluginSetupContext& context) = 0;

    virtual void setupMenu(PluginMenuContext& context) = 0;

    virtual void update(float dt) = 0;

    engine::Engine& getEngine() { return *engine; }

    Debug& getDebug() { return *owner; }

    QuickDisplay& getQuickDisplay() { return *display; }

private:
    const std::string_view name;
    engine::Engine*        engine;
    Debug*                 owner;
    QuickDisplay*          display;

    void initInternal(Debug& owner);

    friend class Debug;
};

} // namespace debug
} // namespace bl

#endif
