#ifndef BLIB_OBJECTS_COMPONENTS_MATERIAL_HPP
#define BLIB_OBJECTS_COMPONENTS_MATERIAL_HPP

#include <BLIB/Components/MaterialInstance.hpp>
#include <BLIB/ECS/EntityBacked.hpp>
#include <BLIB/Objects/Components/DrawableProvider.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
/**
 * @brief Base component class for objects that can have a material instance component
 *
 * @ingroup Objects
 */
class Material
: protected virtual ecs::EntityBacked
, protected virtual DrawableProvider {
public:
    /**
     * @brief Does nothing
     */
    Material();

    /**
     * @brief Creates or updates the material instance component on this object
     *
     * @param pipelineId The material pipeline id to use
     * @param material The material to use
     * @param pipelineSpecializations The pipeline specializations to use
     */
    void createMaterialInstance(
        std::uint32_t               pipelineId,
        const rc::res::MaterialRef& material                = rc::res::MaterialRef(),
        std::uint32_t               pipelineSpecializations = 0
    );

    /**
     * @brief Creates a default material instance for this object. Only call after create()
     */
    void createDefaultMaterialInstance();

    /**
     * @brief Creates a material instance component with a material only for instanced rendering
     *
     * @param material The material to use on this instanced object
     */
    void createMaterialForInstancedRender(const rc::res::MaterialRef& material = rc::res::MaterialRef());

    /**
     * @brief Returns the material instance for this entity. Only call after create()
     */
    com::MaterialInstance& material() { return *materialInstance; }

    /**
     * @brief Returns the material instance for this entity. Only call after create()
     */
    const com::MaterialInstance& material() const { return *materialInstance; }

    /**
     * @brief Returns whether or not this object has a material instance component
     */
    bool hasMaterial() const { return materialInstance != nullptr; }

private:
    com::MaterialInstance* materialInstance;
};

} // namespace bcom
} // namespace obj
} // namespace bl

#endif
