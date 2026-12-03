#ifndef BLIB_OBJECTS_3D_MODELSTATIC_HPP
#define BLIB_OBJECTS_3D_MODELSTATIC_HPP

#include <BLIB/Assets/Builtin/ModelPayload.hpp>
#include <BLIB/Assets/TypedRef.hpp>
#include <BLIB/Components/Mesh.hpp>
#include <BLIB/Models.hpp>
#include <BLIB/Objects/3D/DrawableObject3D.hpp>
#include <BLIB/Objects/Components/Physics3D.hpp>
#include <BLIB/Objects/Components/Physics3DCharacter.hpp>
#include <BLIB/Render/Config/MaterialPipelineIds.hpp>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>

namespace bl
{
namespace obj
{
namespace o3d
{
/**
 * @brief Drawable for static models with no skinning or animation
 *
 * @ingroup Objects
 */
class ModelStatic
: public DrawableObject3D<com::BasicMesh>
, public bcom::Physics3D
, public bcom::Physics3DCharacter {
public:
    /**
     * @brief Does nothing
     */
    ModelStatic();

    /**
     * @brief Creates the basic model from the given file
     *
     * @param world The world to create the model in
     * @param file The file to load the model from
     * @param materialPipelineId The material pipeline to render with
     * @return True if the model was able to loaded and created, false on error
     */
    bool create(
        engine::World&     world,
        const std::string& file,
        std::uint32_t      materialPipelineId = rc::cfg::MaterialPipelineIds::Mesh3DMaterial
    );

    /**
     * @brief Creates the basic model from the given source model
     *
     * @param world The world to create the model in
     * @param model The model to render
     * @param materialPipelineId The material pipeline to render with
     * @return True if the model was able to created, false on error
     */
    bool create(
        engine::World&                  world,
        as::TypedRef<asi::ModelPayload> model,
        std::uint32_t                   materialPipelineId = rc::cfg::MaterialPipelineIds::Mesh3DMaterial
    );

protected:
    /**
     * @brief Creates a capsule the covers the model
     *
     * @param material The physics material to use for the shape
     */
    virtual JPH::Ref<JPH::Shape> createPhysicsShape(JPH::Ref<JPH::PhysicsMaterial> material) override;

private:
    using Tx = ecs::Transaction<
        ecs::tx::EntityWrite,
        ecs::tx::ComponentRead<>,
        ecs::tx::ComponentWrite<com::Transform3D, com::BasicMesh, com::MaterialInstance>>;

    struct EntityNode {
        ecs::Entity     entity;
        com::BasicMesh* mesh;
    };

    ecs::Registry*            ecs;
    std::vector<EntityNode>   drawableEntities;
    JPH::CapsuleShapeSettings physicsShapeSettings;

    com::BasicMesh* createComponents(
        engine::World&                         world,
        Tx&                                    tx,
        ecs::Entity                            entity,
        std::uint32_t                          materialPipelineId,
        const as::TypedRef<asi::ModelPayload>& model,
        const mdl::Mesh&                       src,
        const glm::mat4&                       transform
    );
    void createChild(
        engine::World&                         world,
        Tx&                                    tx,
        ecs::Entity                            parent,
        std::uint32_t                          materialPipelineId,
        const as::TypedRef<asi::ModelPayload>& model,
        const mdl::Mesh&                       src
    );
    void processNode(
        engine::World&                         world,
        Tx&                                    tx,
        ecs::Entity                            parent,
        std::uint32_t                          materialPipelineId,
        const as::TypedRef<asi::ModelPayload>& model,
        const mdl::Node&                       node
    );

    virtual void onAdd(rc::Scene* scene, rc::UpdateSpeed updateFreq) override;
    virtual void onRemove() override;
};

} // namespace o3d
} // namespace obj
} // namespace bl

#endif
