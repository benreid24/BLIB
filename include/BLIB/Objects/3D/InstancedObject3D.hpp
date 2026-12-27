#ifndef BLIB_OBJECTS_3D_INSTANCEDOBJECT3D_HPP
#define BLIB_OBJECTS_3D_INSTANCEDOBJECT3D_HPP

#include <BLIB/Objects/3D/PhysicalObject3D.hpp>
#include <BLIB/Objects/Components/Color.hpp>
#include <BLIB/Objects/Components/InstanceGroup.hpp>
#include <BLIB/Objects/Object.hpp>

namespace bl
{
namespace obj
{
namespace o3d
{
/**
 * @brief Basic object which exists in the ECS, may have physics, and is rendered as an instance belonging to another
 *        object. Instantiations of this are rendered via instanced rendering. Physics shape, by default, is pulled from
 *        the physics component of the entity which owns the instance buffer
 *
 * @ingroup Objects
 */
class InstancedObject3D
: public virtual Object
, public virtual PhysicalObject3D
, public virtual bcom::Color {
public:
    /**
     * @brief Does nothing
     */
    InstancedObject3D();

    /**
     * @brief Destroys the underlying entity and removes it from the instance buffer unless the entity was set to be
     *        orphaned when this management object is destroyed
     */
    virtual ~InstancedObject3D() = default;

    /**
     * @brief Creates the instanced entity and requisite components. Care must be taken as this object will be
     *        invalidated if the underlying entity is detroyed when it's group is destroyed
     *
     * @param world The world to create the entity in
     * @param instanceGroupEntity The entity of the instance group to add this object to
     * @param behavior The dependency destruction behavior to use when the instance group is destroyed
     * @return True if the entity was created successfully, false otherwise
     */
    bool create(
        engine::World3D&                   world,
        ecs::Entity                        instanceGroupEntity,
        ecs::DependencyDestructionBehavior behavior = ecs::DependencyDestructionBehavior::DestroyDependent
    );

    /**
     * @brief Helper function to create the instanced object as part of another objects instance group. Care must be
     *        taken as this object will be invalidated if the underlying entity is detroyed when it's group is destroyed
     *
     * @tparam TInstanceBuffer The underlying type of instance object buffer. May be inferred usually
     * @param instanceGroup The object which owns the instance group this object should join
     * @param behavior The dependency destruction behavior to use when the instance group is destroyed
     * @return True if the entity was created successfully, false otherwise
     */
    template<typename TInstanceBuffer>
    bool create(
        bcom::InstanceGroup<TInstanceBuffer>& instanceGroup,
        ecs::DependencyDestructionBehavior    behavior = ecs::DependencyDestructionBehavior::DestroyDependent
    ) {
        auto world =
            instanceGroup.engine().template getWorldChecked<engine::World3D>(instanceGroup.entity().getWorldIndex());
        if (!world) {
            BL_LOG_ERROR << "Instance group is not in a 3D world, refusing to create instanced object";
            return false;
        }
        return create(*world, instanceGroup.entity(), behavior);
    }

private:
    ecs::Entity groupEntity;

    virtual JPH::Ref<JPH::Shape> createPhysicsShape(JPH::Ref<JPH::PhysicsMaterial> material) override;
};

} // namespace o3d
} // namespace obj
} // namespace bl

#endif
