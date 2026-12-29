#include <BLIB/Render/Vulkan/Pipeline.hpp>

#include <BLIB/Render/Renderer.hpp>

namespace bl
{
namespace rc
{
namespace vk
{
Pipeline::Pipeline(Renderer& renderer, std::uint32_t id, PipelineParameters&& params)
: id(id)
, renderer(renderer)
, createParams(params) {
    BL_ASSERT(createParams.layoutParams.size() > 0, "Pipeline must have at least descriptor family");
    layouts.resize(createParams.layoutParams.size());
    layouts[0] = renderer.pipelineLayoutCache().getLayout(std::move(params.layoutParams[0]));
    for (unsigned int i = 1; i < createParams.layoutParams.size(); ++i) {
        layouts[i] = renderer.pipelineLayoutCache().getLayout(*layouts[0], std::move(params.layoutParams[i]));
    }

    pipelines.reserve(8);
    subscribe(renderer.getSignalChannel());
}

Pipeline::~Pipeline() {
    for (auto& set : pipelines) {
        for (const VkPipeline pipeline : set.pipelines) {
            if (pipeline != nullptr) { vkDestroyPipeline(renderer.vulkanState().getDevice(), pipeline, nullptr); }
        }
    }
}

VkPipeline Pipeline::rawPipeline(std::uint32_t renderPassId, std::uint32_t specializationId) {
    auto it = std::lower_bound(
        pipelines.begin(),
        pipelines.end(),
        specializationId,
        [](const Permutation& left, std::uint32_t right) { return left.specialization < right; }
    );
    if (it == pipelines.end() || it->specialization != specializationId) {
        PipelineSpecialization spec    = createParams.mainSpecialization;
        const std::uint32_t    maxSpec = std::min(
            createParams.specializations.size(),
            static_cast<std::size_t>(cfg::Limits::MaxPipelineSpecializations)
        );
        for (unsigned int i = 0; i < maxSpec; ++i) {
            if ((specializationId & (0x1 << i)) != 0) { spec.combine(createParams.specializations[i]); }
        }
        it = pipelines.emplace(it, specializationId, std::move(spec));
    }

    if (!it->pipelines[renderPassId]) { createForRenderPass(renderPassId, *it); }
    return it->pipelines[renderPassId];
}

void Pipeline::bind(VkCommandBuffer commandBuffer, std::uint32_t renderPassId, std::uint32_t spec) {
    const VkPipeline pipeline = rawPipeline(renderPassId, spec);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    if (createParams.rasterizer.depthBiasEnable == VK_TRUE) {
        const auto& s = renderer.getSettings();
        vkCmdSetDepthBias(
            commandBuffer,
            s.getShadowMapDepthBiasConstantFactor(),
            s.getShadowMapDepthBiasClamp(),
            s.getShadowMapDepthBiasSlopeFactor()
        );
    }
}

void Pipeline::createForRenderPass(std::uint32_t rpid, Permutation& permutation) {
    PipelineSpecialization& specialization = permutation.specializationParams;
    RenderPass&             renderPass     = renderer.renderPassCache().getRenderPass(rpid);

    // configure color blending
    BlendParameters& colorBlending = specialization.attachmentBlending ? specialization.attachmentBlending.value() :
                                                                         createParams.colorBlending;
    colorBlending.build();

    // sample shading
    const VkBool32 sampleShadingSetting    = createParams.msaa.sampleShadingEnable;
    const bool     sampledShadingAvailable = renderer.vulkanState().getPhysicalDeviceFeatures().sampleRateShading
                                          == VK_TRUE;
    const bool     wantsSampledShading     = createParams.msaa.sampleShadingEnable == VK_TRUE
                                          && renderer.getSettings().getMSAASampleCountAsInt() > 1;
    const bool     useSampleShading        = wantsSampledShading && sampledShadingAvailable;
    createParams.msaa.sampleShadingEnable  = useSampleShading ? VK_TRUE : VK_FALSE;
    if (wantsSampledShading && !sampledShadingAvailable) {
        BL_LOG_WARN << "Sample shading requested but not available on this device";
        createParams.msaa.sampleShadingEnable = VK_FALSE;
    }

    // configure msaa
    const RenderPassParameters::MSAABehavior msaaBehavior = renderPass.getCreateParams().getMSAABehavior();
    const bool                               useResolveShaders =
        (!(msaaBehavior & RenderPassParameters::MSAABehavior::ResolveAttachments) || createParams.doesOwnResolve)
        && renderer.getSettings().getMSAASampleCountAsInt() > 1
        && !useSampleShading;
    if (renderPass.getCreateParams().getMSAABehavior() & RenderPassParameters::MSAABehavior::UseSettings) {
        createParams.msaa.rasterizationSamples = renderer.getSettings().getMSAASampleCount();
    }
    else { createParams.msaa.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT; }

    const auto findShaderSrc = [this, &specialization, useSampleShading, useResolveShaders](
                                   const ShaderParameters& src
                               ) -> const ShaderParameters& {
        if (useSampleShading) {
            for (const auto& sampleShader : createParams.sampleShaders) {
                if (sampleShader.stage == src.stage) { return sampleShader; }
            }
        }
        if (useResolveShaders) {
            for (const auto& resolveShader : createParams.resolveShaders) {
                if (resolveShader.stage == src.stage) { return resolveShader; }
            }
        }
        for (const auto& shader : specialization.shaderOverrides) {
            if (shader.stage == src.stage) { return shader; }
        }
        return src;
    };

    // Load shaders
    ctr::StaticVector<VkPipelineShaderStageCreateInfo, 5> shaderStages;
    ctr::StaticVector<VkSpecializationInfo, 5>            shaderSpecs;
    for (const auto& shaderSrc : createParams.shaders) {
        const auto& shader = findShaderSrc(shaderSrc);
        auto&       info   = shaderStages.emplace_back(VkPipelineShaderStageCreateInfo{});
        info.sType         = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        info.stage         = static_cast<VkShaderStageFlagBits>(shader.stage);
        info.module        = renderer.getShaderCache().loadShader(shader.path);
        info.pName         = shader.entrypoint.c_str();

        for (auto& spec : specialization.shaderSpecializations) {
            if ((spec.stage & shader.stage) != 0) {
                auto& specInfo           = shaderSpecs.emplace_back();
                info.pSpecializationInfo = &specInfo;
                specInfo.dataSize        = static_cast<std::uint32_t>(spec.storage.size());
                specInfo.pData           = spec.storage.data();
                specInfo.mapEntryCount   = static_cast<std::uint32_t>(spec.entries.size());
                specInfo.pMapEntries     = spec.entries.data();
                break;
            }
        }
    }

    // Configure vertices
    VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
    vertexInputInfo.sType                           = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputInfo.vertexBindingDescriptionCount   = 1;
    vertexInputInfo.pVertexBindingDescriptions      = &createParams.vertexBinding;
    vertexInputInfo.vertexAttributeDescriptionCount = createParams.vertexAttributes.size();
    vertexInputInfo.pVertexAttributeDescriptions    = createParams.vertexAttributes.data();

    // Configure primitives
    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType                  = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology               = specialization.primitiveTopology ? specialization.primitiveTopology.value() :
                                                                              createParams.primitiveType;
    inputAssembly.primitiveRestartEnable = VK_FALSE;

    // Always have 1 dynamic viewport and scissor
    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount  = 1;

    // Dynamic states
    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = createParams.dynamicStates.size();
    dynamicState.pDynamicStates    = createParams.dynamicStates.data();

    VkPipelineRasterizationStateCreateInfo rasterizer = createParams.rasterizer;
    if (specialization.polygonMode) { rasterizer.polygonMode = specialization.polygonMode.value(); }
    if (specialization.lineWidth) { rasterizer.lineWidth = specialization.lineWidth.value(); }
    if (specialization.cullMode) { rasterizer.cullMode = specialization.cullMode.value(); }
    if (specialization.frontFace) { rasterizer.frontFace = specialization.frontFace.value(); }

    VkPipelineDepthStencilStateCreateInfo depthStencil =
        specialization.depthStencil ? specialization.depthStencil.value() : *createParams.depthStencil;
    if (specialization.depthTest) {
        depthStencil.depthTestEnable = specialization.depthTest.value() ? VK_TRUE : VK_FALSE;
    }
    if (specialization.depthWrite) {
        depthStencil.depthWriteEnable = specialization.depthWrite.value() ? VK_TRUE : VK_FALSE;
    }
    if (specialization.stencilTest) {
        depthStencil.stencilTestEnable = specialization.stencilTest.value() ? VK_TRUE : VK_FALSE;
    }
    if (specialization.frontStencilWrite) { depthStencil.front = specialization.frontStencilWrite.value(); }
    if (specialization.backStencilWrite) { depthStencil.back = specialization.backStencilWrite.value(); }

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount          = shaderStages.size();
    pipelineInfo.pStages             = shaderStages.data();
    pipelineInfo.pVertexInputState   = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState      = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState   = &createParams.msaa;
    pipelineInfo.pDepthStencilState  = &depthStencil;
    pipelineInfo.pColorBlendState    = &colorBlending.colorBlending;
    pipelineInfo.pDynamicState       = &dynamicState;
    pipelineInfo.layout              = layouts[0]->rawLayout();
    pipelineInfo.subpass             = 0;              // TODO - consider dynamic subpass if needed
    pipelineInfo.basePipelineHandle  = VK_NULL_HANDLE; // Optional
    pipelineInfo.basePipelineIndex   = -1;             // Optional
    pipelineInfo.renderPass          = renderPass.rawPass();

    if (vkCreateGraphicsPipelines(
            renderer.vulkanState().getDevice(),
            VK_NULL_HANDLE,
            1,
            &pipelineInfo,
            nullptr,
            &permutation.pipelines[rpid]
        )
        != VK_SUCCESS) {
        throw std::runtime_error("Failed to create graphics pipeline");
    }

    // reset sample shading setting
    createParams.msaa.sampleShadingEnable = sampleShadingSetting;
}

void Pipeline::process(const event::SettingsChanged& event) {
    const bool changed = createParams.handleChange(renderer, event);
    if (changed || event.setting == event::SettingsChanged::Setting::AntiAliasing) {
        for (std::uint32_t rpid = 0; rpid < pipelines.size(); ++rpid) {
            RenderPass* renderPass = renderer.renderPassCache().getRenderPassMaybe(rpid);
            if (!renderPass) { continue; }

            if (changed
                || (renderPass->getCreateParams().getMSAABehavior()
                    & RenderPassParameters::MSAABehavior::UseSettings)) {
                recreateForRenderPass(rpid);
            }
        }
    }
}

void Pipeline::process(const event::RenderPassInvalidated& event) { recreateForRenderPass(event.renderPass.getId()); }

void Pipeline::recreateForRenderPass(std::uint32_t rpid) {
    for (Permutation& permutation : pipelines) {
        if (permutation.pipelines[rpid]) {
            renderer.getCleanupManager().add([device   = renderer.vulkanState().getDevice(),
                                              pipeline = permutation.pipelines[rpid]]() {
                vkDestroyPipeline(device, pipeline, nullptr);
            });
            createForRenderPass(rpid, permutation);
        }
    }
}

Pipeline::Permutation::Permutation(std::uint32_t specialization, PipelineSpecialization&& specializationParams)
: specialization(specialization)
, specializationParams(std::move(specializationParams)) {
    pipelines.fill(nullptr);
}

} // namespace vk
} // namespace rc
} // namespace bl
