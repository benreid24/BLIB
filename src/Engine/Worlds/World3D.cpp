#include <BLIB/Engine/Worlds/World3D.hpp>

#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Systems/Jolt/Constants.hpp>
#include <BLIB/Systems/PathfindingSystem3D.hpp>
#include <BLIB/Systems/Physics3D.hpp>
#include <BLIB/Systems/SkeletalAnimationSystem.hpp>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/RayCast.h>

namespace bl
{
namespace engine
{
namespace
{
class ObjectLayerFilter : public JPH::ObjectLayerFilter {
public:
    ObjectLayerFilter(std::uint16_t mask)
    : mask(mask) {}

    virtual bool ShouldCollide(JPH::ObjectLayer layer) const override { return (mask & (1 << layer)) != 0; }

private:
    std::uint16_t mask;
};

class BodyFilter : public JPH::BodyFilter {
public:
    BodyFilter(ecs::Entity ignore, JPH::BodyInterface& bodyInterface)
    : ignore(ignore)
    , bodyInterface(bodyInterface) {}

    virtual bool ShouldCollide(const JPH::BodyID& bodyId) const override {
        return bodyInterface.GetUserData(bodyId) != ignore.id;
    }

private:
    ecs::Entity         ignore;
    JPH::BodyInterface& bodyInterface;
};

} // namespace

World3D::World3D(Engine& owner)
: BasicWorld(owner)
, navmeshGroupTable(ai::nav::NavmeshAgentGroupTable::getDefaultTable()) {
    auto& physics = owner.systems().registerSystemIfNotExists<sys::Physics3D>();
    owner.systems().registerSystemIfNotExists<sys::PathfindingSystem3D>();
    owner.systems().registerSystemIfNotExists<sys::SkeletalAnimationSystem>();
    owner.systems().registerSystemIfNotExists<sys::PathfindingSystem3D>();

    physicsSystem.Init(
        sys::jolt::Constants::MaxBodies,
        sys::jolt::Constants::MaxBodyMutexes,
        sys::jolt::Constants::MaxBodyPairs,
        sys::jolt::Constants::MaxContactConstraints,
        physics.getBroadphaseLayerInterface(),
        physics.getObjectLayerVsBroadphaseFilter(),
        physics.getObjectLayerPairFilter()
    );
    contactListener.init(physics.getSignalChannel(), physicsSystem.GetBodyInterfaceNoLock());
    physicsSystem.SetContactListener(&contactListener);
}

World3D::~World3D() {
    // need to delete here because Physics3D component references us
    destroyAllEntities();
    engine().ecs().flushDeletions();
}

void World3D::queueAddPhysicsBody(JPH::BodyID bodyId, JPH::EActivation activation) {
    if (activation == JPH::EActivation::Activate) { bodiesToAddAndActivate.push_back(bodyId); }
    else { bodiesToAddNoActivate.push_back(bodyId); }
}

void World3D::queueRemovePhysicsBody(JPH::BodyID bodyId) { bodiesToRemove.push_back(bodyId); }

void World3D::queueDestroyPhysicsBody(JPH::BodyID bodyId) { bodiesToDestroy.push_back(bodyId); }

void World3D::drainPhysicsQueues() {
    auto& body = physicsSystem.GetBodyInterface();

    if (!bodiesToRemove.empty()) {
        body.RemoveBodies(bodiesToRemove.data(), bodiesToRemove.size());
        bodiesToRemove.clear();
    }

    if (!bodiesToDestroy.empty()) {
        body.DestroyBodies(bodiesToDestroy.data(), bodiesToDestroy.size());
        bodiesToDestroy.clear();
    }

    if (!bodiesToAddAndActivate.empty()) {
        auto state = body.AddBodiesPrepare(bodiesToAddAndActivate.data(), bodiesToAddAndActivate.size());
        body.AddBodiesFinalize(
            bodiesToAddAndActivate.data(),
            bodiesToAddAndActivate.size(),
            state,
            JPH::EActivation::Activate
        );
        bodiesToAddAndActivate.clear();
    }

    if (!bodiesToAddNoActivate.empty()) {
        auto state = body.AddBodiesPrepare(bodiesToAddNoActivate.data(), bodiesToAddNoActivate.size());
        body.AddBodiesFinalize(
            bodiesToAddNoActivate.data(),
            bodiesToAddNoActivate.size(),
            state,
            JPH::EActivation::DontActivate
        );
        bodiesToAddNoActivate.clear();
    }
}

std::optional<World3D::SpatialQueryResult> World3D::rayCast(
    const glm::vec3& origin,
    const glm::vec3& direction,
    float            maxDistance,
    ecs::Entity      caster,
    std::uint16_t    objectLayerBitmask
) {
    JPH::RayCast ray;
    ray.mOrigin    = JPH::Vec3(origin.x, origin.y, origin.z);
    ray.mDirection = JPH::Vec3(direction.x, direction.y, direction.z) * maxDistance;

    JPH::RRayCast              raycast(ray);
    JPH::BroadPhaseLayerFilter broadphaseFilter;
    ObjectLayerFilter          objectLayerFilter(objectLayerBitmask);
    BodyFilter                 bodyFilter(caster, physicsSystem.GetBodyInterfaceNoLock());
    JPH::RayCastResult         result;

    if (
        !physicsSystem.GetNarrowPhaseQuery().CastRay(raycast, result, broadphaseFilter, objectLayerFilter, bodyFilter)
    ) {
        return std::nullopt;
    }

    return SpatialQueryResult{
        .entity      = ecs::Entity(physicsSystem.GetBodyInterfaceNoLock().GetUserData(result.mBodyID)),
        .hitPosition = origin + direction * result.mFraction * maxDistance,
    };
}

} // namespace engine
} // namespace bl
