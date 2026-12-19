#include <BLIB/Render/Vulkan/PipelineSpecialization.hpp>

namespace bl
{
namespace rc
{
namespace vk
{
PipelineSpecialization::PipelineSpecialization() {}

PipelineSpecialization& PipelineSpecialization::createShaderSpecializations(
    VkShaderStageFlags stage,
    std::uint32_t      dataSize,
    std::uint32_t      specializationCount
) {
    for (const auto& spec : shaderSpecializations) {
        if (spec.stage == stage) {
            BL_LOG_ERROR << "Shader specialization for stage already exists";
            return *this;
        }
    }

    auto& spec = shaderSpecializations.emplace_back();
    spec.stage = stage;
    spec.storage.resize(dataSize);
    spec.entries.resize(specializationCount, VkSpecializationMapEntry{});
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withShaderOverride(
    const std::string& path,
    VkShaderStageFlags stage,
    const std::string& entrypoint
) {
    shaderOverrides.emplace_back(path, stage, entrypoint);
    return *this;
}

PipelineSpecialization& PipelineSpecialization::removeShaderSpecialization(VkShaderStageFlags stage) {
    for (auto it = shaderSpecializations.begin(); it != shaderSpecializations.end(); ++it) {
        if (it->stage == stage) {
            shaderSpecializations.erase(it);
            return *this;
        }
    }
    return *this;
}

PipelineSpecialization& PipelineSpecialization::clearShaderSpecializations() {
    shaderSpecializations.clear();
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withDepthStencil(const VkPipelineDepthStencilStateCreateInfo& ds) {
    depthStencil = ds;
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withSimpleDepthStencil(
    bool depthTest,
    bool depthWrite,
    bool stencilTest,
    bool stencilWrite
) {
    auto& ds = depthStencil.emplace();

    ds.sType                 = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    ds.depthTestEnable       = depthTest ? VK_TRUE : VK_FALSE;
    ds.depthWriteEnable      = depthWrite ? VK_TRUE : VK_FALSE;
    ds.depthCompareOp        = VK_COMPARE_OP_LESS_OR_EQUAL;
    ds.depthBoundsTestEnable = VK_FALSE;
    ds.minDepthBounds        = 0.0f;
    ds.maxDepthBounds        = 1.0f;
    ds.stencilTestEnable     = stencilTest || stencilWrite ? VK_TRUE : VK_FALSE;
    ds.front                 = {};
    ds.front.compareOp       = stencilTest ? VK_COMPARE_OP_NOT_EQUAL : VK_COMPARE_OP_ALWAYS;
    ds.front.compareMask     = 0xFF;
    ds.front.writeMask       = 0xFF;
    ds.front.depthFailOp     = VK_STENCIL_OP_KEEP;
    ds.front.passOp          = stencilWrite ? VK_STENCIL_OP_REPLACE : VK_STENCIL_OP_KEEP;
    ds.front.failOp          = VK_STENCIL_OP_KEEP;
    ds.front.reference       = 1;
    ds.back                  = ds.front;

    return *this;
}

PipelineSpecialization& PipelineSpecialization::withDepthWrite(bool write) {
    depthWrite = write;
    return *this;
}

PipelineSpecialization& PipelineSpecialization::clearDepthWrite() {
    depthWrite.reset();
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withDepthTest(bool test) {
    depthTest = test;
    return *this;
}

PipelineSpecialization& PipelineSpecialization::clearDepthTest() {
    depthTest.reset();
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withSimpleStencilWrite(bool write, bool test) {
    withSimpleStencilWriteFrontFace(write, test);
    withSimpleStencilWriteBackFace(write, test);
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withSimpleStencilWriteFrontFace(bool write, bool test) {
    if (write || test) { stencilTest = true; }

    frontStencilWrite              = VkStencilOpState{};
    frontStencilWrite->compareOp   = test ? VK_COMPARE_OP_NOT_EQUAL : VK_COMPARE_OP_ALWAYS;
    frontStencilWrite->compareMask = 0xFF;
    frontStencilWrite->writeMask   = 0xFF;
    frontStencilWrite->depthFailOp = VK_STENCIL_OP_KEEP;
    frontStencilWrite->passOp      = write ? VK_STENCIL_OP_REPLACE : VK_STENCIL_OP_KEEP;
    frontStencilWrite->failOp      = VK_STENCIL_OP_KEEP;
    frontStencilWrite->reference   = 1;
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withSimpleStencilWriteBackFace(bool write, bool test) {
    if (write || test) { stencilTest = true; }

    backStencilWrite              = VkStencilOpState{};
    backStencilWrite->compareOp   = test ? VK_COMPARE_OP_NOT_EQUAL : VK_COMPARE_OP_ALWAYS;
    backStencilWrite->compareMask = 0xFF;
    backStencilWrite->writeMask   = 0xFF;
    backStencilWrite->depthFailOp = VK_STENCIL_OP_KEEP;
    backStencilWrite->passOp      = write ? VK_STENCIL_OP_REPLACE : VK_STENCIL_OP_KEEP;
    backStencilWrite->failOp      = VK_STENCIL_OP_KEEP;
    backStencilWrite->reference   = 1;
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withStencilWrite(const VkStencilOpState& stencilWrite) {
    frontStencilWrite = stencilWrite;
    backStencilWrite  = stencilWrite;
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withStencilWriteFrontFace(const VkStencilOpState& stencilWrite) {
    frontStencilWrite = stencilWrite;
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withStencilWriteBackFace(const VkStencilOpState& stencilWrite) {
    backStencilWrite = stencilWrite;
    return *this;
}

PipelineSpecialization& PipelineSpecialization::clearStencilWrite() {
    frontStencilWrite.reset();
    backStencilWrite.reset();
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withStencilTest(bool test) {
    stencilTest = test;
    return *this;
}

PipelineSpecialization& PipelineSpecialization::clearStencilTest() {
    stencilTest.reset();
    return *this;
}

PipelineSpecialization& PipelineSpecialization::clearDepthStencil() {
    depthStencil.reset();
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withBlendConfig(const BlendParameters& blendConfig) {
    attachmentBlending = blendConfig;
    return *this;
}

PipelineSpecialization& PipelineSpecialization::clearBlendConfig() {
    attachmentBlending.reset();
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withPolygonMode(VkPolygonMode mode) {
    polygonMode = mode;
    return *this;
}

PipelineSpecialization& PipelineSpecialization::clearPolygonMode() {
    polygonMode.reset();
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withLineWidth(float width) {
    lineWidth = width;
    return *this;
}

PipelineSpecialization& PipelineSpecialization::clearLineWidth() {
    lineWidth.reset();
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withCullMode(VkCullModeFlags mode) {
    cullMode = mode;
    return *this;
}

PipelineSpecialization& PipelineSpecialization::clearCullMode() {
    cullMode.reset();
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withFrontFace(VkFrontFace face) {
    frontFace = face;
    return *this;
}

PipelineSpecialization& PipelineSpecialization::clearFrontFace() {
    frontFace.reset();
    return *this;
}

PipelineSpecialization& PipelineSpecialization::withPrimitiveTopology(VkPrimitiveTopology topology) {
    primitiveTopology = topology;
    return *this;
}

PipelineSpecialization& PipelineSpecialization::clearPrimitiveTopology() {
    primitiveTopology.reset();
    return *this;
}

PipelineSpecialization& PipelineSpecialization::combine(const PipelineSpecialization& other) {
    for (const ShaderParameters& shaderOverride : other.shaderOverrides) {
        for (ShaderParameters& existingOverride : shaderOverrides) {
            if (existingOverride.stage == shaderOverride.stage) {
                BL_LOG_WARN
                    << "Shader override for stage already exists. Existing shader: "
                    << existingOverride.path
                    << " Replacing with: "
                    << shaderOverride.path;
                existingOverride = shaderOverride;
                goto noAddNewShaderOverride;
            }
        }
        shaderOverrides.push_back(shaderOverride);
    noAddNewShaderOverride:;
    }

    for (const ShaderSpecialization& shaderSpec : other.shaderSpecializations) {
        // get or create the specialization for this stage
        auto it = std::find_if(
            shaderSpecializations.begin(),
            shaderSpecializations.end(),
            [&shaderSpec](const ShaderSpecialization& s) { return s.stage == shaderSpec.stage; }
        );
        if (it == shaderSpecializations.end()) {
            // take wholesale, we are done
            shaderSpecializations.emplace_back(shaderSpec);
            continue;
        }

        // combine the entries and storage
        for (const VkSpecializationMapEntry& entry : shaderSpec.entries) {
            bool addNew = true;
            for (VkSpecializationMapEntry& existingEntry : it->entries) {
                if (existingEntry.constantID == entry.constantID) {
                    BL_LOG_WARN
                        << "Shader specialization entry for constant ID "
                        << entry.constantID
                        << " already exists. Replacing with new entry.";

                    it->storage.erase(
                        it->storage.begin() + existingEntry.offset,
                        it->storage.begin() + existingEntry.offset + existingEntry.size
                    );
                    existingEntry        = entry;
                    existingEntry.offset = static_cast<std::uint32_t>(it->storage.size());
                    it->storage.resize(it->storage.size() + entry.size, 0);
                    std::memcpy(
                        it->storage.data() + existingEntry.offset,
                        shaderSpec.storage.data() + entry.offset,
                        entry.size
                    );
                    addNew = false;
                }
            }

            if (!addNew) { continue; }

            auto& newEntry  = it->entries.emplace_back(entry);
            newEntry.offset = static_cast<std::uint32_t>(it->storage.size());
            it->storage.resize(it->storage.size() + entry.size, 0);
            std::memcpy(it->storage.data() + newEntry.offset, shaderSpec.storage.data() + entry.offset, entry.size);
        }
    }

    if (other.depthStencil) { depthStencil = other.depthStencil; }
    if (other.attachmentBlending) { attachmentBlending = other.attachmentBlending; }
    if (other.polygonMode) { polygonMode = other.polygonMode; }
    if (other.lineWidth) { lineWidth = other.lineWidth; }
    if (other.cullMode) { cullMode = other.cullMode; }
    if (other.frontFace) { frontFace = other.frontFace; }
    if (other.primitiveTopology) { primitiveTopology = other.primitiveTopology; }
    if (other.depthWrite) { depthWrite = other.depthWrite; }
    if (other.depthTest) { depthTest = other.depthTest; }
    if (other.stencilTest) { stencilTest = other.stencilTest; }
    if (other.frontStencilWrite) { frontStencilWrite = other.frontStencilWrite; }
    if (other.backStencilWrite) { backStencilWrite = other.backStencilWrite; }

    return *this;
}

} // namespace vk
} // namespace rc
} // namespace bl
