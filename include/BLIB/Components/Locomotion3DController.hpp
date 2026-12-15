#ifndef BLIB_COMPONENTS_LOCOMOTION3DCONTROLLER_HPP
#define BLIB_COMPONENTS_LOCOMOTION3DCONTROLLER_HPP

#include <BLIB/Components/Character3DInterface.hpp>
#include <glm/glm.hpp>

namespace bl
{
namespace com
{
/**
 * @brief Interface translation layer for controlling 3d characters
 *
 * @ingroup Components
 */
class Locomotion3DController {
public:
    /**
     * @brief Locomotion settings for the character being controlled
     */
    struct Settings {
        float movementSpeed = 10.f;
        float rotationSpeed = 90.f;

        /// Set to 0.f for instant acceleration
        float acceleration = 20.f;

        /// Set to 0.f for instant deceleration
        float deceleration = 20.f;

        float jumpHeight                  = 2.f;
        bool  requireContinuedInputToMove = true;
    };

    /**
     * @brief Creates the locomotion controller
     *
     * @param character The character to control
     * @param settings The locomotion settings
     */
    Locomotion3DController(Character3DInterface& character, const Settings& settings = Settings());

    /**
     * @brief Moves the character forward/backward. If replace is false then calls to move* all add and get normalized
     *
     * @param factor The speed factor to move at
     * @param replace Whether to replace the current frame control velocity or add to it
     */
    void moveForward(float factor, bool replace = false);

    /**
     * @brief Moves the character left/right. If replace is false then calls to move* all add and get normalized
     *
     * @param factor The speed factor to move at
     * @param replace Whether to replace the current frame control velocity or add to it
     */
    void moveRight(float factor, bool replace = false);

    /**
     * @brief Moves the character up/down. If replace is false then calls to move* all add and get normalized
     *
     * @param factor The speed factor to move at
     * @param replace Whether to replace the current frame control velocity or add to it
     */
    void moveUp(float factor, bool replace = false);

    /**
     * @brief Moves the character in the given direction. Always replaces the prior control velocity
     *
     * @param dir The direction to move in
     */
    void move(const glm::vec3& dir);

    /**
     * @brief Moves the character in the given direction. Always replaces the prior control velocity
     *
     * @param dir The direction to move in
     * @param factor The speed factor to move at
     */
    void move(const glm::vec3& dir, float factor);

    /**
     * @brief Moves the character in the given direction. Always replaces the prior control velocity
     *
     * @param dir The direction to move in, constrained to the world xz plane
     */
    void move(const glm::vec2& dir);

    /**
     * @brief Moves the character in the given direction. Always replaces the prior control velocity
     *
     * @param dir The direction to move in, constrained to the world xz plane
     * @param factor The speed factor to move at
     */
    void move(const glm::vec2& dir, float factor);

    /**
     * @brief Stops movement
     */
    void stop();

    /**
     * @brief Makes the character jump. The jump height is determined by the settings
     *
     * @param factor The multiplier on the jump height
     * @param mustBeOnGround Whether the character must be on the ground to jump
     */
    void jump(float factor = 1.f, bool mustBeOnGround = true);

    /**
     * @brief Rotates the character around the yaw axis
     *
     * @param factor The multiple of rotation speed to rotate the character at
     */
    void rotateYaw(float factor);

    /**
     * @brief Sets the yaw of the character to the given degrees
     *
     * @param degrees The yaw in degrees
     */
    void setYaw(float degrees);

    /**
     * @brief Returns the yaw of the character in degrees. Excludes local orientation yaw
     */
    float getYaw() const;

    /**
     * @brief Rotates the character around the pitch axis
     *
     * @param factor The multiple of rotation speed to rotate the character at
     */
    void rotatePitch(float factor);

    /**
     * @brief Sets the pitch of the character to the given degrees
     *
     * @param degrees The pitch in degrees
     */
    void setPitch(float degrees);

    /**
     * @brief Returns the pitch of the character in degrees
     */
    float getPitch() const;

    /**
     * @brief Rotates the character around the roll axis
     *
     * @param factor The multiple of rotation speed to rotate the character at
     */
    void rotateRoll(float factor);

    /**
     * @brief Sets the roll of the character to the given degrees
     *
     * @param degrees The roll in degrees
     */
    void setRoll(float degrees);

    /**
     * @brief Returns the roll of the character in degrees
     */
    float getRoll() const;

    /**
     * @brief Updates the locomotion controller. Called by the Physics3D system
     *
     * @param dt Elapsed simulation time in seconds
     */
    void update(float dt);

    /**
     * @brief Returns the position of the character in world units
     */
    glm::vec3 getPosition() const;

    /**
     * @brief Returns the forward direction of the character in world space. Excludes local orientation
     */
    glm::vec3 getForwardDir() const;

    /**
     * @brief Returns the locomotion settings for the character
     */
    const Character3DInterface::Settings& getCharacterSettings() const { return character.getSettings(); }

    /**
     * @brief Returns the locomotion settings for the controller
     */
    const Settings& getLocomotionSettings() const { return settings; }

    /**
     * @brief Returns the character being controlled
     */
    const Character3DInterface& getCharacter() const { return character; }

private:
    Settings              settings;
    Character3DInterface& character;
    glm::vec3             accumulatedMoveFactors;
    glm::vec3             desiredControlVelocity;
    glm::vec3             rotationFactors;
};

} // namespace com
} // namespace bl

#endif
