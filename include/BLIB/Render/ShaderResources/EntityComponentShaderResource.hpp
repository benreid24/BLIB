#ifndef BLIB_RENDER_DESCRIPTORS_ENTITYCOMPONENTSHADERINPUT_HPP
#define BLIB_RENDER_DESCRIPTORS_ENTITYCOMPONENTSHADERINPUT_HPP

#include <BLIB/ECS.hpp>
#include <BLIB/Engine/HeaderHelpers.hpp>
#include <BLIB/Render/Buffers/BufferDoubleHostVisibleSourced.hpp>
#include <BLIB/Render/Buffers/BufferSingleDeviceLocalSourced.hpp>
#include <BLIB/Render/Config/Constants.hpp>
#include <BLIB/Render/Config/Limits.hpp>
#include <BLIB/Render/ShaderResources/BufferShaderResource.hpp>
#include <BLIB/Render/ShaderResources/EntityDirtyRangeTracker.hpp>
#include <BLIB/Render/Vulkan/PerFrame.hpp>
#include <BLIB/Render/Vulkan/VulkanLayer.hpp>
#include <BLIB/Vulkan.hpp>
#include <functional>
#include <vector>

namespace bl
{
namespace rc
{
namespace sr
{
/**
 * @brief Generic class to provide per-object storage for descriptor set components
 *
 * @tparam TCom The component type in the ECS
 * @tparam TPayload The data type in the descriptor set
 * @tparam TDynamicStorage The buffer to use for dynamic objects
 * @tparam TStaticStorage The buffer to use for static objects
 * @ingroup Renderer
 */
template<
    typename TCom,
    typename TPayload,
    typename TDynamicStorage = buf::BufferDoubleHostVisibleSourced<TPayload>,
    typename TStaticStorage  = buf::BufferSingleDeviceLocalSourcedSSBO<TPayload>>
class EntityComponentShaderResource : public BufferShaderResource {
public:
    static constexpr ds::EntityBindMode     EntityBindMode = ds::EntityBindMode::Bindless;
    static constexpr ds::SpeedBucketSetting SpeedBindMode  = ds::SpeedBucketSetting::RebindForNewSpeed;

    /**
     * @brief Creates a new component backed shader input
     */
    EntityComponentShaderResource();

    /**
     * @brief Frees resources
     */
    virtual ~EntityComponentShaderResource() = default;

    /**
     * @brief Creates storage buffers
     *
     * @param engine The game engine instance
     * @param owner The owner of the resource
     */
    virtual void init(engine::Engine& engine, RenderTarget& owner) override;

    /**
     * @brief Releases resources
     */
    virtual void cleanup() override;

    /**
     * @brief Ensures storage capacity and links the component to this buffer
     *
     * @param entity The entity to link
     * @param key The scene id of the new entity
     * @return True if the component was able to be linked, false otherwise
     */
    virtual bool allocateObject(ecs::Entity entity, scene::Key key) override;

    /**
     * @brief Unlinks the component from this buffer
     *
     * @param entity The entity to unlink
     * @param key The scene key
     */
    virtual void releaseObject(ecs::Entity entity, scene::Key key) override;

    /**
     * @brief Flushes underlying buffers for changed components
     */
    virtual void performTransfer() override;

    /**
     * @brief Performs the copy from ECS components to renderer buffers
     */
    virtual void copyFromSource() override;

    /**
     * @brief Returns a reference to the underlying dynamic buffer
     */
    TDynamicStorage& getDynamicBuffer();

    /**
     * @brief Returns a reference to the underlying static buffer
     */
    TStaticStorage& getStaticBuffer();

    /**
     * @brief Returns true if the dynamic descriptor sets need to be updated this frame
     */
    virtual bool dynamicDescriptorUpdateRequired() const override;

    /**
     * @brief Returns true if the static descriptor sets need to be updated this frame
     */
    virtual bool staticDescriptorUpdateRequired() const override;

    /**
     * @brief Returns the buffer to bind for the given update speed and frame index. Ignores object index
     *
     * @param speed The update speed of the requested buffer
     * @param frameIndex The frame index of the requested buffer
     * @param objectSceneIndex Ignored
     * @return A reference to the buffer to bind for the given permutation of parameters
     */
    virtual vk::Buffer& getBuffer(UpdateSpeed speed, std::uint32_t frameIndex, std::uint32_t objectSceneIndex) override;

private:
    ecs::Registry*          registry;
    std::vector<TCom*>      srcStaticComponents;
    std::vector<TCom*>      srcDynamicComponents;
    TDynamicStorage         dynamicBuffer;
    TStaticStorage          staticBuffer;
    EntityDirtyRangeTracker dirtyTracker;
    std::uint8_t            dynamicRefresh;
    std::uint8_t            staticRefresh;
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

template<typename TCom, typename TPayload, typename TDynamicStorage, typename TStaticStorage>
EntityComponentShaderResource<TCom, TPayload, TDynamicStorage, TStaticStorage>::EntityComponentShaderResource()
: dynamicRefresh(0x1 << cfg::Limits::MaxConcurrentFrames)
, staticRefresh(0x1 << cfg::Limits::MaxConcurrentFrames) {}

template<typename TCom, typename TPayload, typename TDynamicStorage, typename TStaticStorage>
void EntityComponentShaderResource<TCom, TPayload, TDynamicStorage, TStaticStorage>::init(
    engine::Engine& engine,
    RenderTarget&
) {
    registry = &engine::HeaderHelpers::getRegistry(engine);
    dynamicBuffer.create(engine::HeaderHelpers::getRenderer(engine), cfg::Constants::DefaultSceneObjectCapacity);
    staticBuffer.create(engine::HeaderHelpers::getRenderer(engine), cfg::Constants::DefaultSceneObjectCapacity);
    dynamicBuffer.transferEveryFrame();
    srcDynamicComponents.reserve(cfg::Constants::DefaultSceneObjectCapacity);
    srcStaticComponents.reserve(cfg::Constants::DefaultSceneObjectCapacity);
}

template<typename TCom, typename TPayload, typename TDynamicStorage, typename TStaticStorage>
void EntityComponentShaderResource<TCom, TPayload, TDynamicStorage, TStaticStorage>::cleanup() {
    // handled by destructors
}

template<typename TCom, typename TPayload, typename TDynamicStorage, typename TStaticStorage>
bool EntityComponentShaderResource<TCom, TPayload, TDynamicStorage, TStaticStorage>::allocateObject(
    ecs::Entity entity,
    scene::Key  key
) {
    TCom* component = registry->getComponent<TCom>(entity);
    if (!component) { return false; }

    component->link(&dirtyTracker, key);
    dirtyTracker.markObjectDirty(key);

    if (key.updateFreq == UpdateSpeed::Dynamic) {
        if (dynamicBuffer.ensureSize(key.sceneId + 1)) { dynamicRefresh = 0x1 << cfg::Limits::MaxConcurrentFrames; }

        if (srcDynamicComponents.size() <= key.sceneId) { srcDynamicComponents.resize(key.sceneId + 1, nullptr); }
        srcDynamicComponents[key.sceneId] = component;
    }
    else {
        if (staticBuffer.ensureSize(key.sceneId + 1)) { staticRefresh = 0x1 << cfg::Limits::MaxConcurrentFrames; }
        if (srcStaticComponents.size() <= key.sceneId) { srcStaticComponents.resize(key.sceneId + 1, nullptr); }
        srcStaticComponents[key.sceneId] = component;
    }

    return true;
}

template<typename TCom, typename TPayload, typename TDynamicStorage, typename TStaticStorage>
void EntityComponentShaderResource<TCom, TPayload, TDynamicStorage, TStaticStorage>::releaseObject(
    ecs::Entity entity,
    scene::Key  key
) {
    TCom* component = registry->getComponent<TCom>(entity);
    if (component) {
        component->unlink();
        auto& src        = key.updateFreq == UpdateSpeed::Dynamic ? srcDynamicComponents : srcStaticComponents;
        src[key.sceneId] = nullptr;
    }
}

template<typename TCom, typename TPayload, typename TDynamicStorage, typename TStaticStorage>
void EntityComponentShaderResource<TCom, TPayload, TDynamicStorage, TStaticStorage>::performTransfer() {
    if (dirtyTracker.dirtyStaticRange().size > 0) {
        staticBuffer.markDirty(dirtyTracker.dirtyStaticRange().start, dirtyTracker.dirtyStaticRange().size);
        staticBuffer.queueTransfer();
    }
    if (dirtyTracker.dirtyDynamicRange().size > 0) {
        dynamicBuffer.markDirty(dirtyTracker.dirtyDynamicRange().start, dirtyTracker.dirtyDynamicRange().size);
    }
    dirtyTracker.reset();
    dynamicRefresh = dynamicRefresh >> 1;
    staticRefresh  = staticRefresh >> 1;
}

template<typename TCom, typename TPayload, typename TDynamicStorage, typename TStaticStorage>
void EntityComponentShaderResource<TCom, TPayload, TDynamicStorage, TStaticStorage>::copyFromSource() {
    const util::DirtyRange& dirtyDynamic = dirtyTracker.dirtyDynamicRange();
    const util::DirtyRange& dirtyStatic  = dirtyTracker.dirtyStaticRange();

    for (unsigned int i = 0; i < dirtyDynamic.size; i++) {
        TCom* com = srcDynamicComponents[dirtyDynamic.start + i];
        if (com && com->isDirty()) {
            auto& payload     = dynamicBuffer[com->getSceneKey().sceneId];
            using PayloadType = std::remove_reference_t<decltype(payload)>;
            com->template refresh<PayloadType>(payload);
        }
    }
    for (unsigned int i = 0; i < dirtyStatic.size; i++) {
        TCom* com = srcStaticComponents[dirtyStatic.start + i];
        if (com && com->isDirty()) {
            auto& payload     = staticBuffer[com->getSceneKey().sceneId];
            using PayloadType = std::remove_reference_t<decltype(payload)>;
            com->template refresh<PayloadType>(payload);
        }
    }
}

template<typename TCom, typename TPayload, typename TDynamicStorage, typename TStaticStorage>
TDynamicStorage& EntityComponentShaderResource<TCom, TPayload, TDynamicStorage, TStaticStorage>::getDynamicBuffer() {
    return dynamicBuffer;
}

template<typename TCom, typename TPayload, typename TDynamicStorage, typename TStaticStorage>
TStaticStorage& EntityComponentShaderResource<TCom, TPayload, TDynamicStorage, TStaticStorage>::getStaticBuffer() {
    return staticBuffer;
}

template<typename TCom, typename TPayload, typename TDynamicStorage, typename TStaticStorage>
bool EntityComponentShaderResource<TCom, TPayload, TDynamicStorage, TStaticStorage>::
    dynamicDescriptorUpdateRequired() const {
    return dynamicRefresh != 0;
}

template<typename TCom, typename TPayload, typename TDynamicStorage, typename TStaticStorage>
bool EntityComponentShaderResource<TCom, TPayload, TDynamicStorage, TStaticStorage>::
    staticDescriptorUpdateRequired() const {
    return staticRefresh != 0;
}

template<typename TCom, typename TPayload, typename TDynamicStorage, typename TStaticStorage>
vk::Buffer& EntityComponentShaderResource<TCom, TPayload, TDynamicStorage, TStaticStorage>::getBuffer(
    UpdateSpeed   speed,
    std::uint32_t frameIndex,
    std::uint32_t
) {
    if (speed == UpdateSpeed::Dynamic) { return dynamicBuffer.getBuffer(frameIndex); }
    else { return staticBuffer.getBuffer(frameIndex); }
}

} // namespace sr
} // namespace rc
} // namespace bl

#endif
