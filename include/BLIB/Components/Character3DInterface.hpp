#ifndef BLIB_COMPONENTS_CHARACTER3DINTERFACE_HPP
#define BLIB_COMPONENTS_CHARACTER3DINTERFACE_HPP

#include <Jolt/Jolt.h>

#include <BLIB/Components/Orientation3D.hpp>
#include <BLIB/Components/Physics3D.hpp>
#include <BLIB/ECS/Entity.hpp>
#include <Jolt/Physics/Character/Character.h>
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
     * @brief Creates the 3d character
     *
     * @param entity The entity to attach the component to
     * @param world The world the entity is in
     */
    Character3DInterface(ecs::Entity entity, engine::World3D& world);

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
     * @brief Sets the linear velocity of the character
     *
     * @param velocity The linear velocity to set
     */
    virtual void setLinearVelocity(const glm::vec3& velocity) = 0;

    /**
     * @brief Adds the velocity to the current linear velocity
     *
     * @param velocity The change in velocity to apply
     */
    virtual void addLinearVelocity(const glm::vec3& velocity) = 0;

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
    virtual void rotateYaw(float degrees) = 0;

    /**
     * @brief Sets the velocity to be factor * forwardDir * settings.maxSpeed
     *
     * @param factor The factor to apply to the velocity
     */
    virtual void moveForward(float factor) = 0;

    /**
     * @brief Sets the velocity to be factor * rightDir * settings.maxSpeed
     *
     * @param factor The factor to apply to the velocity
     */
    virtual void moveRight(float factor) = 0;

    /**
     * @brief Sets the velocity to be factor * settings.maxSpeed
     *
     * @param factor The factor to apply to the velocity
     */
    virtual void moveUp(float factor) = 0;

    /**
     * @brief Applies an impulse in the up direction
     *
     * @param factor The factor to apply to the impulse
     */
    virtual void impulseUp(float factor) = 0;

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

protected:
    Orientation3D localOrientation;

private:
    ecs::Entity       entity;
    com::Transform3D* transform;
};

} // namespace com
} // namespace bl

#endif
