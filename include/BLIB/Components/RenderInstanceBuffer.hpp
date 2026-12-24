#ifndef BLIB_COMPONENTS_RENDERINSTANCEBUFFER_HPP
#define BLIB_COMPONENTS_RENDERINSTANCEBUFFER_HPP

#include <BLIB/ECS/Entity.hpp>
#include <BLIB/ECS/Traits/AliasesBase.hpp>
#include <BLIB/Render/Components/ShaderResourceComponentBase.hpp>
#include <BLIB/Render/Scenes/Key.hpp>
#include <BLIB/Render/ShaderResources/EntityComponentShaderResourceBase.hpp>
#include <BLIB/Util/DirtyRange.hpp>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace bl
{
namespace ecs
{
class Registry;
}

namespace com
{
/**
 * @brief Helper class to allow existing shader resource components to contribute to instanced drawing buffers
 *
 * @tparam TInstancePayload The instance buffer payload for the instanced object
 * @tparam TComponent The ECS component that populates a member of the buffer
 * @tparam TPayload The member type in the instance buffer that gets populated
 * @tparam Member A pointer to the member in the instance buffer to populate
 * @ingroup Components
 */
template<typename TInstancePayload, typename TComponent, typename TPayload, TPayload TInstancePayload::* Member>
struct RenderInstanceComponent {
    static_assert(
        std::is_base_of_v<rc::rcom::priv::ShaderResourceComponentPayloadBase<TComponent, TPayload>, TComponent>,
        "TComponent must inherit from ShaderResourceComponentBase"
    );

    using ComponentType = TComponent;

    TComponent* component;

    /**
     * @brief Initializes the component
     */
    RenderInstanceComponent()
    : component(nullptr) {}

    /**
     * @brief Links the instanced component to the owning instance buffer component
     *
     * @param owner The owning instance buffer component
     * @param key The instance-local scene key of the instanced object
     */
    void link(void* owner, rc::scene::Key key) {
        if (component) { component->link(owner, key); }
    }

    /**
     * @brief Unlinkes the instanced component from the owning instance buffer component
     */
    void unlink() {
        if (component) { component->unlink(); }
    }

    /**
     * @brief Returns true if the component has been modified since the last refresh
     */
    bool isDirty() const { return component ? component->isDirty() : false; }

    /**
     * @brief Refreshes the instance buffer payload from the component
     *
     * @param instance The instance buffer payload to refresh
     */
    void refresh(TInstancePayload& instance) {
        if (component) { component->refresh(getPayload(instance)); }
    }

    /**
     * @brief Returns a reference to the payload member in the instance buffer
     *
     * @param instance The instance buffer payload to get the member from
     * @return A reference to the payload member
     */
    static TPayload& getPayload(TInstancePayload& instance) { return instance.*Member; }
};

namespace detail
{
template<typename T, typename TInstancePayload>
concept IsRenderInstanceComponent = requires(TInstancePayload& instance) { T::getPayload(instance); };

struct RenderInstanceBufferBase {
    virtual void removeInstanceByEntity(ecs::Entity entity) = 0;
};

template<typename TInstancePayload>
using RenderInstanceBufferCopy = std::span<TInstancePayload>;

} // namespace detail

/**
 * @brief Buffer storage component for instanced rendering
 *
 * @tparam TInstancePayload The payload in the buffer for each instanced object
 * @tparam ...TComponents The ECS components that populate the instance buffer payload
 * @ingroup Components
 */
template<typename TInstancePayload, typename... TComponents>
class RenderInstanceBuffer
: public detail::RenderInstanceBufferBase
, public rc::sr::EntityComponentShaderResourceBase
, public ecs::trait::AliasesBase<detail::RenderInstanceBufferBase>
, public rc::rcom::ShaderResourceComponentBase<
      RenderInstanceBuffer<TInstancePayload, TComponents...>,
      detail::RenderInstanceBufferCopy<TInstancePayload>> {
    static_assert(
        (IsRenderInstanceComponent<TComponents, TInstancePayload> && ...),
        "All TComponents must be RenderInstanceComponent types"
    );

public:
    /**
     * @brief Creates a new instance buffer component
     *
     * @param sizeHint The expected number of instances to be stored in the buffer
     */
    RenderInstanceBuffer(std::size_t sizeHint = 0);

    /**
     * @brief Destroys the instance buffer component
     */
    ~RenderInstanceBuffer();

    /**
     * @brief Adds a new instance to the buffer for manual control. References may be invalidated
     *
     * @param instance The instance payload to add
     * @return A reference to the added instance payload
     */
    TInstancePayload& addInstance(TInstancePayload&& instance);

    /**
     * @brief Adds a new instance to the buffer from an ECS entity. The entity must have all required components
     *
     * @param registry The ECS registry to use for component lookup
     * @param entity The ECS entity to add
     * @return True if the instance was added, false otherwise
     */
    bool addInstanceFromEntity(ecs::Registry& registry, ecs::Entity entity);

    /**
     * @brief Gets the number of instances in the buffer
     *
     * @return The number of instances
     */
    std::size_t getInstanceCount() const;

    /**
     * @brief Returns a reference to the instance payload at the given index
     *
     * @param index The index of the instance payload to return
     * @return A reference to the instance payload
     */
    TInstancePayload& operator[](std::size_t index);

    /**
     * @brief Returns a reference to the instance payload at the given index
     *
     * @param index The index of the instance payload to return
     * @return A reference to the instance payload
     */
    const TInstancePayload& operator[](std::size_t index) const;

    /**
     * @brief Removes the instance at the given index from the buffer
     *
     * @param index The index of the instance to remove
     */
    void removeInstance(std::size_t index);

    /**
     * @brief Removes the instance associated with the given ECS entity from the buffer
     *
     * @param entity The ECS entity whose instance should be removed
     */
    virtual void removeInstanceByEntity(ecs::Entity entity) override;

    /**
     * @brief Marks the instance at the given index as dirty, indicating it needs to be updated
     *
     * @param index The index of the instance to mark as dirty
     */
    void markInstanceDirty(std::size_t index);

private:
    struct InstanceMetadata {
        InstanceMetadata()
        : entity(ecs::InvalidEntity)
        , instanceIndex(std::numeric_limits<std::uint32_t>::max())
        , components() {}

        InstanceMetadata(ecs::Registry& registry, ecs::Entity entity, std::uint32_t index);

        ecs::Entity                entity;
        std::uint32_t              instanceIndex;
        std::tuple<TComponents...> components;
    };

    std::vector<TInstancePayload>                  instanceData;
    std::vector<InstanceMetadata>                  instanceMetadata;
    std::unordered_map<ecs::Entity, std::uint32_t> entityToInstanceIndex;

    virtual void refreshShaderPayload(detail::RenderInstanceBufferCopy<TInstancePayload>& payload) override;
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

template<typename TInstancePayload, typename... TComponents>
RenderInstanceBuffer<TInstancePayload, TComponents...>::RenderInstanceBuffer(std::size_t sizeHint) {
    instanceData.reserve(sizeHint);
    instanceMetadata.reserve(sizeHint);
}

template<typename TInstancePayload, typename... TComponents>
RenderInstanceBuffer<TInstancePayload, TComponents...>::~RenderInstanceBuffer() {
    for (auto& metadata : instanceMetadata) {
        std::apply([](auto&... component) { (component.unlink(), ...); }, metadata.components);
    }
}

template<typename TInstancePayload, typename... TComponents>
TInstancePayload& RenderInstanceBuffer<TInstancePayload, TComponents...>::addInstance(TInstancePayload&& instance) {
    TInstancePayload& newInstance = instanceData.emplace_back(std::move(instance));
    instanceMetadata.emplace_back();
    markInstanceDirty(instanceData.size() - 1);
    return newInstance;
}

template<typename TInstancePayload, typename... TComponents>
bool RenderInstanceBuffer<TInstancePayload, TComponents...>::addInstanceFromEntity(
    ecs::Registry& registry,
    ecs::Entity    entity
) {
    TInstancePayload&     newInstance = instanceData.emplace_back();
    InstanceMetadata&     metadata    = instanceMetadata.emplace_back(registry, entity, instanceData.size() - 1);
    const rc::UpdateSpeed speed       = this->getSceneKey().updateFreq;
    std::apply(
        [&metadata, speed](auto&... component) {
            (component.link(this, rc::scene::Key(speed, metadata.instanceIndex)), ...);
        },
        metadata.components
    );
    std::apply([&newInstance](auto&... component) { (component.refresh(newInstance), ...); }, metadata.components);
    markInstanceDirty(instanceData.size() - 1);
    return false;
}

template<typename TInstancePayload, typename... TComponents>
std::size_t RenderInstanceBuffer<TInstancePayload, TComponents...>::getInstanceCount() const {
    return instanceData.size();
}

template<typename TInstancePayload, typename... TComponents>
TInstancePayload& RenderInstanceBuffer<TInstancePayload, TComponents...>::operator[](std::size_t index) {
    markInstanceDirty(index);
    return instanceData[index];
}

template<typename TInstancePayload, typename... TComponents>
const TInstancePayload& RenderInstanceBuffer<TInstancePayload, TComponents...>::operator[](std::size_t index) const {
    return instanceData[index];
}

template<typename TInstancePayload, typename... TComponents>
void RenderInstanceBuffer<TInstancePayload, TComponents...>::removeInstance(std::size_t index) {
    if (index >= instanceData.size()) { return; }

    if (instanceData.size() > 1) {
        const auto it = entityToInstanceIndex.find(instanceMetadata[index].entity);
        if (it != entityToInstanceIndex.end()) { entityToInstanceIndex.erase(it); }

        if (instanceData.size() - 1 != index) {
            std::swap(instanceData[index], instanceData.back());
            std::swap(instanceMetadata[index], instanceMetadata.back());
            entityToInstanceIndex[instanceMetadata[index].entity] = index;
            instanceMetadata[index].instanceIndex                 = index;
            std::apply(
                [this, index](auto&... component) {
                    (component.link(this, rc::scene::Key(this->getSceneKey().updateFreq, index)), ...);
                },
                instanceMetadata[index].components
            );
        }

        instanceData.pop_back();
        instanceMetadata.pop_back();
    }
    else {
        instanceData.clear();
        instanceMetadata.clear();
        entityToInstanceIndex.clear();
    }
}

template<typename TInstancePayload, typename... TComponents>
void RenderInstanceBuffer<TInstancePayload, TComponents...>::removeInstanceByEntity(ecs::Entity entity) {
    const auto it = entityToInstanceIndex.find(entity);
    if (it != entityToInstanceIndex.end()) { removeInstance(it->second); }
}

template<typename TInstancePayload, typename... TComponents>
void RenderInstanceBuffer<TInstancePayload, TComponents...>::markInstanceDirty(std::size_t index) {
    dirtyStatic.markDirty(index, 1);
    this->markDirty(); // signals to shader resource that we need a copy
}

template<typename TInstancePayload, typename... TComponents>
void RenderInstanceBuffer<TInstancePayload, TComponents...>::refreshShaderPayload(
    detail::RenderInstanceBufferCopy<TInstancePayload>& payload
) {
    util::DirtyRange range = dirtyStatic;
    range.combine(dirtyDynamic);

    // per frame dirty range is handled in the buffers themselves
    dirtyStatic.reset();
    dirtyDynamic.reset();

    for (unsigned int i = range.start; i < range.size; ++i) {
        auto& payload = instanceData[i];
        std::apply(
            [&payload](auto&... component) { (component.refresh(payload), ...); },
            instanceMetadata[i].components
        );
    }

    const auto start = instanceData.begin() + range.start;
    payload          = detail::RenderInstanceBufferCopy<TInstancePayload>(start, range.size);
}

template<typename TInstancePayload, typename... TComponents>
RenderInstanceBuffer<TInstancePayload, TComponents...>::InstanceMetadata::InstanceMetadata(
    ecs::Registry& registry,
    ecs::Entity    entity,
    std::uint32_t  index
)
: entity(entity)
, instanceIndex(index) {
    std::apply(
        [this, &registry](auto&... component) {
            using TComponent = decltype(component)::ComponentType;
            ((component.component = registry.getComponent<TComponent>(entity)), ...);
        },
        components
    );
}

} // namespace com
} // namespace bl

#endif
