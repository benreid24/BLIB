#ifndef BLIB_RENDER_SHADERRESOURCES_INSTANCEBUFFERSHADERRESOURCE_HPP
#define BLIB_RENDER_SHADERRESOURCES_INSTANCEBUFFERSHADERRESOURCE_HPP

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
template<
    typename TInstanceBuffer,
    typename TDynamicStorage = buf::BufferDoubleHostVisibleSourced<typename TInstanceBuffer::InstancePayloadType>,
    typename TStaticStorage  = buf::BufferSingleDeviceLocalSourcedSSBO<typename TInstanceBuffer::InstancePayloadType>>
class InstanceBufferShaderResource : public BufferShaderResource {
public:
    static constexpr ds::EntityBindMode     EntityBindMode = ds::EntityBindMode::Bindful;
    static constexpr ds::SpeedBucketSetting SpeedBindMode  = ds::SpeedBucketSetting::RebindForNewSpeed;

    /**
     * @brief Creates the instance buffer shader resource
     */
    InstanceBufferShaderResource();

    /**
     * @brief Frees resources
     */
    virtual ~InstanceBufferShaderResource() = default;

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
     * @brief Marks the given object dirty in order to sync its buffer on the next frame
     *
     * @param key The key of the entity whose buffer is dirty
     */
    virtual void markObjectDirty(scene::Key key) override;

    /**
     * @brief Flushes underlying buffers for changed components
     */
    virtual void performTransfer() override;

    /**
     * @brief Performs the copy from ECS components to renderer buffers
     */
    virtual void copyFromSource() override;

    /**
     * @brief Returns true if the dynamic descriptor sets need to be updated this frame
     */
    virtual bool dynamicDescriptorUpdateRequired() const override;

    /**
     * @brief Returns true if the static descriptor sets need to be updated this frame
     */
    virtual bool staticDescriptorUpdateRequired() const override;

    /**
     * @brief Returns a reference to the underlying dynamic buffer for the given scene object
     *
     * @param key The scene key of the object to get the buffer for
     * @return A pointer to the dynamic buffer for the object, or nullptr if not found or storage mismatch
     */
    TDynamicStorage* getDynamicBuffer(scene::Key key);

    /**
     * @brief Returns a reference to the underlying static buffer for the given scene object
     *
     * @param key The scene key of the object to get the buffer for
     * @return A pointer to the static buffer for the object, or nullptr if not found or storage mismatch
     */
    TStaticStorage* getStaticBuffer(scene::Key key);

private:
    struct Slot {
        UpdateSpeed                      speed;
        std::unique_ptr<TStaticStorage>  staticBuffer;
        std::unique_ptr<TDynamicStorage> dynamicBuffer;
        std::uint8_t                     descriptorRefresh;

        void ensureSize(std::uint32_t n);
        void copyFromSource();
        void performTransfer();
    };
};

} // namespace sr
} // namespace rc
} // namespace bl

#endif
