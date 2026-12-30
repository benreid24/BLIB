#ifndef BLIB_RENDER_DESCRIPTORS_GENERIC_BUFFERBINDING_HPP
#define BLIB_RENDER_DESCRIPTORS_GENERIC_BUFFERBINDING_HPP

#include <BLIB/Render/Descriptors/Generic/Binding.hpp>
#include <BLIB/Render/ShaderResources/BufferShaderResource.hpp>
#include <BLIB/Render/ShaderResources/Key.hpp>
#include <BLIB/Render/ShaderResources/ShaderResourceStore.hpp>
#include <BLIB/Render/ShaderResources/StoreKey.hpp>
#include <BLIB/Render/Vulkan/PerFrame.hpp>

namespace bl
{
namespace rc
{
namespace ds
{

/**
 * @brief Generic binding provider for a data buffer
 *
 * @tparam TShaderResource The type of shader resource that provides the buffer
 * @tparam ResourceKey The key to get the shader resource with
 * @tparam ResourceStore Which shader resource store to get the buffer from
 * @tparam DescriptorType The type of descriptor to bind the buffer as
 * @tparam ObjectOptional Whether or not this binding is optional for objects being allocated
 * @ingroup Renderer
 */
template<
    typename TShaderResource,
    sr::Key<TShaderResource> ResourceKey,
    sr::StoreKey             ResourceStore,
    VkDescriptorType         DescriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
    bool                     ObjectOptional = false>
class BufferBinding : public Binding {
    static_assert(
        std::is_base_of_v<sr::BufferShaderResource, TShaderResource>,
        "TShaderResource must derive from BufferShaderResource"
    );

public:
    /**
     * @brief Creates the binding
     */
    BufferBinding()
    : Binding(DescriptorType)
    , buffer(nullptr) {}

    /**
     * @brief Destroys the binding
     */
    virtual ~BufferBinding() = default;

    virtual EntityBindMode     getBindMode() const override;
    virtual SpeedBucketSetting getSpeedMode() const override;
    virtual void               init(vk::VulkanLayer& vulkanState, InitContext& ctx) override;
    virtual void               writeSet(
        SetWriteHelper& writer,
        VkDescriptorSet set,
        UpdateSpeed     speed,
        std::uint32_t   frameIndex,
        std::uint32_t   objectIndex
    ) override;
    virtual bool allocateObject(ecs::Entity entity, scene::Key key) override;
    virtual void releaseObject(ecs::Entity entity, scene::Key key) override;
    virtual bool descriptorUpdateRequired(
        std::uint32_t frameIndex,
        UpdateSpeed   speed,
        std::uint32_t objectIndex
    ) const override;

private:
    using FrameBuffers = std::array<VkBuffer, cfg::Limits::MaxConcurrentFrames>;

    struct BindfulDescriptors {
        std::vector<FrameBuffers> staticObjectBuffers;
        std::vector<FrameBuffers> dynamicObjectBuffers;
    };

    struct BindlessDescriptors {
        FrameBuffers staticBuffers  = {};
        FrameBuffers dynamicBuffers = {};
    };

    TShaderResource*                                      buffer;
    std::variant<BindlessDescriptors, BindfulDescriptors> boundBuffers;
    std::vector<bool>                                     allocatedDynamic;
    std::vector<bool>                                     allocatedStatic;
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

template<
    typename TShaderResource,
    sr::Key<TShaderResource> ResourceKey,
    sr::StoreKey             ResourceStore,
    VkDescriptorType         DescriptorType,
    bool                     ObjectOptional>
EntityBindMode BufferBinding<TShaderResource, ResourceKey, ResourceStore, DescriptorType, ObjectOptional>::
    getBindMode() const {
    if (buffer) { return buffer->getBindMode(); }
    if constexpr (requires { requires std::same_as<decltype(TShaderResource::EntityBindMode), EntityBindMode>; }) {
        return TShaderResource::EntityBindMode;
    }
    else if constexpr (std::is_constructible_v<TShaderResource>) { return TShaderResource().getBindMode(); }
    else {
        BL_ASSERT(
            false,
            "Unable to determine entity bind mode. TShaderResource should define a static member EntityBindMode or be "
            "default constructable"
        );
    }
}

template<
    typename TShaderResource,
    sr::Key<TShaderResource> ResourceKey,
    sr::StoreKey             ResourceStore,
    VkDescriptorType         DescriptorType,
    bool                     ObjectOptional>
SpeedBucketSetting BufferBinding<TShaderResource, ResourceKey, ResourceStore, DescriptorType, ObjectOptional>::
    getSpeedMode() const {
    if (buffer) { return buffer->getSpeedMode(); }
    if constexpr (requires { requires std::same_as<decltype(TShaderResource::SpeedBindMode), SpeedBucketSetting>; }) {
        return TShaderResource::SpeedBindMode;
    }
    else if constexpr (std::is_constructible_v<TShaderResource>) { return TShaderResource().getSpeedMode(); }
    else {
        BL_ASSERT(
            false,
            "Unable to determine speed bind mode. TShaderResource should define a static member SpeedBindMode or be "
            "default constructable"
        );
    }
}

template<
    typename TShaderResource,
    sr::Key<TShaderResource> ResourceKey,
    sr::StoreKey             ResourceStore,
    VkDescriptorType         DescriptorType,
    bool                     ObjectOptional>
void BufferBinding<TShaderResource, ResourceKey, ResourceStore, DescriptorType, ObjectOptional>::init(
    vk::VulkanLayer&,
    InitContext& ctx
) {
    buffer = ctx.getShaderResourceStore(ResourceStore).getShaderResourceWithKey(ResourceKey);
    if (getBindMode() == ds::EntityBindMode::Bindless) { boundBuffers.emplace<BindlessDescriptors>(); }
    else { boundBuffers.emplace<BindfulDescriptors>(); }
}

template<
    typename TShaderResource,
    sr::Key<TShaderResource> ResourceKey,
    sr::StoreKey             ResourceStore,
    VkDescriptorType         DescriptorType,
    bool                     ObjectOptional>
void BufferBinding<TShaderResource, ResourceKey, ResourceStore, DescriptorType, ObjectOptional>::writeSet(
    SetWriteHelper& writer,
    VkDescriptorSet set,
    UpdateSpeed     spd,
    std::uint32_t   frameIndex,
    std::uint32_t   objectIndex
) {
    const vk::Buffer& buf = buffer->getBuffer(spd, frameIndex, objectIndex);

    VkDescriptorBufferInfo& bufferInfo = writer.getNewBufferInfo();
    bufferInfo.buffer                  = buf.getBuffer();
    bufferInfo.offset                  = 0;
    bufferInfo.range                   = buf.getSize();

    VkWriteDescriptorSet& setWrite = writer.getNewSetWrite(set);
    setWrite.dstBinding            = getBindingIndex();
    setWrite.pBufferInfo           = &bufferInfo;
    setWrite.descriptorType        = DescriptorType;

    if (getBindMode() == EntityBindMode::Bindless) {
        auto& tracker     = std::get<BindlessDescriptors>(boundBuffers);
        auto& bound       = spd == UpdateSpeed::Dynamic ? tracker.dynamicBuffers : tracker.staticBuffers;
        bound[frameIndex] = buf.getBuffer();
    }
    else {
        auto& tracker = std::get<BindfulDescriptors>(boundBuffers);
        auto& bound   = spd == UpdateSpeed::Dynamic ? tracker.dynamicObjectBuffers : tracker.staticObjectBuffers;
        if (bound.size() <= objectIndex) { bound.resize(objectIndex + 1, FrameBuffers{}); }
        bound[objectIndex][frameIndex] = buf.getBuffer();
    }
}

template<
    typename TShaderResource,
    sr::Key<TShaderResource> ResourceKey,
    sr::StoreKey             ResourceStore,
    VkDescriptorType         DescriptorType,
    bool                     ObjectOptional>
bool BufferBinding<TShaderResource, ResourceKey, ResourceStore, DescriptorType, ObjectOptional>::allocateObject(
    ecs::Entity entity,
    scene::Key  key
) {
    auto& av = key.updateFreq == UpdateSpeed::Dynamic ? allocatedDynamic : allocatedStatic;
    if (av.size() <= key.sceneId) { av.resize(key.sceneId + 1, false); }
    av[key.sceneId] = true;
    return buffer->allocateObject(entity, key);
}

template<
    typename TShaderResource,
    sr::Key<TShaderResource> ResourceKey,
    sr::StoreKey             ResourceStore,
    VkDescriptorType         DescriptorType,
    bool                     ObjectOptional>
void BufferBinding<TShaderResource, ResourceKey, ResourceStore, DescriptorType, ObjectOptional>::releaseObject(
    ecs::Entity entity,
    scene::Key  key
) {
    auto& av = key.updateFreq == UpdateSpeed::Dynamic ? allocatedDynamic : allocatedStatic;
    if (av.size() <= key.sceneId) { av[key.sceneId] = false; }
    return buffer->releaseObject(entity, key);
}

template<
    typename TShaderResource,
    sr::Key<TShaderResource> ResourceKey,
    sr::StoreKey             ResourceStore,
    VkDescriptorType         DescriptorType,
    bool                     ObjectOptional>
bool BufferBinding<TShaderResource, ResourceKey, ResourceStore, DescriptorType, ObjectOptional>::
    descriptorUpdateRequired(std::uint32_t frameIndex, UpdateSpeed spd, std::uint32_t objectIndex) const {
    const auto& av = spd == UpdateSpeed::Dynamic ? allocatedDynamic : allocatedStatic;
    if (av.size() <= objectIndex || !av[objectIndex]) { return false; }

    const auto& buf = buffer->getBuffer(spd, frameIndex, objectIndex);
    if (getBindMode() == ds::EntityBindMode::Bindless) {
        const auto& tracker = std::get<BindlessDescriptors>(boundBuffers);
        const auto& bound   = spd == UpdateSpeed::Dynamic ? tracker.dynamicBuffers : tracker.staticBuffers;
        return buf.getBuffer() != bound[frameIndex];
    }
    else {
        const auto& tracker = std::get<BindfulDescriptors>(boundBuffers);
        const auto& bound   = spd == UpdateSpeed::Dynamic ? tracker.dynamicObjectBuffers : tracker.staticObjectBuffers;
        if (bound.size() <= objectIndex) { return true; }
        return bound[objectIndex][frameIndex] != buf.getBuffer();
    }
}

} // namespace ds
} // namespace rc
} // namespace bl

#endif
