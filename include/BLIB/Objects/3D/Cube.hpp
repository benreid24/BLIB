#ifndef BLIB_OBJECTS_3D_CUBE_HPP
#define BLIB_OBJECTS_3D_CUBE_HPP

#include <BLIB/Components/Mesh.hpp>
#include <BLIB/Objects/3D/DrawableObject3D.hpp>
#include <BLIB/Objects/Components/Physics3D.hpp>
#include <BLIB/Objects/Components/Physics3DCharacter.hpp>
#include <BLIB/Render/Config/MaterialPipelineIds.hpp>
#include <BLIB/Render/Resources/MaterialPool.hpp>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>

namespace bl
{
namespace obj
{
namespace o3d
{
/**
 * @brief Basic drawable for 3d cubes
 *
 * @ingroup Objects
 */
class Cube
: public DrawableObject3D<com::BasicMesh>
, public bcom::Physics3D
, public bcom::Physics3DCharacter {
public:
    /**
     * @brief Does nothing
     */
    Cube();

    /**
     * @brief Creates the cube with a given size and material
     *
     * @param world The world to create the cube in
     * @param size The size of the edges of the cube in world coordinates
     * @param material The material to assign to the cube
     * @param materialPipelineId The id of the material pipeline to render with
     */
    Cube(
        engine::World&                  world,
        float                           size,
        const bl::rc::res::MaterialRef& material           = {},
        std::uint32_t                   materialPipelineId = rc::cfg::MaterialPipelineIds::Mesh3D
    );

    /**
     * @brief Creates the cube with a given size and material
     *
     * @param world The world to create the cube in
     * @param size The size of the edges of the cube in world coordinates
     * @param material The material to assign to the cube
     * @param materialPipelineId The id of the material pipeline to render with
     */
    void create(
        engine::World&                  world,
        float                           size,
        const bl::rc::res::MaterialRef& material           = {},
        std::uint32_t                   materialPipelineId = rc::cfg::MaterialPipelineIds::Mesh3D
    );

private:
    JPH::BoxShapeSettings physicsShapeSettings;

    virtual JPH::Ref<JPH::Shape> createPhysicsShape(JPH::Ref<JPH::PhysicsMaterial> material) override;
};

} // namespace o3d
} // namespace obj
} // namespace bl

#endif
