#include <BLIB/Render/Resources/PipelineCache.hpp>

#include <BLIB/Logging.hpp>
#include <BLIB/Render/Config/DescriptorFamily3D.hpp>
#include <BLIB/Render/Config/PipelineIds.hpp>
#include <BLIB/Render/Config/ShaderIds.hpp>
#include <BLIB/Render/Config/Specializations3D.hpp>
#include <BLIB/Render/Config/SpecializationsLightVolumes.hpp>
#include <BLIB/Render/Descriptors/Builtin/GlobalDataFactory.hpp>
#include <BLIB/Render/Descriptors/Builtin/InputAttachmentFactory.hpp>
#include <BLIB/Render/Descriptors/Builtin/Object2DFactory.hpp>
#include <BLIB/Render/Descriptors/Builtin/Object3DFactory.hpp>
#include <BLIB/Render/Descriptors/Builtin/Object3DSkinnedFactory.hpp>
#include <BLIB/Render/Descriptors/Builtin/SSAOFactory.hpp>
#include <BLIB/Render/Descriptors/Builtin/Scene2DFactory.hpp>
#include <BLIB/Render/Descriptors/Builtin/Scene3DFactory.hpp>
#include <BLIB/Render/Descriptors/Builtin/ShadowMapFactory.hpp>
#include <BLIB/Render/Descriptors/Builtin/SlideshowFactory.hpp>
#include <BLIB/Render/Primitives/SlideshowVertex.hpp>
#include <BLIB/Render/Primitives/Vertex3D.hpp>
#include <BLIB/Render/Primitives/Vertex3DSkinned.hpp>
#include <BLIB/Render/Renderer.hpp>

namespace bl
{
namespace rc
{
namespace res
{
PipelineCache::PipelineCache(Renderer& r)
: renderer(r)
, nextId(DynamicPipelineIdStart) {
    // TODO - leverage VkPipelineCache?
}

void PipelineCache::cleanup() { cache.clear(); }

vk::Pipeline& PipelineCache::createPipeline(std::uint32_t id, vk::PipelineParameters&& params) {
    const auto insertResult = cache.try_emplace(id, renderer, id, std::forward<vk::PipelineParameters>(params));
    if (!insertResult.second) { BL_LOG_WARN << "Pipeline with id " << id << " already exists"; }
    return insertResult.first->second;
}

vk::Pipeline& PipelineCache::getPipeline(std::uint32_t id) {
    auto it = cache.find(id);
    if (it == cache.end()) {
        BL_LOG_CRITICAL << "Failed to find pipeline with id: " << id;
        throw std::runtime_error("Failed to find pipeline");
    }
    return it->second;
}

bool PipelineCache::pipelineExists(std::uint32_t pid) const { return cache.find(pid) != cache.end(); }

vk::Pipeline& PipelineCache::getOrCreatePipeline(vk::PipelineParameters&& params) {
    for (auto& p : cache) {
        if (p.second.getCreationParameters() == params) { return p.second; }
    }

    std::uint32_t newId = nextId;
    while (pipelineExists(newId)) { ++newId; }
    nextId = newId + 1;
    return createPipeline(newId, std::forward<vk::PipelineParameters>(params));
}

void PipelineCache::createBuiltins() {
    VkPipelineDepthStencilStateCreateInfo depthStencilDepthEnabled{};
    depthStencilDepthEnabled.sType                 = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencilDepthEnabled.depthTestEnable       = VK_TRUE;
    depthStencilDepthEnabled.depthWriteEnable      = VK_TRUE;
    depthStencilDepthEnabled.depthCompareOp        = VK_COMPARE_OP_LESS_OR_EQUAL;
    depthStencilDepthEnabled.depthBoundsTestEnable = VK_FALSE;
    depthStencilDepthEnabled.minDepthBounds        = 0.0f; // Optional
    depthStencilDepthEnabled.maxDepthBounds        = 1.0f; // Optional
    depthStencilDepthEnabled.stencilTestEnable     = VK_FALSE;
    depthStencilDepthEnabled.front                 = {}; // Optional (Stencil)
    depthStencilDepthEnabled.back                  = {}; // Optional (Stencil)

    VkPipelineDepthStencilStateCreateInfo depthStencilDepthDisabled = depthStencilDepthEnabled;
    depthStencilDepthDisabled.depthTestEnable                       = VK_FALSE;
    depthStencilDepthDisabled.depthWriteEnable                      = VK_FALSE;

    VkPipelineDepthStencilStateCreateInfo depthStencilDepthWriteDisabled = depthStencilDepthEnabled;
    depthStencilDepthWriteDisabled.depthTestEnable                       = VK_TRUE;
    depthStencilDepthWriteDisabled.depthWriteEnable                      = VK_FALSE;

    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType                   = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable        = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode             = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth               = 1.0f;
    rasterizer.cullMode                = VK_CULL_MODE_NONE;
    rasterizer.frontFace               = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.depthBiasEnable         = VK_FALSE;
    rasterizer.depthBiasConstantFactor = 0.0f; // Optional
    rasterizer.depthBiasClamp          = 0.0f; // Optional
    rasterizer.depthBiasSlopeFactor    = 0.0f; // Optional

    VkPipelineRasterizationStateCreateInfo rasterizer3d = rasterizer;
    rasterizer3d.cullMode                               = VK_CULL_MODE_BACK_BIT;
    rasterizer3d.frontFace                              = VK_FRONT_FACE_COUNTER_CLOCKWISE;

    VkPipelineRasterizationStateCreateInfo skyboxRasterizer = rasterizer3d;
    skyboxRasterizer.cullMode                               = VK_CULL_MODE_FRONT_BIT;

    VkPipelineRasterizationStateCreateInfo rasterizerShadow = rasterizer3d;
    rasterizerShadow.cullMode                               = VK_CULL_MODE_FRONT_BIT;
    rasterizerShadow.depthBiasEnable                        = VK_TRUE;

    VkPipelineRasterizationStateCreateInfo outlineRasterizer = skyboxRasterizer;

    VkPipelineRasterizationStateCreateInfo lightVolumeRasterizer = skyboxRasterizer;

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////

    vk::PipelineSpecialization lightingDisabledSpecialization;
    lightingDisabledSpecialization.createShaderSpecializations(VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(std::uint32_t), 1)
        .setShaderSpecializationValue<std::uint32_t>(VK_SHADER_STAGE_FRAGMENT_BIT, 0, 0, 0);

    vk::PipelineSpecialization stencilWriteSpecialization;
    stencilWriteSpecialization.withSimpleStencilWrite(true, false);

    vk::PipelineSpecialization stencilTestSpecialization;
    stencilTestSpecialization.withSimpleStencilWrite(false, true);

    vk::PipelineSpecialization stencilWriteAndTestSpecialization;
    stencilWriteAndTestSpecialization.withSimpleStencilWrite(true, true);

    vk::PipelineSpecialization depthTestDisabledSpecialization;
    depthTestDisabledSpecialization.withDepthTest(false);

    vk::PipelineSpecialization depthWriteDisabledSpecialization;
    depthWriteDisabledSpecialization.withDepthWrite(false);

    vk::PipelineSpecialization primitivePointsSpecialization;
    primitivePointsSpecialization.withPrimitiveTopology(VK_PRIMITIVE_TOPOLOGY_POINT_LIST);

    vk::PipelineSpecialization primitiveLinesSpecialization;
    primitiveLinesSpecialization.withPrimitiveTopology(VK_PRIMITIVE_TOPOLOGY_LINE_LIST);

    vk::PipelineSpecialization wideLinesSpecialization;
    wideLinesSpecialization.withLineWidth(2.f);

    vk::PipelineSpecialization faceCullDisabledSpecialization;
    faceCullDisabledSpecialization.withCullMode(VK_CULL_MODE_NONE);

    vk::PipelineSpecialization polygonModePointsSpecialization;
    polygonModePointsSpecialization.withPolygonMode(VK_POLYGON_MODE_POINT);

    vk::PipelineSpecialization polygonModeLinesSpecialization;
    polygonModeLinesSpecialization.withPolygonMode(VK_POLYGON_MODE_LINE);

    createPipeline(
        cfg::PipelineIds::Mesh3D,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::MeshVertex, cfg::ShaderIds::MeshFragment)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(prim::Vertex3D::bindingDescription(), prim::Vertex3D::attributeDescriptions())
            .withRasterizer(rasterizer3d)
            .withDepthStencilState(&depthStencilDepthEnabled)
            .withDescriptorFamilies(2)
            .addDescriptorSet<dsi::GlobalDataFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Object3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::GlobalDataFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Object3DInstancedFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .withDeclareSpecializations(12)
            .withSpecialization(cfg::Specializations3D::LightingDisabled, lightingDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilWriteNoTest, stencilWriteSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilTestNoWrite, stencilTestSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilWriteAndTest, stencilWriteAndTestSpecialization)
            .withSpecialization(cfg::Specializations3D::DepthTestDisabled, depthTestDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::DepthWriteDisabled, depthWriteDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::PrimitivePoints, primitivePointsSpecialization)
            .withSpecialization(cfg::Specializations3D::PrimitiveLines, primitiveLinesSpecialization)
            .withSpecialization(cfg::Specializations3D::WideLines2, wideLinesSpecialization)
            .withSpecialization(cfg::Specializations3D::FaceCullingDisabled, faceCullDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::PolygonModePoints, polygonModePointsSpecialization)
            .withSpecialization(cfg::Specializations3D::PolygonModeLines, polygonModeLinesSpecialization)
            .build()
    );

    createPipeline(
        cfg::PipelineIds::DeferredMesh3D,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::MeshVertex, cfg::ShaderIds::MeshFragmentDeferred)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(prim::Vertex3D::bindingDescription(), prim::Vertex3D::attributeDescriptions())
            .withRasterizer(rasterizer3d)
            .withDepthStencilState(&depthStencilDepthEnabled)
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::Overwrite, 4)
            )
            .withDescriptorFamilies(2)
            .addDescriptorSet<dsi::GlobalDataFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Object3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::GlobalDataFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Object3DInstancedFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .withDeclareSpecializations(12)
            .withSpecialization(cfg::Specializations3D::LightingDisabled, lightingDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilWriteNoTest, stencilWriteSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilTestNoWrite, stencilTestSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilWriteAndTest, stencilWriteAndTestSpecialization)
            .withSpecialization(cfg::Specializations3D::DepthTestDisabled, depthTestDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::DepthWriteDisabled, depthWriteDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::PrimitivePoints, primitivePointsSpecialization)
            .withSpecialization(cfg::Specializations3D::PrimitiveLines, primitiveLinesSpecialization)
            .withSpecialization(cfg::Specializations3D::WideLines2, wideLinesSpecialization)
            .withSpecialization(cfg::Specializations3D::FaceCullingDisabled, faceCullDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::PolygonModePoints, polygonModePointsSpecialization)
            .withSpecialization(cfg::Specializations3D::PolygonModeLines, polygonModeLinesSpecialization)
            .build()
    );

    createPipeline(
        cfg::PipelineIds::Mesh3DMaterial,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::MeshVertexMaterial, cfg::ShaderIds::MeshFragmentMaterial)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(prim::Vertex3D::bindingDescription(), prim::Vertex3D::attributeDescriptions())
            .withRasterizer(rasterizer3d)
            .withDepthStencilState(&depthStencilDepthEnabled)
            .withDescriptorFamilies(2)
            .addDescriptorSet<dsi::GlobalDataFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Object3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::GlobalDataFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Object3DInstancedFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .withDeclareSpecializations(12)
            .withSpecialization(cfg::Specializations3D::LightingDisabled, lightingDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilWriteNoTest, stencilWriteSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilTestNoWrite, stencilTestSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilWriteAndTest, stencilWriteAndTestSpecialization)
            .withSpecialization(cfg::Specializations3D::DepthTestDisabled, depthTestDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::DepthWriteDisabled, depthWriteDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::PrimitivePoints, primitivePointsSpecialization)
            .withSpecialization(cfg::Specializations3D::PrimitiveLines, primitiveLinesSpecialization)
            .withSpecialization(cfg::Specializations3D::WideLines2, wideLinesSpecialization)
            .withSpecialization(cfg::Specializations3D::FaceCullingDisabled, faceCullDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::PolygonModePoints, polygonModePointsSpecialization)
            .withSpecialization(cfg::Specializations3D::PolygonModeLines, polygonModeLinesSpecialization)
            .build()
    );

    createPipeline(
        cfg::PipelineIds::DeferredMesh3DMaterial,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::MeshVertexMaterial, cfg::ShaderIds::MeshFragmentMaterialDeferred)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(prim::Vertex3D::bindingDescription(), prim::Vertex3D::attributeDescriptions())
            .withRasterizer(rasterizer3d)
            .withDepthStencilState(&depthStencilDepthEnabled)
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::Overwrite, 4)
            )
            .withDescriptorFamilies(2)
            .addDescriptorSet<dsi::GlobalDataFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Object3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::GlobalDataFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Object3DInstancedFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .withDeclareSpecializations(12)
            .withSpecialization(cfg::Specializations3D::LightingDisabled, lightingDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilWriteNoTest, stencilWriteSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilTestNoWrite, stencilTestSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilWriteAndTest, stencilWriteAndTestSpecialization)
            .withSpecialization(cfg::Specializations3D::DepthTestDisabled, depthTestDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::DepthWriteDisabled, depthWriteDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::PrimitivePoints, primitivePointsSpecialization)
            .withSpecialization(cfg::Specializations3D::PrimitiveLines, primitiveLinesSpecialization)
            .withSpecialization(cfg::Specializations3D::WideLines2, wideLinesSpecialization)
            .withSpecialization(cfg::Specializations3D::FaceCullingDisabled, faceCullDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::PolygonModePoints, polygonModePointsSpecialization)
            .withSpecialization(cfg::Specializations3D::PolygonModeLines, polygonModeLinesSpecialization)
            .build()
    );

    createPipeline(
        cfg::PipelineIds::Mesh3DSkinned,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::MeshVertexSkinned, cfg::ShaderIds::MeshFragmentSkinned)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(
                prim::Vertex3DSkinned::bindingDescription(),
                prim::Vertex3DSkinned::attributeDescriptions()
            )
            .withRasterizer(rasterizer3d)
            .withDepthStencilState(&depthStencilDepthEnabled)
            .withDescriptorFamilies(2)
            .addDescriptorSet<dsi::GlobalDataFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Object3DSkinnedFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::GlobalDataFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Object3DSkinnedInstancedFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .withDeclareSpecializations(12)
            .withSpecialization(cfg::Specializations3D::LightingDisabled, lightingDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilWriteNoTest, stencilWriteSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilTestNoWrite, stencilTestSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilWriteAndTest, stencilWriteAndTestSpecialization)
            .withSpecialization(cfg::Specializations3D::DepthTestDisabled, depthTestDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::DepthWriteDisabled, depthWriteDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::PrimitivePoints, primitivePointsSpecialization)
            .withSpecialization(cfg::Specializations3D::PrimitiveLines, primitiveLinesSpecialization)
            .withSpecialization(cfg::Specializations3D::WideLines2, wideLinesSpecialization)
            .withSpecialization(cfg::Specializations3D::FaceCullingDisabled, faceCullDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::PolygonModePoints, polygonModePointsSpecialization)
            .withSpecialization(cfg::Specializations3D::PolygonModeLines, polygonModeLinesSpecialization)
            .build()
    );

    createPipeline(
        cfg::PipelineIds::DeferredMesh3DSkinned,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::MeshVertexSkinned, cfg::ShaderIds::MeshFragmentSkinnedDeferred)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(
                prim::Vertex3DSkinned::bindingDescription(),
                prim::Vertex3DSkinned::attributeDescriptions()
            )
            .withRasterizer(rasterizer3d)
            .withDepthStencilState(&depthStencilDepthEnabled)
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::Overwrite, 4)
            )
            .withDescriptorFamilies(2)
            .addDescriptorSet<dsi::GlobalDataFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Object3DSkinnedFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::GlobalDataFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Object3DSkinnedInstancedFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .withDeclareSpecializations(12)
            .withSpecialization(cfg::Specializations3D::LightingDisabled, lightingDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilWriteNoTest, stencilWriteSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilTestNoWrite, stencilTestSpecialization)
            .withSpecialization(cfg::Specializations3D::StencilWriteAndTest, stencilWriteAndTestSpecialization)
            .withSpecialization(cfg::Specializations3D::DepthTestDisabled, depthTestDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::DepthWriteDisabled, depthWriteDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::PrimitivePoints, primitivePointsSpecialization)
            .withSpecialization(cfg::Specializations3D::PrimitiveLines, primitiveLinesSpecialization)
            .withSpecialization(cfg::Specializations3D::WideLines2, wideLinesSpecialization)
            .withSpecialization(cfg::Specializations3D::FaceCullingDisabled, faceCullDisabledSpecialization)
            .withSpecialization(cfg::Specializations3D::PolygonModePoints, polygonModePointsSpecialization)
            .withSpecialization(cfg::Specializations3D::PolygonModeLines, polygonModeLinesSpecialization)
            .build()
    );

    const std::uint32_t          sampleCount       = renderer.getSettings().getMSAASampleCountAsInt();
    constexpr VkShaderStageFlags vertexAndFragment = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    const vk::BlendParameters    blendAdd =
        vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::Add);
    createPipeline(
        cfg::PipelineIds::DeferredLightVolume,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::DeferredLightVolumeVertex, cfg::ShaderIds::DeferredLightVolumeFragment)
            .withResolveShader(cfg::ShaderIds::DeferredLightVolumeResolvedFragment, VK_SHADER_STAGE_FRAGMENT_BIT)
            .withSampleShader(cfg::ShaderIds::DeferredLightVolumeSampledFragment, VK_SHADER_STAGE_FRAGMENT_BIT)
            .withDoesOwnResolve(true)
            .withSampleShading(true, 1.f)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(
                prim::Vertex3D::bindingDescription(),
                prim::Vertex3D::attributeDescriptionsPositionsOnly()
            )
            .withRasterizer(lightVolumeRasterizer)
            .withDepthStencilState(&depthStencilDepthDisabled)
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::Add)
            )
            .withDeclareSpecializations(4)
            .withSpecialization(
                cfg::SpecializationsLightVolumes::SpotlightShadow,
                vk::PipelineSpecialization()
                    .createShaderSpecializations(vertexAndFragment, sizeof(std::uint32_t) * 2, 2)
                    .setShaderSpecializationValue<
                        std::uint32_t>(vertexAndFragment, 0, 0, cfg::SpecializationsLightVolumes::SpotlightShadow)
                    .setShaderSpecializationValue<
                        std::uint32_t>(vertexAndFragment, 1, sizeof(std::uint32_t), sampleCount)
                    .withBlendConfig(blendAdd)
            )
            .withSpecialization(
                cfg::SpecializationsLightVolumes::Spotlight,
                vk::PipelineSpecialization()
                    .createShaderSpecializations(vertexAndFragment, sizeof(std::uint32_t) * 2, 2)
                    .setShaderSpecializationValue<
                        std::uint32_t>(vertexAndFragment, 0, 0, cfg::SpecializationsLightVolumes::Spotlight)
                    .setShaderSpecializationValue<
                        std::uint32_t>(vertexAndFragment, 1, sizeof(std::uint32_t), sampleCount)
                    .withBlendConfig(blendAdd)
            )
            .withSpecialization(
                cfg::SpecializationsLightVolumes::PointlightShadow,
                vk::PipelineSpecialization()
                    .createShaderSpecializations(vertexAndFragment, sizeof(std::uint32_t) * 2, 2)
                    .setShaderSpecializationValue<
                        std::uint32_t>(vertexAndFragment, 0, 0, cfg::SpecializationsLightVolumes::PointlightShadow)
                    .setShaderSpecializationValue<
                        std::uint32_t>(vertexAndFragment, 1, sizeof(std::uint32_t), sampleCount)
                    .withBlendConfig(blendAdd)
            )
            .withSpecialization(
                cfg::SpecializationsLightVolumes::Pointlight,
                vk::PipelineSpecialization()
                    .createShaderSpecializations(vertexAndFragment, sizeof(std::uint32_t) * 2, 2)
                    .setShaderSpecializationValue<
                        std::uint32_t>(vertexAndFragment, 0, 0, cfg::SpecializationsLightVolumes::Pointlight)
                    .setShaderSpecializationValue<
                        std::uint32_t>(vertexAndFragment, 1, sizeof(std::uint32_t), sampleCount)
                    .withBlendConfig(blendAdd)
            )
            .withSpecialization(
                cfg::PipelineSpecializationId::Main,
                vk::PipelineSpecialization()
                    .createShaderSpecializations(vertexAndFragment, sizeof(std::uint32_t) * 2, 2)
                    .setShaderSpecializationValue<
                        std::uint32_t>(vertexAndFragment, 0, 0, cfg::SpecializationsLightVolumes::Sunlight)
                    .setShaderSpecializationValue<
                        std::uint32_t>(vertexAndFragment, 1, sizeof(std::uint32_t), sampleCount)
            )
            .withDynamicModifier(
                [](Renderer&                     renderer,
                   vk::PipelineParameters&       params,
                   const event::SettingsChanged& changeEvent) -> bool {
                    if (changeEvent.setting == event::SettingsChanged::AntiAliasing) {
                        const std::uint32_t sampleCount = renderer.getSettings().getMSAASampleCountAsInt();
                        params.visitSpecializations([sampleCount](vk::PipelineSpecialization& specialization) {
                            specialization.setShaderSpecializationValue<std::uint32_t>(
                                VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                                1,
                                sizeof(std::uint32_t),
                                sampleCount
                            );
                        });
                        return true;
                    }
                    return false;
                }
            )
            .addDescriptorSet<dsi::InputAttachmentFactory<4>>()
            .addDescriptorSet<dsi::Scene3DFactory>()
            .build()
    );

    createPipeline(
        cfg::PipelineIds::SSAOGen,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::FullscreenVertex, cfg::ShaderIds::SSAOGenFragment)
            .withResolveShader(cfg::ShaderIds::SSAOGenResolveFragment, VK_SHADER_STAGE_FRAGMENT_BIT)
            .withSampleShader(cfg::ShaderIds::SSAOGenSampledFragment, VK_SHADER_STAGE_FRAGMENT_BIT)
            .withDoesOwnResolve(true)
            .withSampleShading(true, 1.f)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(
                prim::Vertex3D::bindingDescription(),
                prim::Vertex3D::attributeDescriptionsPositionsOnly()
            )
            .withRasterizer(rasterizer)
            .withDepthStencilState(&depthStencilDepthDisabled)
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::Overwrite)
            )
            .withSpecialization(
                cfg::PipelineSpecializationId::Main,
                vk::PipelineSpecialization()
                    .createShaderSpecializations(vertexAndFragment, sizeof(std::int32_t), 1)
                    .setShaderSpecializationValue<std::int32_t>(vertexAndFragment, 0, 0, sampleCount)
            )
            .withDynamicModifier(
                [](Renderer&                     renderer,
                   vk::PipelineParameters&       params,
                   const event::SettingsChanged& changeEvent) -> bool {
                    if (changeEvent.setting == event::SettingsChanged::AntiAliasing) {
                        const std::uint32_t sampleCount = renderer.getSettings().getMSAASampleCountAsInt();
                        params.visitSpecializations([sampleCount](vk::PipelineSpecialization& specialization) {
                            specialization.setShaderSpecializationValue<std::int32_t>(
                                VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                                0,
                                0,
                                sampleCount
                            );
                        });
                        return true;
                    }
                    return false;
                }
            )
            .addDescriptorSet<dsi::InputAttachmentFactory<4>>()
            .addDescriptorSet<dsi::Scene3DFactory>()
            .addDescriptorSet<dsi::SSAOFactory>()
            .build()
    );

    createPipeline(
        cfg::PipelineIds::SSAOBlur,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::FullscreenVertex, cfg::ShaderIds::SSAOBlurFragment)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(
                prim::Vertex3D::bindingDescription(),
                prim::Vertex3D::attributeDescriptionsPositionsOnly()
            )
            .withRasterizer(rasterizer)
            .withDepthStencilState(&depthStencilDepthDisabled)
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::Overwrite)
            )
            .addDescriptorSet<dsi::InputAttachmentFactory<1>>()
            .build()
    );

    createPipeline(
        cfg::PipelineIds::Skybox,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::SkyboxVertex, cfg::ShaderIds::SkyboxFragment)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(prim::Vertex3D::bindingDescription(), prim::Vertex3D::attributeDescriptions())
            .withRasterizer(skyboxRasterizer)
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::Overwrite)
            )
            .withDepthStencilState(&depthStencilDepthEnabled)
            .addDescriptorSet<dsi::GlobalDataFactory>()
            .addDescriptorSet<dsi::Scene3DFactory>()
            .addDescriptorSet<dsi::Object3DFactory>()
            .build()
    );

    createPipeline(
        cfg::PipelineIds::Outline3D,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::Outline3DVertex, cfg::ShaderIds::Outline3DFragment)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(prim::Vertex3D::bindingDescription(), prim::Vertex3D::attributeDescriptions())
            .withRasterizer(outlineRasterizer)
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::Overwrite)
            )
            .withSimpleDepthStencil(true, true, true, false)
            .withDescriptorFamilies(2)
            .addPushConstantRange(
                cfg::DescriptorFamily3D::DefaultBindless,
                0,
                sizeof(float),
                VK_SHADER_STAGE_VERTEX_BIT
            )
            .addPushConstantRange(
                cfg::DescriptorFamily3D::DefaultBindless,
                16,
                sizeof(glm::vec4),
                VK_SHADER_STAGE_FRAGMENT_BIT
            )
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Object3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addPushConstantRange(
                cfg::DescriptorFamily3D::InstancedBindful,
                0,
                sizeof(float),
                VK_SHADER_STAGE_VERTEX_BIT
            )
            .addPushConstantRange(
                cfg::DescriptorFamily3D::InstancedBindful,
                16,
                sizeof(glm::vec4),
                VK_SHADER_STAGE_FRAGMENT_BIT
            )
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Object3DInstancedFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .build()
    );

    createPipeline(
        cfg::PipelineIds::Outline3DSkinned,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::Outline3DVertexSkinned, cfg::ShaderIds::Outline3DFragment)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(
                prim::Vertex3DSkinned::bindingDescription(),
                prim::Vertex3DSkinned::attributeDescriptions()
            )
            .withRasterizer(outlineRasterizer)
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::Overwrite)
            )
            .withSimpleDepthStencil(true, true, true, false)
            .withDescriptorFamilies(2)
            .addPushConstantRange(
                cfg::DescriptorFamily3D::DefaultBindless,
                0,
                sizeof(float),
                VK_SHADER_STAGE_VERTEX_BIT
            )
            .addPushConstantRange(
                cfg::DescriptorFamily3D::DefaultBindless,
                16,
                sizeof(glm::vec4),
                VK_SHADER_STAGE_FRAGMENT_BIT
            )
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Object3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addPushConstantRange(
                cfg::DescriptorFamily3D::InstancedBindful,
                0,
                sizeof(float),
                VK_SHADER_STAGE_VERTEX_BIT
            )
            .addPushConstantRange(
                cfg::DescriptorFamily3D::InstancedBindful,
                16,
                sizeof(glm::vec4),
                VK_SHADER_STAGE_FRAGMENT_BIT
            )
            .addDescriptorSet<dsi::Scene3DFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Object3DInstancedFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .build()
    );

    createPipeline(
        cfg::PipelineIds::ShadowMapRegular,
        vk::PipelineParameters()
            .withShader(cfg::ShaderIds::ShadowVertex, VK_SHADER_STAGE_VERTEX_BIT)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(
                prim::Vertex3D::bindingDescription(),
                prim::Vertex3D::attributeDescriptionsPositionsOnly()
            )
            .withRasterizer(rasterizerShadow)
            .addDynamicStates({VK_DYNAMIC_STATE_DEPTH_BIAS})
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::None)
            )
            .withDepthStencilState(&depthStencilDepthEnabled)
            .withDescriptorFamilies(2)
            .addDescriptorSet<dsi::ShadowMapFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Object3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::ShadowMapFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Object3DInstancedFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .build()
    );

    createPipeline(
        cfg::PipelineIds::ShadowMapSkinned,
        vk::PipelineParameters()
            .withShader(cfg::ShaderIds::ShadowVertexSkinned, VK_SHADER_STAGE_VERTEX_BIT)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(
                prim::Vertex3DSkinned::bindingDescription(),
                prim::Vertex3DSkinned::attributeDescriptions()
            )
            .withRasterizer(rasterizerShadow)
            .addDynamicStates({VK_DYNAMIC_STATE_DEPTH_BIAS})
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::None)
            )
            .withDepthStencilState(&depthStencilDepthEnabled)
            .withDescriptorFamilies(2)
            .addDescriptorSet<dsi::ShadowMapFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Object3DSkinnedFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::ShadowMapFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Object3DSkinnedInstancedFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .build()
    );

    createPipeline(
        cfg::PipelineIds::PointShadowMapRegular,
        vk::PipelineParameters()
            .withShader(cfg::ShaderIds::PointShadowVertex, VK_SHADER_STAGE_VERTEX_BIT)
            .withShader(cfg::ShaderIds::PointShadowGeometry, VK_SHADER_STAGE_GEOMETRY_BIT)
            .withShader(cfg::ShaderIds::PointShadowFragment, VK_SHADER_STAGE_FRAGMENT_BIT)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(
                prim::Vertex3D::bindingDescription(),
                prim::Vertex3D::attributeDescriptionsPositionsOnly()
            )
            .withRasterizer(rasterizerShadow)
            .withEnableDepthClipping()
            .addDynamicStates({VK_DYNAMIC_STATE_DEPTH_BIAS})
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::None)
            )
            .withDepthStencilState(&depthStencilDepthEnabled)
            .withDescriptorFamilies(2)
            .addDescriptorSet<dsi::ShadowMapFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Object3DFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::ShadowMapFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Object3DInstancedFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .build()
    );

    createPipeline(
        cfg::PipelineIds::PointShadowMapSkinned,
        vk::PipelineParameters()
            .withShader(cfg::ShaderIds::PointShadowVertexSkinned, VK_SHADER_STAGE_VERTEX_BIT)
            .withShader(cfg::ShaderIds::PointShadowGeometry, VK_SHADER_STAGE_GEOMETRY_BIT)
            .withShader(cfg::ShaderIds::PointShadowFragment, VK_SHADER_STAGE_FRAGMENT_BIT)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withVertexFormat(
                prim::Vertex3DSkinned::bindingDescription(),
                prim::Vertex3DSkinned::attributeDescriptions()
            )
            .withRasterizer(rasterizerShadow)
            .withEnableDepthClipping()
            .addDynamicStates({VK_DYNAMIC_STATE_DEPTH_BIAS})
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::None)
            )
            .withDepthStencilState(&depthStencilDepthEnabled)
            .withDescriptorFamilies(2)
            .addDescriptorSet<dsi::ShadowMapFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::Object3DSkinnedFactory>(cfg::DescriptorFamily3D::DefaultBindless)
            .addDescriptorSet<dsi::ShadowMapFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .addDescriptorSet<dsi::Object3DSkinnedInstancedFactory>(cfg::DescriptorFamily3D::InstancedBindful)
            .build()
    );

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////

    createPipeline(
        cfg::PipelineIds::LitSkinned2DGeometry,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::Vertex2DSkinned, cfg::ShaderIds::Fragment2DSkinnedLit)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withRasterizer(rasterizer)
            .withDepthStencilState(&depthStencilDepthEnabled)
            .addDescriptorSet<dsi::GlobalDataFactory>()
            .addDescriptorSet<dsi::Scene2DFactory>()
            .addDescriptorSet<dsi::Object2DFactory>()
            .build()
    );

    createPipeline(
        cfg::PipelineIds::UnlitSkinned2DGeometry,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::Vertex2DSkinned, cfg::ShaderIds::Fragment2DSkinnedUnlit)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withRasterizer(rasterizer)
            .withDepthStencilState(&depthStencilDepthEnabled)
            .addDescriptorSet<dsi::GlobalDataFactory>()
            .addDescriptorSet<dsi::Scene2DFactory>()
            .addDescriptorSet<dsi::Object2DFactory>()
            .build()
    );

    createPipeline(
        cfg::PipelineIds::Lit2DGeometry,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::Vertex2D, cfg::ShaderIds::Fragment2DLit)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withRasterizer(rasterizer)
            .withDepthStencilState(&depthStencilDepthEnabled)
            .addDescriptorSet<dsi::GlobalDataFactory>()
            .addDescriptorSet<dsi::Scene2DFactory>()
            .addDescriptorSet<dsi::Object2DFactory>()
            .build()
    );

    createPipeline(
        cfg::PipelineIds::Unlit2DGeometry,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::Vertex2D, cfg::ShaderIds::Fragment2DUnlit)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withRasterizer(rasterizer)
            .withDepthStencilState(&depthStencilDepthEnabled)
            .addDescriptorSet<dsi::GlobalDataFactory>()
            .addDescriptorSet<dsi::Scene2DFactory>()
            .addDescriptorSet<dsi::Object2DFactory>()
            .build()
    );

    createPipeline(
        cfg::PipelineIds::Lines2D,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::Vertex2D, cfg::ShaderIds::Fragment2DUnlit)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_LINE_LIST)
            .withRasterizer(rasterizer)
            .withDepthStencilState(&depthStencilDepthEnabled)
            .addDescriptorSet<dsi::GlobalDataFactory>()
            .addDescriptorSet<dsi::Scene2DFactory>()
            .addDescriptorSet<dsi::Object2DFactory>()
            .build()
    );

    createPipeline(
        cfg::PipelineIds::Unlit2DGeometryNoDepthWrite,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::Vertex2D, cfg::ShaderIds::Fragment2DUnlit)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withRasterizer(rasterizer)
            .withDepthStencilState(&depthStencilDepthWriteDisabled)
            .addDescriptorSet<dsi::GlobalDataFactory>()
            .addDescriptorSet<dsi::Scene2DFactory>()
            .addDescriptorSet<dsi::Object2DFactory>()
            .build()
    );

    createPipeline(
        cfg::PipelineIds::Text,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::Vertex2DSkinned, cfg::ShaderIds::TextFragment)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withRasterizer(rasterizer)
            .withDepthStencilState(&depthStencilDepthEnabled)
            .addDescriptorSet<dsi::GlobalDataFactory>()
            .addDescriptorSet<dsi::Scene2DFactory>()
            .addDescriptorSet<dsi::Object2DFactory>()
            .build()
    );

    createPipeline(
        cfg::PipelineIds::SlideshowLit,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::SlideshowVert, cfg::ShaderIds::Fragment2DSkinnedLit)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withRasterizer(rasterizer)
            .withVertexFormat(
                prim::SlideshowVertex::bindingDescription(),
                prim::SlideshowVertex::attributeDescriptions()
            )
            .withDepthStencilState(&depthStencilDepthEnabled)
            .addDescriptorSet<dsi::GlobalDataFactory>()
            .addDescriptorSet<dsi::Scene2DFactory>()
            .addDescriptorSet<dsi::Object2DFactory>()
            .addDescriptorSet<dsi::SlideshowFactory>()
            .build()
    );

    createPipeline(
        cfg::PipelineIds::SlideshowUnlit,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::SlideshowVert, cfg::ShaderIds::Fragment2DSkinnedUnlit)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withRasterizer(rasterizer)
            .withVertexFormat(
                prim::SlideshowVertex::bindingDescription(),
                prim::SlideshowVertex::attributeDescriptions()
            )
            .withDepthStencilState(&depthStencilDepthEnabled)
            .addDescriptorSet<dsi::GlobalDataFactory>()
            .addDescriptorSet<dsi::Scene2DFactory>()
            .addDescriptorSet<dsi::Object2DFactory>()
            .addDescriptorSet<dsi::SlideshowFactory>()
            .build()
    );

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////

    createPipeline(
        cfg::PipelineIds::FadeEffect,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::EmptyVertex, cfg::ShaderIds::FadeEffectFragment)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withRasterizer(rasterizer)
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::Overwrite)
            )
            .withDepthStencilState(&depthStencilDepthDisabled)
            .addDescriptorSet<dsi::InputAttachmentFactory<1>>()
            .addPushConstantRange(0, 0, sizeof(float), VK_SHADER_STAGE_FRAGMENT_BIT)
            .build()
    );

    createPipeline(
        cfg::PipelineIds::PostProcess3D,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::EmptyVertex, cfg::ShaderIds::PostProcess3DFragment)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withRasterizer(rasterizer)
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::Overwrite)
            )
            .withDepthStencilState(&depthStencilDepthDisabled)
            .addDescriptorSet<dsi::InputAttachmentFactory<1>>()
            .addDescriptorSet<dsi::InputAttachmentFactory<1>>()
            .addDescriptorSet<dsi::GlobalDataFactory>()
            .withSpecialization(
                cfg::PipelineSpecializationId::Main,
                vk::PipelineSpecialization()
                    .createShaderSpecializations(VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(std::uint32_t) * 2, 2)
                    .setShaderSpecializationValue<std::uint32_t>(VK_SHADER_STAGE_FRAGMENT_BIT, 0, 0, 1)
                    .setShaderSpecializationValue<
                        std::uint32_t>(VK_SHADER_STAGE_FRAGMENT_BIT, 1, sizeof(std::uint32_t), 1)
            )
            .withDynamicModifier(
                [](Renderer&                     renderer,
                   vk::PipelineParameters&       params,
                   const event::SettingsChanged& changeEvent) -> bool {
                    if (changeEvent.setting == event::SettingsChanged::HDR
                        || changeEvent.setting == event::SettingsChanged::BloomEnabled) {
                        const std::uint32_t hdr   = renderer.getSettings().getHDREnabled() ? 1 : 0;
                        const std::uint32_t bloom = renderer.getSettings().getBloomEnabled() ? 1 : 0;
                        params.visitSpecializations([hdr, bloom](vk::PipelineSpecialization& specialization) {
                            specialization
                                .setShaderSpecializationValue<std::uint32_t>(VK_SHADER_STAGE_FRAGMENT_BIT, 0, 0, hdr);
                            specialization.setShaderSpecializationValue<std::uint32_t>(
                                VK_SHADER_STAGE_FRAGMENT_BIT,
                                1,
                                sizeof(std::uint32_t),
                                bloom
                            );
                        });
                        return true;
                    }
                    return false;
                }
            )
            .build()
    );

    constexpr std::uint32_t BloomPcSize = sizeof(float) * (cfg::Limits::MaxBloomFilterSize + 1)
                                        + sizeof(std::uint32_t) * 2;
    createPipeline(
        cfg::PipelineIds::BloomHighlightFilter,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::EmptyVertex, cfg::ShaderIds::BloomHighlightFilterFragment)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withRasterizer(rasterizer)
            .withBlendConfig(
                vk::BlendParameters().withSimpleColorBlendState(vk::BlendParameters::ColorBlendBehavior::Overwrite)
            )
            .withDepthStencilState(&depthStencilDepthDisabled)
            .addDescriptorSet<dsi::InputAttachmentFactory<1>>()
            .addPushConstantRange(0, 0, BloomPcSize, VK_SHADER_STAGE_FRAGMENT_BIT)
            .build()
    );
    createPipeline(
        cfg::PipelineIds::BloomBlur,
        vk::PipelineParameters()
            .withShaders(cfg::ShaderIds::EmptyVertex, cfg::ShaderIds::BloomBlurFragment)
            .withPrimitiveType(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .withRasterizer(rasterizer)
            .withDepthStencilState(&depthStencilDepthDisabled)
            .addDescriptorSet<dsi::InputAttachmentFactory<1>>()
            .addPushConstantRange(0, 0, BloomPcSize, VK_SHADER_STAGE_FRAGMENT_BIT)
            .build()
    );
}

} // namespace res
} // namespace rc
} // namespace bl
