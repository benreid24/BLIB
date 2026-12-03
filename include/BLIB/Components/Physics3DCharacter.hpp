#ifndef BLIB_COMPONENTS_PHYSICS3DCHARACTER_HPP
#define BLIB_COMPONENTS_PHYSICS3DCHARACTER_HPP

#include <Jolt/Jolt.h>

#include <BLIB/Components/Physics3D.hpp>
#include <BLIB/ECS/Entity.hpp>
#include <Jolt/Physics/Character/Character.h>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>

namespace bl
{
namespace engine
{
class World3D;
}
namespace sys
{
class Physics3D;
}

namespace com
{
class Transform3D;

/**
 * @brief Represents a controllable character with simulated physics. Built on top of JPH::Character
 *
 * @ingroup Components
 */
class Physics3DCharacter {
public:
    static constexpr float MaxSeparationDistance = 0.1f;

    /**
     * @brief Physics character settings
     */
    struct Settings {
        Physics3D::ObjectLayer layer         = Physics3D::ObjectLayer::Dynamic;
        float                  mass          = 80.f;
        float                  friction      = 1.f;
        float                  gravityFactor = 1.f;
        float                  maxSlopeAngle = 50.f;
        JPH::EAllowedDOFs      allowedDOFs =
            JPH::EAllowedDOFs::TranslationX | JPH::EAllowedDOFs::TranslationY | JPH::EAllowedDOFs::TranslationZ;
        float movementSpeed = 10.f;
    };

    /**
     * @brief Creates the character component
     *
     * @param entity The entity to attach the component to
     * @param world The world the entity is in
     * @param shape The shape to use for the character
     * @param settings The settings for the character
     */
    Physics3DCharacter(
        ecs::Entity          entity,
        engine::World3D&     world,
        JPH::Ref<JPH::Shape> shape,
        const Settings&      settings = Settings()
    );

    /**
     * @brief Removes from the physics simulation
     */
    ~Physics3DCharacter();

    /**
     * @brief Adds the character to the physics simulation
     *
     * @param activation Whether to activate the body immediately
     */
    void addToSimulation(JPH::EActivation activation = JPH::EActivation::Activate);

    /**
     * @brief Removes the character from the physics simulation
     */
    void removeFromSimulation();

    /**
     * @brief Sets the linear velocity of the character
     *
     * @param velocity The linear velocity to set
     */
    void setLinearVelocity(const glm::vec3& velocity);

    /**
     * @brief Adds the velocity to the current linear velocity
     *
     * @param velocity The change in velocity to apply
     */
    void addLinearVelocity(const glm::vec3& velocity);

    /**
     * @brief Returns the current linear velocity of the character
     */
    glm::vec3 getLinearVelocity() const;

    /**
     * @brief Applies an impulse to the character
     *
     * @param impulse The impulse to apply
     */
    void addImpulse(const glm::vec3& impulse);

    /**
     * @brief Sets the position of the character
     *
     * @param position The position in world units
     */
    void setPosition(const glm::vec3& position);

    /**
     * @brief Sets the rotation of the character
     *
     * @param rotation The rotation to set
     */
    void setRotation(const glm::quat& rotation);

    /**
     * @brief Rotates the entity around the Y axis
     *
     * @param degrees The number of degrees to rotate the character by
     */
    void rotateYaw(float degrees);

    /**
     * @brief Sets the velocity to be factor * forwardDir * settings.maxSpeed
     *
     * @param factor The factor to apply to the velocity
     */
    void moveForward(float factor);

    /**
     * @brief Sets the velocity to be factor * rightDir * settings.maxSpeed
     *
     * @param factor The factor to apply to the velocity
     */
    void moveRight(float factor);

    /**
     * @brief Sets the velocity to be factor * settings.maxSpeed
     *
     * @param factor The factor to apply to the velocity
     */
    void moveUp(float factor);

    /**
     * @brief Applies an impulse in the up direction
     *
     * @param factor The factor to apply to the impulse
     */
    void impulseUp(float factor);

    /**
     * @brief Sets the position and rotation of the character
     *
     * @param position The position in world units
     * @param rotation The rotation to set
     */
    void setPositionAndRotation(const glm::vec3& position, const glm::quat& rotation = glm::quat(1.f, 0.f, 0.f, 0.f));

    /**
     * @brief Sets the shape of the character
     *
     * @param shape The physics shape
     * @param maxPenetrationDepth The maximum allowed penetration depth
     * @return True if the shape was set, false if the max penetration depth was not satisfied
     */
    bool setShape(JPH::Ref<JPH::Shape> shape, float maxPenetrationDepth = MaxSeparationDistance);

private:
    Settings               settings;
    JPH::CharacterSettings jphSettings;
    com::Transform3D*      transform;
    JPH::Character         character;
    float                  maxSeparationDistance;
    bool                   isAdded;

    void postUpdate();

    friend class sys::Physics3D;
};

} // namespace com
} // namespace bl

#endif
