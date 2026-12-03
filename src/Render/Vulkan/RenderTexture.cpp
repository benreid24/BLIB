#include <BLIB/Render/Vulkan/RenderTexture.hpp>

#include <BLIB/Cameras/2D/Camera2D.hpp>
#include <BLIB/Cameras/3D/Camera3D.hpp>
#include <BLIB/Render/Config/RenderPassIds.hpp>
#include <BLIB/Render/Graph/Assets/FinalRenderTextureAsset.hpp>
#include <BLIB/Render/Renderer.hpp>

namespace bl
{
namespace rc
{
namespace vk
{
RenderTexture::RenderTexture(
    engine::Engine&      engine,
    Renderer&            renderer,
    rg::AssetFactory&    factory,
    const glm::u32vec2&  size,
    SamplerOptions::Type sampler
)
: RenderTarget(engine, renderer, factory, true) {
    commandBuffers.create(renderer.vulkanState());

    scissor.extent.width  = size.x;
    scissor.extent.height = size.y;
    scissor.offset        = {0, 0};
    viewport.minDepth     = 0.f;
    viewport.maxDepth     = 1.f;
    viewport.x            = 0.f;
    viewport.y            = 0.f;
    viewport.width        = size.x;
    viewport.height       = size.y;

    // TODO - should recreate on settings change
    texture = renderer.texturePool().createRenderTexture(
        size,
        renderer.getTextureFormatManager().getFormat(vk::SemanticTextureFormat::Color),
        sampler
    );
    resize(size);

    renderingTo =
        graphAssets
            .putAsset<rgi::FinalRenderTextureAsset>(texture, viewport, scissor, clearColors, std::size(clearColors));
}

RenderTexture::~RenderTexture() {
    destroy();
    commandBuffers.destroy();
}

void RenderTexture::resize(const glm::u32vec2& size) {
    if (getSize() != size) { texture->resize(size); }

    scissor.extent.width  = size.x;
    scissor.extent.height = size.y;
    viewport.width        = size.x;
    viewport.height       = size.y;
}

void RenderTexture::destroy() {
    if (texture) {
        clearScenes();
        texture.release();
    }
}

void RenderTexture::render() {
    if (texture) {
        auto commandBuffer = commandBuffers.begin();
        renderScene(commandBuffer);
        commandBuffers.submit();
    }
}

void RenderTexture::Handle::release() {
    if (texture) {
        renderer->destroyRenderTexture(texture);
        texture = nullptr;
    }
}

} // namespace vk
} // namespace rc
} // namespace bl
