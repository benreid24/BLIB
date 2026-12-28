#ifndef BLIB_RENDER_SHADERRESOURCES_BINDFULENTITYBUFFERSHADERRESOURCE_HPP
#define BLIB_RENDER_SHADERRESOURCES_BINDFULENTITYBUFFERSHADERRESOURCE_HPP

#include <BLIB/Render/Buffers/BufferDoubleHostVisibleSourced.hpp>
#include <BLIB/Render/Buffers/BufferSingleDeviceLocalSourced.hpp>
#include <BLIB/Render/ShaderResources/BufferShaderResource.hpp>
#include <BLIB/Render/ShaderResources/EntityDirtyRangeTracker.hpp>

namespace bl
{
namespace rc
{
namespace sr
{
namespace detail
{
template<typename TComponent, typename TBufferPayload>
concept ComponentBuffer =
    requires(TComponent com, const TComponent constCom, sr::EntityDirtyRangeTracker* tracker, scene::Key key) {
        { constCom.getSize() } -> std::convertible_to<std::size_t>;
        { com.link(tracker, key) } -> std::same_as<void>;
        { com.unlink() } -> std::same_as<void>;
        static_cast<void (TComponent::*)(std::span<TBufferPayload>&)>(&TComponent::refresh);
        static_cast<std::span<const TBufferPayload> (TComponent::*)() const>(&TComponent::getFullSpan);
    };
} // namespace detail

template<
    typename TComponent,
    typename TBufferPayload  = typename TComponent::TBufferPayload,
    typename TDynamicStorage = buf::BufferDoubleHostVisibleSourced<TBufferPayload>,
    typename TStaticStorage  = buf::BufferSingleDeviceLocalSourcedSSBO<TBufferPayload>>
class BindfulEntityBufferShaderResource : public BufferShaderResource {
    static_assert(
        detail::ComponentBuffer<TComponent, TBufferPayload>,
        "TComponent must implement the required interface"
    );

public:
    using ComponentRefreshPayload = std::span<TBufferPayload>;

    static constexpr ds::EntityBindMode     EntityBindMode = ds::EntityBindMode::Bindful;
    static constexpr ds::SpeedBucketSetting SpeedBindMode  = ds::SpeedBucketSetting::SpeedAgnostic;

    /**
     * @brief Creates the instance buffer shader resource
     */
    BindfulEntityBufferShaderResource();

    /**
     * @brief Frees resources
     */
    virtual ~BindfulEntityBufferShaderResource() = default;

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
     * @brief Returns the buffer to bind for the given update speed and frame index. Ignores object index
     *
     * @param speed The update speed of the requested buffer
     * @param frameIndex The frame index of the requested buffer
     * @param objectSceneIndex Ignored
     * @return A reference to the buffer to bind for the given permutation of parameters
     */
    virtual const vk::Buffer& getBuffer(
        UpdateSpeed   speed,
        std::uint32_t frameIndex,
        std::uint32_t objectSceneIndex
    ) const override;

    /**
     * @brief Returns Bindful
     */
    virtual ds::EntityBindMode getBindMode() const override { return ds::EntityBindMode::Bindful; }

    /**
     * @brief Returns SpeedAgnostic
     */
    virtual ds::SpeedBucketSetting getSpeedMode() const override { return ds::SpeedBucketSetting::SpeedAgnostic; }

private:
    template<UpdateSpeed Speed>
    struct Slot {
        using TBuffer = std::conditional_t<Speed == UpdateSpeed::Dynamic, TDynamicStorage, TStaticStorage>;

        TComponent*              sourceComponent;
        std::unique_ptr<TBuffer> buffer;
        bool                     needsFullCopy;

        Slot()
        : sourceComponent(nullptr)
        , needsFullCopy(true) {}

        void init(Renderer& renderer, TComponent* component) {
            sourceComponent = component;
            buffer          = std::make_unique<TBuffer>();
            buffer->create(renderer, sourceComponent->getSize());
            needsFullCopy = true;
        }

        void reset() {
            if (sourceComponent) { sourceComponent->unlink(); }
            sourceComponent = nullptr;
            buffer.reset();
        }

        void copyFromSource() {
            if (!sourceComponent || !buffer) { return; }

            if (buffer->getSize() != sourceComponent->getSize()) {
                needsFullCopy |= buffer->ensureSize(sourceComponent->getSize());
            }

            // TODO - we have competing concepts of span vs dirty range. span is not enough, nor is dirty range.
            //        - need to think through proper interface and design
        }

        void performTransfer() {
            if (!sourceComponent || !buffer) { return; }
        }
    };

    Renderer*                               renderer;
    ecs::Registry*                          registry;
    EntityDirtyRangeTracker                 dirtyTracker;
    std::vector<Slot<UpdateSpeed::Static>>  staticSlots;
    std::vector<Slot<UpdateSpeed::Dynamic>> dynamicSlots;
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

template<typename TComponent, typename TBufferPayload, typename TDynamicStorage, typename TStaticStorage>
BindfulEntityBufferShaderResource<TComponent, TBufferPayload, TDynamicStorage, TStaticStorage>::
    BindfulEntityBufferShaderResource() {}

template<typename TComponent, typename TBufferPayload, typename TDynamicStorage, typename TStaticStorage>
void BindfulEntityBufferShaderResource<TComponent, TBufferPayload, TDynamicStorage, TStaticStorage>::init(
    engine::Engine& engine,
    RenderTarget&
) {
    renderer = &engine::HeaderHelpers::getRenderer(engine);
    registry = &engine::HeaderHelpers::getRegistry(engine);
    dynamicSlots.reserve(cfg::Constants::DefaultSceneObjectCapacity);
    staticSlots.reserve(cfg::Constants::DefaultSceneObjectCapacity);
}

template<typename TComponent, typename TBufferPayload, typename TDynamicStorage, typename TStaticStorage>
void BindfulEntityBufferShaderResource<TComponent, TBufferPayload, TDynamicStorage, TStaticStorage>::cleanup() {
    for (auto& slot : dynamicSlots) {
        if (slot.sourceComponent) { slot.sourceComponent->unlink(); }
    }
    for (auto& slot : staticSlots) {
        if (slot.sourceComponent) { slot.sourceComponent->unlink(); }
    }
}

template<typename TComponent, typename TBufferPayload, typename TDynamicStorage, typename TStaticStorage>
bool BindfulEntityBufferShaderResource<TComponent, TBufferPayload, TDynamicStorage, TStaticStorage>::allocateObject(
    ecs::Entity entity,
    scene::Key  key
) {
    TComponent* com = registry->getComponent<TComponent>(entity);
    if (!com) { return false; }

    com->link(&dirtyTracker, key);
    dirtyTracker.markObjectDirty(key);

    const auto alloc = [this, entity, key, com](auto& slots) {
        if (slots.size() <= key.sceneId) { slots.resize(key.sceneId + 1); }

        auto& slot = slots[key.sceneId];
        BL_ASSERT(slot.sourceComponent == nullptr, "Slot already allocated");
        slot.init(*renderer, com);
    };

    alloc(key.updateFreq == UpdateSpeed::Dynamic ? dynamicSlots : staticSlots);
    return true;
}

template<typename TComponent, typename TBufferPayload, typename TDynamicStorage, typename TStaticStorage>
void BindfulEntityBufferShaderResource<TComponent, TBufferPayload, TDynamicStorage, TStaticStorage>::releaseObject(
    ecs::Entity entity,
    scene::Key  key
) {
    TComponent* com = registry->getComponent<TComponent>(entity);
    if (com) { return com->unlink(); }

    const auto release = [this, key](auto& slots) {
        if (slots.size() <= key.sceneId) { return; }

        auto& slot = slots[key.sceneId];
        slot.reset();
    };
}

template<typename TComponent, typename TBufferPayload, typename TDynamicStorage, typename TStaticStorage>
void BindfulEntityBufferShaderResource<TComponent, TBufferPayload, TDynamicStorage, TStaticStorage>::performTransfer() {
    for (unsigned int i = dirtyTracker.dirtyDynamic.start;
         i < dirtyTracker.dirtyDynamic.start + dirtyTracker.dirtyDynamic.size;
         ++i) {
        dynamicSlots[i].performTransfer();
    }
    for (unsigned int i = dirtyTracker.dirtyStatic.start;
         i < dirtyTracker.dirtyStatic.start + dirtyTracker.dirtyStatic.size;
         ++i) {
        staticSlots[i].performTransfer();
    }
    dirtyTracker.reset();
}

template<typename TComponent, typename TBufferPayload, typename TDynamicStorage, typename TStaticStorage>
void BindfulEntityBufferShaderResource<TComponent, TBufferPayload, TDynamicStorage, TStaticStorage>::copyFromSource() {
    for (unsigned int i = dirtyTracker.dirtyDynamic.start;
         i < dirtyTracker.dirtyDynamic.start + dirtyTracker.dirtyDynamic.size;
         ++i) {
        dynamicSlots[i].copyFromSource();
    }
    for (unsigned int i = dirtyTracker.dirtyStatic.start;
         i < dirtyTracker.dirtyStatic.start + dirtyTracker.dirtyStatic.size;
         ++i) {
        staticSlots[i].copyFromSource();
    }
}

template<typename TComponent, typename TBufferPayload, typename TDynamicStorage, typename TStaticStorage>
const vk::Buffer& BindfulEntityBufferShaderResource<TComponent, TBufferPayload, TDynamicStorage, TStaticStorage>::
    getBuffer(UpdateSpeed speed, std::uint32_t frameIndex, std::uint32_t objectSceneIndex) const {
    if (speed == UpdateSpeed::Dynamic) {
        const auto& slot = dynamicSlots[objectSceneIndex];
        if (slot.buffer) { return slot->getBuffer(frameIndex); }
    }
    else {
        const auto& slot = staticSlots[objectSceneIndex];
        if (slot.buffer) { return slot->getBuffer(frameIndex); }
    }

    // TODO - Can we get here in a valid path?
    BL_ASSERT(false, "Invalid object index for buffer binding");
}

} // namespace sr
} // namespace rc
} // namespace bl

#endif
