#ifndef BLIB_COMPONENTS_CHARACTER3DINTERFACE_HPP
#define BLIB_COMPONENTS_CHARACTER3DINTERFACE_HPP

#include <Jolt/Jolt.h>

#include <BLIB/Components/Orientation3D.hpp>
#include <BLIB/Components/Physics3D.hpp>
#include <BLIB/ECS/Entity.hpp>
#include <Jolt/Physics/Character/CharacterBase.h>
#include <glm/glm.hpp>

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
class Character3DInterface {
public:
    /// Default separation and penetration distance
    static constexpr float MaxSeparationDistance = 0.1f;

    /**
     * @brief Base settings for characters
     */
    struct Settings {
        JPH::Ref<JPH::Shape>   shape;
        Physics3D::ObjectLayer layer         = Physics3D::ObjectLayer::Dynamic;
        float                  mass          = 80.f;
        float                  friction      = 0.2f;
        float                  gravityFactor = 1.f;
        float                  maxSlopeAngle = 50.f;
        JPH::EAllowedDOFs      allowedDOFs =
            JPH::EAllowedDOFs::TranslationX | JPH::EAllowedDOFs::TranslationY | JPH::EAllowedDOFs::TranslationZ;
    };

    /**
     * @brief Destroys the 3d character
     */
    virtual ~Character3DInterface() = default;

    /**
     * @brief Adds the character to the physics simulation
     *
     * @param activation Whether to activate the body immediately
     */
    virtual void addToSimulation(JPH::EActivation activation = JPH::EActivation::Activate) = 0;

    /**
     * @brief Removes the character from the physics simulation
     */
    virtual void removeFromSimulation() = 0;

    /**
     * @brief Sets the control velocity of the character. Is consistent each frame until changed
     *
     * @param velocity The linear control velocity to set
     */
    void setControlVelocity(const glm::vec3& velocity);

    /**
     * @brief Adds the velocity to the current control velocity
     *
     * @param velocity The change in velocity to apply
     */
    void addControlVelocity(const glm::vec3& velocity);

    /**
     * @brief Sets the linear velocity to zero
     */
    void zeroControlVelocity();

    /**
     * @brief Returns the current control velocity of the character
     */
    const glm::vec3& getControlVelocity() const;

    /**
     * @brief Returns the current linear velocity of the character
     */
    virtual glm::vec3 getLinearVelocity() const = 0;

    /**
     * @brief Applies an impulse to the character
     *
     * @param impulse The impulse to apply
     */
    virtual void addImpulse(const glm::vec3& impulse) = 0;

    /**
     * @brief Sets the position of the character
     *
     * @param position The position in world units
     */
    virtual void setPosition(const glm::vec3& position) = 0;

    /**
     * @brief Sets the rotation of the character
     *
     * @param rotation The rotation to set
     */
    virtual void setRotation(const glm::quat& rotation) = 0;

    /**
     * @brief Rotates the entity around the Y axis
     *
     * @param degrees The number of degrees to rotate the character by
     */
    void rotateYaw(float degrees);

    /**
     * @brief Sets the velocity to be speed * forwardDir
     *
     * @param factor The linear speed in world units
     */
    void moveForward(float speed);

    /**
     * @brief Sets the velocity to be speed * rightDir
     *
     * @param speed The linear speed in world units
     */
    void moveRight(float speed);

    /**
     * @brief Sets the velocity to be speed * upDir
     *
     * @param speed The linear speed in world units
     */
    void moveUp(float speed);

    /**
     * @brief Sets the velocity to be speed * dir
     *
     * @param dir The direction to move in
     * @param speed The linear speed in world units
     */
    void moveDirection(const glm::vec3& dir, float speed);

    /**
     * @brief Sets the velocity to be speed * dir in local space
     *
     * @param dir The direction to move in
     * @param speed The linear speed in world units
     */
    void moveLocalDirection(const glm::vec3& dir, float speed);

    /**
     * @brief Applies an impulse in the up direction
     *
     * @param impulse The impulse in kg * m/s
     */
    void impulseUp(float impulse);

    /**
     * @brief Adds an impulse in the up direction such that the change in velocity is as given
     *
     * @param velocity The desired change in velocity in the up direction
     */
    void impulseVelocityUp(float velocity);

    /**
     * @brief Sets the position and rotation of the character
     *
     * @param position The position in world units
     * @param rotation The rotation to set
     */
    virtual void setPositionAndRotation(
        const glm::vec3& position,
        const glm::quat& rotation = glm::quat(1.f, 0.f, 0.f, 0.f)
    ) = 0;

    /**
     * @brief Sets the shape of the character
     *
     * @param shape The physics shape
     * @param maxPenetrationDepth The maximum allowed penetration depth
     * @return True if the shape was set, false if the max penetration depth was not satisfied
     */
    virtual bool setShape(JPH::Ref<JPH::Shape> shape, float maxPenetrationDepth = MaxSeparationDistance) = 0;

    /**
     * @brief Returns the local orientation of the character. Intended for use with pitch and yaw for camera/guns
     */
    Orientation3D& getLocalOrientation() { return localOrientation; }

    /**
     * @brief Returns the local orientation of the character. Intended for use with pitch and yaw for camera/guns
     */
    const Orientation3D& getLocalOrientation() const { return localOrientation; }

    /**
     * @brief Computes and returns the global orientation (transform global orientation * local orientation)
     */
    Orientation3D getGlobalOrientation() const;

    /**
     * @brief Computes and returns the global rotation of the character
     */
    glm::quat getGlobalRotation() const;

    /**
     * @brief Returns the transform component of the character
     */
    com::Transform3D& getTransform() { return *transform; }

    /**
     * @brief Returns the transform component of the character
     */
    const com::Transform3D& getTransform() const { return *transform; }

    /**
     * @brief Returns the entity this component is attached to
     */
    ecs::Entity getEntity() const { return entity; }

    /**
     * @brief Returns whether or not the character is on the ground
     */
    bool isOnGround() const;

    /**
     * @brief Returns the position of the contact point with the ground. If not on the ground then returns the
     *        character's position
     */
    glm::vec3 getGroundPosition() const;

    /**
     * @brief Adjusts the given normalized direction vector to point along the ground the character is on
     *
     * @param dir The normalized direction vector to adjust
     * @return The normalized direction along the ground (perpendicular to ground normal), or dir if not on the ground
     */
    glm::vec3 alongGround(const glm::vec3& dir) const;

    /**
     * @brief Returns the gravity vector for the character
     */
    glm::vec3 getGravity() const;

    /**
     * @brief Returns the settings for the character
     */
    const Settings& getSettings() const { return settingsBase; }

protected:
    Orientation3D localOrientation;

    /**
     * @brief Creates the 3d character
     *
     * @param entity The entity to attach the component to
     * @param world The world the entity is in
     * @param settings The settings to use for the character
     * @param characterBase The Jolt character base to use for the character
     */
    Character3DInterface(
        ecs::Entity         entity,
        engine::World3D&    world,
        Settings&           settings,
        JPH::CharacterBase& characterBase
    );

    /**
     * @brief Called once per tick by the physics system
     *
     * @param dt Elapsed simulation time in seconds
     */
    virtual void update(float dt) = 0;

    /**
     * @brief Returns the velocity the character should move at excluding gravity
     */
    glm::vec3 getNonGravityVelocity() const;

    /**
     * @brief Computes the velocity diff to apply given the current velocity, the control velocity, and gravity
     *
     * @param dt Elapsed simulation time in seconds
     * @return The velocity diff to apply to the character
     */
    glm::vec3 computeVelocityDiff(float dt);

private:
    ecs::Entity         entity;
    com::Transform3D*   transform;
    Settings&           settingsBase;
    JPH::CharacterBase& characterBase;
    glm::vec3           controlVelocity;
    JPH::PhysicsSystem* physics; // set by Physics3D

    friend class sys::Physics3D;
};

} // namespace com
} // namespace bl

#endif
