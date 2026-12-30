#include <BLIB/Objects/3D/InstancedObject3D.hpp>

#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Engine/Worlds/World3D.hpp>
#include <BLIB/Objects/Components/InstanceGroup.hpp>

namespace bl
{
namespace obj
{
namespace o3d
{
InstancedObject3D::InstancedObject3D()
: groupEntity(ecs::InvalidEntity) {}

bool InstancedObject3D::create(
    engine::World3D&                   world,
    ecs::Entity                        groupEntity,
    ecs::DependencyDestructionBehavior behavior
) {
    if (exists()) {
        BL_LOG_ERROR << "Instanced object already exists, refusing to create again. Existing entity: " << entity();
        return false;
    }

    if (world.worldIndex() != groupEntity.getWorldIndex()) {
        BL_LOG_ERROR << "Instanced object cannot be created in a different world than the instance group entity";
        return false;
    }

    auto& bufferPool = world.engine().ecs().getAliasedComponents<com::RenderComponentBufferBase>();
    if (!bufferPool.get(groupEntity)) {
        BL_LOG_ERROR
            << "Cannot create instanced object because entity "
            << groupEntity
            << " does not have a render instance buffer component";
        return false;
    }

    Object::createEntityOnly(world);
    Transform3D::create(world.engine().ecs(), entity());
    Color::addColor(rc::Color(1.f, 1.f, 1.f, 1.f));
    Material::createMaterialForInstancedRender();
    this->groupEntity = groupEntity;
    world.engine().ecs().addDependency(groupEntity, entity(), behavior);
    bufferPool.forEach(groupEntity, [this](com::RenderComponentBufferBase& buffer) {
        buffer.addInstanceFromEntity(engine().ecs(), entity(), true);
    });

    return true;
}

JPH::Ref<JPH::Shape> InstancedObject3D::createPhysicsShape(JPH::Ref<JPH::PhysicsMaterial> material) {
    if (!exists()) {
        BL_LOG_CRITICAL << "Cannot create physics shape for instanced object that does not exist";
        return {};
    }

    if (groupEntity == ecs::InvalidEntity) {
        BL_LOG_CRITICAL
            << "Cannot automatically create physics shape for instanced object without a group: "
            << entity();
        return {};
    }

    com::Physics3D* groupPhysics = engine().ecs().getComponent<com::Physics3D>(groupEntity);
    if (!groupPhysics) {
        BL_LOG_CRITICAL
            << "Cannot automatically create physics shape for instanced object because group entity "
            << groupEntity
            << " does not have a Physics3D component";
        return {};
    }

    if (material.GetPtr() != nullptr) {
        BL_LOG_WARN
            << "Instanced object automatic physics shape creation ignores the requested physics material. Instance: "
            << entity()
            << ", Group: "
            << groupEntity;
    }

    return groupPhysics->getShape();
}

bool InstancedObject3D::create(bcom::InstanceGroup& instanceGroup, ecs::DependencyDestructionBehavior behavior) {
    auto world = engine().getWorldChecked<engine::World3D>(instanceGroup.entity().getWorldIndex());
    if (!world) {
        BL_LOG_ERROR << "Instance group is not in a 3D world, refusing to create instanced object";
        return false;
    }
    return create(*world, instanceGroup.entity(), behavior);
}

} // namespace o3d
} // namespace obj
} // namespace bl
