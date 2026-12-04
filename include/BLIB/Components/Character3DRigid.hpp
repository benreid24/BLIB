#ifndef BLIB_COMPONENTS_CHARACTER3DRIGID_HPP
#define BLIB_COMPONENTS_CHARACTER3DRIGID_HPP

#include <BLIB/Components/Character3DInterface.hpp>

namespace bl
{

namespace com
{
class Transform3D;

/**
 * @brief Represents a controllable character with simulated physics. Built on top of JPH::Character
 *
 * @ingroup Components
 */
class Character3DRigid : public Character3DInterface {
public:
    using Settings = Character3DInterface::Settings;

    /**
     * @brief Creates the character component
     *
     * @param entity The entity to attach the component to
     * @param world The world the entity is in
     * @param shape The shape to use for the character
     * @param settings The settings for the character
     */
    Character3DRigid(
        ecs::Entity          entity,
        engine::World3D&     world,
        JPH::Ref<JPH::Shape> shape,
        const Settings&      settings = Settings()
    );

    /**
     * @brief Removes from the physics simulation
     */
    virtual ~Character3DRigid();

    /**
     * @brief Adds the character to the physics simulation
     *
     * @param activation Whether to activate the body immediately
     */
    virtual void addToSimulation(JPH::EActivation activation = JPH::EActivation::Activate) override;

    /**
     * @brief Removes the character from the physics simulation
     */
    virtual void removeFromSimulation() override;

    /**
     * @brief Sets the linear velocity of the character
     *
     * @param velocity The linear velocity to set
     */
    virtual void setLinearVelocity(const glm::vec3& velocity) override;

    /**
     * @brief Adds the velocity to the current linear velocity
     *
     * @param velocity The change in velocity to apply
     */
    virtual void addLinearVelocity(const glm::vec3& velocity) override;

    /**
     * @brief Returns the current linear velocity of the character
     */
    virtual glm::vec3 getLinearVelocity() const override;

    /**
     * @brief Applies an impulse to the character
     *
     * @param impulse The impulse to apply
     */
    virtual void addImpulse(const glm::vec3& impulse) override;

    /**
     * @brief Sets the position of the character
     *
     * @param position The position in world units
     */
    virtual void setPosition(const glm::vec3& position) override;

    /**
     * @brief Sets the rotation of the character
     *
     * @param rotation The rotation to set
     */
    virtual void setRotation(const glm::quat& rotation) override;

    /**
     * @brief Rotates the entity around the Y axis
     *
     * @param degrees The number of degrees to rotate the character by
     */
    virtual void rotateYaw(float degrees) override;

    /**
     * @brief Sets the velocity to be factor * forwardDir * settings.maxSpeed
     *
     * @param factor The factor to apply to the velocity
     */
    virtual void moveForward(float factor) override;

    /**
     * @brief Sets the velocity to be factor * rightDir * settings.maxSpeed
     *
     * @param factor The factor to apply to the velocity
     */
    virtual void moveRight(float factor) override;

    /**
     * @brief Sets the velocity to be factor * settings.maxSpeed
     *
     * @param factor The factor to apply to the velocity
     */
    virtual void moveUp(float factor) override;

    /**
     * @brief Applies an impulse in the up direction
     *
     * @param factor The factor to apply to the impulse
     */
    virtual void impulseUp(float factor) override;

    /**
     * @brief Sets the position and rotation of the character
     *
     * @param position The position in world units
     * @param rotation The rotation to set
     */
    virtual void setPositionAndRotation(
        const glm::vec3& position,
        const glm::quat& rotation = glm::quat(1.f, 0.f, 0.f, 0.f)
    ) override;

    /**
     * @brief Sets the shape of the character
     *
     * @param shape The physics shape
     * @param maxPenetrationDepth The maximum allowed penetration depth
     * @return True if the shape was set, false if the max penetration depth was not satisfied
     */
    virtual bool setShape(JPH::Ref<JPH::Shape> shape, float maxPenetrationDepth = MaxSeparationDistance) override;

private:
    Settings               settings;
    JPH::CharacterSettings jphSettings;
    JPH::Character         character;
    bool                   isAdded;

    void postUpdate();

    friend class sys::Physics3D;
};

} // namespace com
} // namespace bl

#endif
