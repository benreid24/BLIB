#ifndef BLIB_COMPONENTS_CHARACTER3DVIRTUAL_HPP
#define BLIB_COMPONENTS_CHARACTER3DVIRTUAL_HPP

#include <BLIB/Components/Character3DInterface.hpp>
#include <BLIB/ECS/Traits/AliasesBase.hpp>
#include <Jolt/Physics/Character/CharacterVirtual.h>

namespace bl
{
namespace sys
{
class Physics3D;
}

namespace com
{
class Character3DVirtual
: public Character3DInterface
, public ecs::trait::AliasesBase<Character3DInterface> {
public:
    struct Settings : public Character3DInterface::Settings {
        float              maxStrengthNewtons        = 100.f;
        glm::vec3          shapeOffset               = glm::vec3(0.f, 0.f, 0.f);
        JPH::EBackFaceMode backFaceMode              = JPH::EBackFaceMode::CollideWithBackFaces;
        float              predictiveContactDistance = 0.1f;
        float              collisionTolerance        = 1.0e-3f;
        float              characterPadding          = 0.02f;
        float              penetrationRecoverySpeed  = 1.f;
        std::size_t        updateAllocatorSize       = 2 * 1024 * 1024;

        glm::vec3 stickToFloorStepDown                 = glm::vec3(0.f, -0.5f, 0.f);
        glm::vec3 walkStairsStepUp                     = glm::vec3(0.f, 0.4f, 0.f);
        float     walkStairsMinStepForward             = 0.02f;
        float     walkStairsStepForwardTest            = 0.15f;
        float     walkStairsAngleForwardContactDegrees = 75.f;
        glm::vec3 walkStairsStepDownExtra              = glm::vec3(0.f, 0.f, 0.f);
    };

    /**
     * @brief Creates the 3d character
     *
     * @param entity The entity to attach the component to
     * @param world The world the entity is in
     * @param settings The settings to use for the character
     */
    Character3DVirtual(ecs::Entity entity, engine::World3D& world, const Settings& settings = Settings());

    /**
     * @brief Destroys the 3d character
     */
    virtual ~Character3DVirtual();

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
    Settings                                      settings;
    JPH::CharacterVirtualSettings                 joltSettings;
    JPH::CharacterVirtual::ExtendedUpdateSettings updateSettings;
    JPH::CharacterVirtual                         character;
    JPH::DefaultBroadPhaseLayerFilter             broadphaseFilter;
    JPH::DefaultObjectLayerFilter                 objectFilter;
    JPH::BodyFilter                               bodyFilter;
    JPH::ShapeFilter                              shapeFilter;
    JPH::TempAllocatorImpl                        tempAllocator;
    JPH::PhysicsSystem*                           system;
    JPH::Vec3                                     fallVelocity;
    bool                                          isAdded;

    virtual void update(float dt) override;

    friend class sys::Physics3D;
};

} // namespace com
} // namespace bl

#endif
