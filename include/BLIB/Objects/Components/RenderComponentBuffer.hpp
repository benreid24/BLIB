#ifndef BLIB_OBJECTS_COMPONENT_RENDERCOMPONENTBUFFER_HPP
#define BLIB_OBJECTS_COMPONENT_RENDERCOMPONENTBUFFER_HPP

#include <BLIB/ECS/Entity.hpp>
#include <BLIB/ECS/Registry.hpp>
#include <BLIB/Render/Components/DrawableBase.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
class InstanceGroup;

template<typename TBuffer>
class RenderComponentBuffer;

namespace detail
{
class RenderComponentBufferBase {
public:
    RenderComponentBufferBase(InstanceGroup& me);

    virtual ~RenderComponentBufferBase() = default;

protected:
    virtual void createBuffer(ecs::Registry& registry, ecs::Entity entity, std::uint32_t instanceCountHint) = 0;
    virtual void automaticallySyncInstanceCount(rc::rcom::DrawableBase* drawable)                           = 0;

private:
    RenderComponentBufferBase* next;

    friend class InstanceGroup;
};

template<typename TBuffer>
class RenderComponentBufferHolder : public detail::RenderComponentBufferBase {
public:
    RenderComponentBufferHolder() = delete;

    RenderComponentBufferHolder(InstanceGroup& me)
    : RenderComponentBufferBase(me)
    , buffer(nullptr) {}

    virtual ~RenderComponentBufferHolder() = default;

    TBuffer* getBuffer() { return buffer; }

    const TBuffer* getBuffer() const { return buffer; }

private:
    TBuffer* buffer;

    virtual void createBuffer(ecs::Registry& registry, ecs::Entity entity, std::uint32_t instanceCountHint) override {
        buffer = registry.emplaceComponent<TBuffer>(entity, instanceCountHint);
        buffer->addInstanceFromEntity(registry, entity, true);
    }

    virtual void automaticallySyncInstanceCount(rc::rcom::DrawableBase* drawable) override {
        if (buffer && drawable) { buffer->syncInstanceCount(*drawable); }
    }

    friend class RenderComponentBuffer<TBuffer>;
};

} // namespace detail

/**
 * @brief Base class for objects that provide renderer buffers backed by ECS components. Typically used for instanced
 *        rendering
 *
 * @tparam TBuffer The ECS buffer type. Must be a specialization of com::RenderComponentBuffer
 * @ingroup Objects
 */
template<typename TBuffer>
class RenderComponentBuffer {
public:
    /**
     * @brief Deleted
     */
    RenderComponentBuffer() = delete;

    /**
     * @brief Deleted
     */
    RenderComponentBuffer(const RenderComponentBuffer&) = delete;

    /**
     * @brief Does nothing
     */
    RenderComponentBuffer(InstanceGroup& me)
    : bufferHolder(me) {}

    /**
     * @brief Does nothing
     */
    virtual ~RenderComponentBuffer() = default;

    /**
     * @brief Returns the underlying ECS buffer component
     */
    TBuffer* getBuffer() { return bufferHolder.getBuffer(); }

    /**
     * @brief Returns the underlying ECS buffer component
     */
    const TBuffer* getBuffer() const { return bufferHolder.getBuffer(); }

private:
    detail::RenderComponentBufferHolder<TBuffer> bufferHolder;
};

} // namespace bcom
} // namespace obj
} // namespace bl

#endif
