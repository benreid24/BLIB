#ifndef BLIB_INPUT_ACTOR_HPP
#define BLIB_INPUT_ACTOR_HPP

#include <BLIB/Input/Control.hpp>
#include <BLIB/Input/InputConfiguration.hpp>
#include <BLIB/Input/Listener.hpp>
#include <BLIB/Util/NonCopyable.hpp>
#include <glm/glm.hpp>
#include <stack>
#include <vector>

namespace bl
{
namespace input
{
class InputSystem;

/**
 * @brief Represents a single actor (player) that can give input. Listeners subscribe to a single
 *        actor for their input. Each actor has it's own control set and scheme
 *
 * @ingroup Input
 *
 */
class Actor : private util::NonCopyable {
public:
    /**
     * @brief Destroy the Actor object
     *
     */
    ~Actor();

    /**
     * @brief Sets which joystick this actor will receive input from. If this is not called then the
     *        Actor will listen to all joysticks
     *
     * @param joystickId The joystick index from SFML
     */
    void assignJoystick(unsigned int joystickId);

    /**
     * @brief Returns a reference to the given trigger control
     *
     * @param controlIndex The trigger control to get. In range [0, controlCount)
     */
    Trigger& getKBMTriggerControl(unsigned int controlIndex);

    /**
     * @brief Returns a reference to the given movement up control for keyboard/mouse
     *
     * @param controlIndex The movement control to get. In range [0, controlCount)
     */
    Trigger& getKBMMovementUpControl(unsigned int controlIndex);

    /**
     * @brief Returns a reference to the given movement right control for keyboard/mouse
     *
     * @param controlIndex The movement control to get. In range [0, controlCount)
     */
    Trigger& getKBMMovementRightControl(unsigned int controlIndex);

    /**
     * @brief Returns a reference to the given movement left control for keyboard/mouse
     *
     * @param controlIndex The movement control to get. In range [0, controlCount)
     */
    Trigger& getKBMMovementLeftControl(unsigned int controlIndex);

    /**
     * @brief Returns a reference to the given movement down control for keyboard/mouse
     *
     * @param controlIndex The movement control to get. In range [0, controlCount)
     */
    Trigger& getKBMMovementDownControl(unsigned int controlIndex);

    /**
     * @brief Returns a reference to the given trigger control
     *
     * @param controlIndex The trigger control to get. In range [0, controlCount)
     */
    const Trigger& getKBMTriggerControl(unsigned int controlIndex) const;

    /**
     * @brief Returns a reference to the given movement up control for keyboard/mouse
     *
     * @param controlIndex The movement control to get. In range [0, controlCount)
     */
    const Trigger& getKBMMovementUpControl(unsigned int controlIndex) const;

    /**
     * @brief Returns a reference to the given movement right control for keyboard/mouse
     *
     * @param controlIndex The movement control to get. In range [0, controlCount)
     */
    const Trigger& getKBMMovementRightControl(unsigned int controlIndex) const;

    /**
     * @brief Returns a reference to the given movement left control for keyboard/mouse
     *
     * @param controlIndex The movement control to get. In range [0, controlCount)
     */
    const Trigger& getKBMMovementLeftControl(unsigned int controlIndex) const;

    /**
     * @brief Returns a reference to the given movement down control for keyboard/mouse
     *
     * @param controlIndex The movement control to get. In range [0, controlCount)
     */
    const Trigger& getKBMMovementDownControl(unsigned int controlIndex) const;

    /**
     * @brief Returns a reference to the given trigger control
     *
     * @param controlIndex The trigger control to get. In range [0, controlCount)
     */
    Trigger& getJoystickTriggerControl(unsigned int controlIndex);

    /**
     * @brief Returns a reference to the given movement control
     *
     * @param controlIndex The movement control to get. In range [0, controlCount)
     */
    Joystick& getJoystickMovementControl(unsigned int controlIndex);

    /**
     * @brief Returns a reference to the given directional control
     *
     * @param controlIndex The directional control to get. In range [0, controlCount)
     */
    Joystick& getJoystickDirectionalControl(unsigned int controlIndex);

    /**
     * @brief Returns a reference to the given trigger control
     *
     * @param controlIndex The trigger control to get. In range [0, controlCount)
     */
    const Trigger& getJoystickTriggerControl(unsigned int controlIndex) const;

    /**
     * @brief Returns a reference to the given movement control
     *
     * @param controlIndex The movement control to get. In range [0, controlCount)
     */
    const Joystick& getJoystickMovementControl(unsigned int controlIndex) const;

    /**
     * @brief Returns a reference to the given directional control
     *
     * @param controlIndex The directional control to get. In range [0, controlCount)
     */
    const Joystick& getJoystickDirectionalControl(unsigned int controlIndex) const;

    /**
     * @brief Returns whether or not the given control is active. Works only for trigger controls
     *
     * @param controlIndex The control to get. In range [0, controlCount)
     * @return True if the control is active, false if inactive
     */
    bool controlActive(unsigned int controlIndex) const;

    /**
     * @brief Reads the given directional or movement control
     *
     * @param controlIndex The control to get. In range [0, controlCount)
     * @return The control value. Directional controls will be normalized
     */
    glm::vec2 readControl(unsigned int controlIndex) const;

    /**
     * @brief Returns whether or not this actor is using a joystick (last valid input was joystick)
     *
     * @return True if last input was controller, false otherwise
     */
    bool joystickMode() const;

    /**
     * @brief Adds a new input listener
     *
     * @param listener The listener to make active
     */
    void addListener(input::Listener& listener);

    /**
     * @brief Removes the given listener. Does not have to be the active listener
     *
     * @param listener The input listener to remove
     */
    void removeListener(input::Listener& listener);

    /**
     * @brief Replaces the old listener with the new, keeping it at the same position in the queue
     *
     * @param oldListener The listener to replace
     * @param newListener The listener to take its place
     */
    void replaceListener(input::Listener& oldListener, input::Listener& newListener);

    /**
     * @brief Saves this control config to the engine configuration store
     *
     * @param prefix The prefix to use for keys used to save the config
     */
    void saveToConfig(const std::string& prefix) const;

    /**
     * @brief Loads this control config from the engine configuration store
     *
     * @param prefix The prefix to use for keys to laod from the config
     */
    void loadFromConfig(const std::string& prefix);

private:
    InputSystem&           owner;
    unsigned int           joystick;
    std::vector<Control>   kbmControls;
    std::vector<Control>   joystickControls;
    std::vector<Control>*  activeControls;
    std::vector<Listener*> listeners;

    void dispatch(unsigned int ctrl, DispatchType dtype, bool onEvent);

    // meant to be called by InputSystem
    Actor(InputSystem& owner, const InputConfiguration& schema);
    void process(const sf::Event& event);
    void update();
    void resetControls(const InputConfiguration& schema);

    friend class InputSystem;
};

} // namespace input
} // namespace bl

#endif
