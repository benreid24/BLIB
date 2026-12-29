#include <BLIB/Objects/Components/Material.hpp>

#include <BLIB/Engine/Engine.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
Material::Material()
: materialInstance(nullptr) {}

void Material::createMaterialInstance(
    std::uint32_t               pipelineId,
    const rc::res::MaterialRef& material,
    std::uint32_t               specializations
) {
    if (!materialInstance) {
        auto& drawable   = *getDrawable();
        materialInstance = engine().ecs().emplaceComponent<com::MaterialInstance>(
            entity(),
            engine().renderer(),
            drawable,
            pipelineId,
            material,
            specializations
        );
    }
    else {
        materialInstance->setMaterial(material);
        materialInstance->setPipeline(pipelineId, specializations);
    }
}

void Material::createDefaultMaterialInstance() {
    if (!materialInstance) {
        auto& drawable = *getDrawable();
        materialInstance =
            engine().ecs().emplaceComponent<com::MaterialInstance>(entity(), engine().renderer(), drawable);
    }
}

void Material::createMaterialForInstancedRender(const rc::res::MaterialRef& material) {
    if (!materialInstance) {
        materialInstance = engine().ecs().emplaceComponent<com::MaterialInstance>(entity(), material);
    }
    else { materialInstance->setMaterial(material); }
}

} // namespace bcom
} // namespace obj
} // namespace bl
