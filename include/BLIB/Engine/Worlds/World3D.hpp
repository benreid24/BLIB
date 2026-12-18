#ifndef BLIB_ENGINE_WORLDS_WORLD3D_HPP
#define BLIB_ENGINE_WORLDS_WORLD3D_HPP

#include <Jolt/Jolt.h>

#include <BLIB/AI/NavmeshAgentGroupTable.hpp>
#include <BLIB/Engine/Worlds/BasicWorld.hpp>
#include <BLIB/Render/Scenes/Scene3D.hpp>
#include <BLIB/Systems/Jolt/ContactListener.hpp>
#include <Jolt/Physics/PhysicsSystem.h>
#include <optional>

namespace bl
{
namespace engine
{
/**
 * @brief World type for 3d worlds with physics and collisions
 *
 * @ingroup Engine
 */
class World3D : public BasicWorld<rc::scene::Scene3D> {
public:
    struct SpatialQueryResult {
        ecs::Entity entity;
        glm::vec3   hitPosition;
    };

    /**
     * @brief Creates the world
     *
     * @param owner The game engine instance
     */
    World3D(Engine& owner);

    /**
     * @brief Destroys the world
     */
    virtual ~World3D();

    /**
     * @brief Returns the Jolt physics system for this world
     */
    JPH::PhysicsSystem& getPhysicsSystem() { return physicsSystem; }

    /**
     * @brief Queues a physics body to be added to the simulation at the start of the next frame
     *
     * @param bodyId The body to add
     * @param activation The activation state of the body
     */
    void queueAddPhysicsBody(JPH::BodyID bodyId, JPH::EActivation activation);

    /**
     * @brief Queues a physics body to be removed from the simulation at the start of the next frame
     *
     * @param bodyId The body to remove
     */
    void queueRemovePhysicsBody(JPH::BodyID bodyId);

    /**
     * @brief Queues a physics body to be destroyed at the start of the next frame
     *
     * @param bodyId The body to destroy
     */
    void queueDestroyPhysicsBody(JPH::BodyID bodyId);

    /**
     * @brief Called by the physics system each frame
     */
    void drainPhysicsQueues();

    /**
     * @brief Returns the navmesh agent group table for this world. All modifications must be applied before creating
     *        any navmesh components within this world. Defaults to the global table
     */
    ai::nav::NavmeshAgentGroupTable& getNavmeshAgentGroupTable() { return navmeshGroupTable; }

    /**
     * @brief Returns the navmesh agent group table for this world
     */
    const ai::nav::NavmeshAgentGroupTable& getNavmeshAgentGroupTable() const { return navmeshGroupTable; }

    /**
     * @brief Casts a ray from the given origin, direction, for the given length and optional filter. Can only detect
     *        entities simulated by the physics system
     *
     * @param origin The position in world units the ray originates from
     * @param direction The direction of the ray, must be normalized
     * @param maxDistance The maximum distance to cast the ray
     * @param caster Optional entity to ignore when casting the ray, defaults to no entity
     * @param objectLayerBitmask The bitmask of object layers to detect, defaults to all layers
     * @return The result of the raycast if it hit an entity, std::nullopt otherwise
     */
    std::optional<SpatialQueryResult> rayCast(
        const glm::vec3& origin,
        const glm::vec3& direction,
        float            maxDistance,
        ecs::Entity      caster             = ecs::InvalidEntity,
        std::uint16_t    objectLayerBitmask = 0xFFFF
    );

private:
    JPH::PhysicsSystem              physicsSystem;
    sys::jolt::ContactListener      contactListener;
    ai::nav::NavmeshAgentGroupTable navmeshGroupTable;

    std::vector<JPH::BodyID> bodiesToAddAndActivate;
    std::vector<JPH::BodyID> bodiesToAddNoActivate;
    std::vector<JPH::BodyID> bodiesToRemove;
    std::vector<JPH::BodyID> bodiesToDestroy;
};

} // namespace engine
} // namespace bl

#endif
