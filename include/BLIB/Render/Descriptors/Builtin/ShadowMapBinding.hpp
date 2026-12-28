#ifndef BLIB_RENDER_DESCRIPTORS_SHADOWMAPBINDING_HPP
#define BLIB_RENDER_DESCRIPTORS_SHADOWMAPBINDING_HPP

#include <BLIB/Render/Descriptors/Generic/Binding.hpp>
#include <BLIB/Render/Lighting/Scene3DLighting.hpp>
#include <BLIB/Render/ShaderResources/ShadowMapCameraShaderResource.hpp>
#include <array>
#include <glm/glm.hpp>

namespace bl
{
namespace rc
{
namespace dsi
{
class Scene3DInstance;

/**
 * @brief Binding for light camera matrices for rendering shadow maps
 *
 * @ingroup Renderer
 */
class ShadowMapBinding : public ds::Binding {
public:
    /**
     * @brief Creates the binding
     */
    ShadowMapBinding();

private:
    sri::ShadowMapCameraShaderResource* storage;

    virtual ds::EntityBindMode     getBindMode() const override { return ds::EntityBindMode::Bindless; }
    virtual ds::SpeedBucketSetting getSpeedMode() const override { return ds::SpeedBucketSetting::SpeedAgnostic; }

    virtual void init(vk::VulkanLayer& vulkanState, ds::InitContext& ctx) override;
    virtual void writeSet(
        ds::SetWriteHelper& writer,
        VkDescriptorSet     set,
        UpdateSpeed,
        std::uint32_t frameIndex,
        std::uint32_t objectIndex
    ) override;
    virtual bool allocateObject(ecs::Entity, scene::Key) override { return true; }
    virtual void releaseObject(ecs::Entity, scene::Key) override {}
    virtual bool descriptorUpdateRequired(std::uint32_t, UpdateSpeed, std::uint32_t) const override { return false; }
    virtual std::uint32_t getDynamicOffsetForPipeline(
        scene::SceneRenderContext& ctx,
        VkPipelineLayout,
        std::uint32_t,
        UpdateSpeed
    ) override;

    template<typename... TBindings>
    friend class ds::Bindings;
};

} // namespace dsi
} // namespace rc
} // namespace bl

#endif
