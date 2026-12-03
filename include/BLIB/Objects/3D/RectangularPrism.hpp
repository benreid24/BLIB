#ifndef BLIB_OBJECTS_3D_RECTANGULARPRISM_HPP
#define BLIB_OBJECTS_3D_RECTANGULARPRISM_HPP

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
 * @brief Basic drawable for rectangular prisms
 *
 * @ingroup Objects
 */
class RectangularPrism
: public DrawableObject3D<com::BasicMesh>
, public bcom::Physics3D
, public bcom::Physics3DCharacter {
public:
    /**
     * @brief Does nothing
     */
    RectangularPrism();

    /**
     * @brief Creates the rectangular prism with a given size and material
     *
     * @param world The world to create the rectangular prism in
     * @param length The length of the rectangular prism in world coordinates
     * @param crossSection The width and height of the rectangular prism in world coordinates
     * @param material The material to assign to the rectangular prism
     * @param materialPipelineId The id of the material pipeline to render with
     */
    RectangularPrism(
        engine::World&                  world,
        float                           length,
        const glm::vec2&                crossSection,
        const bl::rc::res::MaterialRef& material           = {},
        std::uint32_t                   materialPipelineId = rc::cfg::MaterialPipelineIds::Mesh3D
    );

    /**
     * @brief Creates the cube with a given size and material
     *
     * @param world The world to create the cube in
     * @param length The length of the rectangular prism in world coordinates
     * @param crossSection The width and height of the rectangular prism in world coordinates
     * @param material The material to assign to the cube
     * @param materialPipelineId The id of the material pipeline to render with
     */
    void create(
        engine::World&                  world,
        float                           length,
        const glm::vec2&                crossSection,
        const bl::rc::res::MaterialRef& material           = {},
        std::uint32_t                   materialPipelineId = rc::cfg::MaterialPipelineIds::Mesh3D
    );

    /**
     * @brief Sets the color of the rectangular prism
     *
     * @param color The color to assign to all the vertices
     */
    void setColor(const rc::Color& color);

protected:
    /**
     * @brief Creates a box shape for the rectangular prism
     *
     * @param material The physics material to use for the shape
     */
    virtual JPH::Ref<JPH::Shape> createPhysicsShape(JPH::Ref<JPH::PhysicsMaterial> material) override;

private:
    JPH::BoxShapeSettings physicsShapeSettings;
};

} // namespace o3d
} // namespace obj
} // namespace bl

#endif
