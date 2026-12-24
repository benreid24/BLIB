#include <BLIB/Components/MaterialInstance.hpp>

#include <BLIB/Render/Renderer.hpp>

namespace bl
{
namespace com
{
MaterialInstance::MaterialInstance(rc::Renderer& renderer, rc::rcom::DrawableBase& drawComponent)
: renderer(renderer)
, drawable(drawComponent)
, pipeline(&renderer.materialPipelineCache().getPipeline(drawComponent.getDefaultMaterialPipelineId()))
, specializationId(0) {}

MaterialInstance::MaterialInstance(
    rc::Renderer&           renderer,
    rc::rcom::DrawableBase& drawComponent,
    std::uint32_t           materialPipelineId,
    std::uint32_t           specializations
)
: renderer(renderer)
, drawable(drawComponent)
, pipeline(&renderer.materialPipelineCache().getPipeline(materialPipelineId))
, specializationId(specializations) {}

MaterialInstance::MaterialInstance(
    rc::Renderer&              renderer,
    rc::rcom::DrawableBase&    drawComponent,
    rc::mat::MaterialPipeline* pipeline,
    std::uint32_t              specializations
)
: renderer(renderer)
, drawable(drawComponent)
, pipeline(pipeline)
, specializationId(specializations) {}

MaterialInstance::MaterialInstance(
    rc::Renderer&               renderer,
    rc::rcom::DrawableBase&     drawComponent,
    rc::mat::MaterialPipeline*  pipeline,
    const rc::res::MaterialRef& material,
    std::uint32_t               specializations
)
: renderer(renderer)
, drawable(drawComponent)
, pipeline(pipeline)
, material(material)
, specializationId(specializations) {}

MaterialInstance::MaterialInstance(
    rc::Renderer&               renderer,
    rc::rcom::DrawableBase&     drawComponent,
    std::uint32_t               materialPipelineId,
    const rc::res::MaterialRef& material,
    std::uint32_t               specializations
)
: renderer(renderer)
, drawable(drawComponent)
, pipeline(&renderer.materialPipelineCache().getPipeline(materialPipelineId))
, material(material)
, specializationId(specializations) {}

void MaterialInstance::setMaterial(const rc::res::MaterialRef& m) {
    material = m;
    onMaterialChange();
}

void MaterialInstance::setPipeline(rc::mat::MaterialPipeline* p, std::uint32_t specializations) {
    pipeline         = p;
    specializationId = specializations;
    onPipelineChange();
}

void MaterialInstance::setPipeline(std::uint32_t pipelineId, std::uint32_t specializations) {
    pipeline         = &renderer.materialPipelineCache().getPipeline(pipelineId);
    specializationId = specializations;
    onPipelineChange();
}

void MaterialInstance::setPipeline(rc::mat::MaterialPipelineSettings&& settings, std::uint32_t specializations) {
    pipeline         = &renderer.materialPipelineCache().getOrCreatePipeline(std::move(settings));
    specializationId = specializations;
    onPipelineChange();
}

void MaterialInstance::setPipelineSpecializations(std::uint32_t specializations) {
    specializationId = specializations;
    onPipelineChange();
}

MaterialInstance& MaterialInstance::operator=(const MaterialInstance& copy) {
    pipeline         = copy.pipeline;
    material         = copy.material;
    specializationId = copy.specializationId;
    onPipelineChange();
    onMaterialChange();
    return *this;
}

void MaterialInstance::onPipelineChange() { drawable.rebucket(); }

void MaterialInstance::onMaterialChange() { markDirty(); }

void MaterialInstance::refreshShaderPayload(rc::mat::MaterialId& d) { d = material.getId(); }

void MaterialInstance::refreshShaderPayload(std::uint32_t& tid) {
    if (material) { tid = material->getTexture().id(); }
}

} // namespace com
} // namespace bl
