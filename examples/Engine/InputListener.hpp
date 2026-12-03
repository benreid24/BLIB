#ifndef INPUTLISTENER_HPP
#define INPUTLISTENER_HPP

#include <BLIB/Input/Listener.hpp>
#include <BLIB/Objects.hpp>
#include <BLIB/Render.hpp>

class InputListener : public bl::input::Listener {
public:
    InputListener();

    virtual ~InputListener() = default;

    void init(bl::engine::World& world);

    void addToScene(bl::rc::Scene* scene);

    bool shouldRebindExample();

    bool shouldRebindMovement();

private:
    bl::as::TypedRef<bl::asi::FontPayload> font;
    bl::obj::o2d::Text                     text;
    bool                                   rebindExample;
    bool                                   rebindMovement;

    virtual bool processControl(
        const bl::input::Actor&,
        unsigned int            activatedControl,
        bl::input::DispatchType eventType,
        bool                    eventTriggered
    ) override;
};

#endif
