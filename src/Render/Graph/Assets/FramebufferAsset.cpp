#include <BLIB/Render/Graph/Assets/FramebufferAsset.hpp>

namespace bl
{
namespace rc
{
namespace rgi
{
FramebufferAsset::FramebufferAsset(
    std::string_view    tag,
    bool                terminal,
    std::uint32_t       renderPassId,
    const VkViewport&   viewport,
    const VkRect2D&     scissor,
    const VkClearValue* clearColors,
    const std::uint32_t clearColorCount
)
: Asset(tag, terminal)
, renderPassId(renderPassId)
, viewport(viewport)
, scissor(scissor)
, renderPass(nullptr)
, clearColors(clearColors)
, clearColorCount(clearColorCount)
, clearBehavior(ClearOnFirstRender)
, clearedThisFrame(false)
, startCount(0) {}

void FramebufferAsset::setClearBehavior(ClearBehavior c) { clearBehavior = c; }

void FramebufferAsset::beginRender(VkCommandBuffer commandBuffer, bool setViewport) {
    bool shouldClear = false;
    switch (clearBehavior) {
    case ClearOnFirstRender:
        shouldClear      = !clearedThisFrame;
        clearedThisFrame = true;
        break;
    case ClearOnRestart:
        shouldClear = true;
        break;
    case NeverClear:
        shouldClear = false;
        break;
    }

    currentFramebuffer().beginRender(
        commandBuffer,
        scissor,
        clearColors,
        clearColorCount,
        setViewport,
        renderPass ? renderPass->rawPass() : nullptr,
        shouldClear
    );
    ++startCount;
}

void FramebufferAsset::finishRender(VkCommandBuffer commandBuffer) {
    currentFramebuffer().finishRender(commandBuffer);
    --startCount;
}

std::array<const vk::AttachmentSet*, cfg::Limits::MaxConcurrentFrames> FramebufferAsset::getAttachmentSets() {
    std::array<const vk::AttachmentSet*, cfg::Limits::MaxConcurrentFrames> sets;
    for (std::uint32_t i = 0; i < cfg::Limits::MaxConcurrentFrames; ++i) {
        sets[i] = &getFramebuffer(i).getAttachmentSet();
    }
    return sets;
}

void FramebufferAsset::onReset() { clearedThisFrame = false; }

} // namespace rgi
} // namespace rc
} // namespace bl
