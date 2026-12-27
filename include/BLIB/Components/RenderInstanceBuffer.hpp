#ifndef BLIB_COMPONENTS_RENDERINSTANCEBUFFER_HPP
#define BLIB_COMPONENTS_RENDERINSTANCEBUFFER_HPP

#include <BLIB/ECS/Entity.hpp>
#include <BLIB/ECS/Registry.hpp>
#include <BLIB/ECS/Traits/AliasesBase.hpp>
#include <BLIB/Render/Components/DrawableBase.hpp>
#include <BLIB/Render/Components/ShaderResourceComponentBase.hpp>
#include <BLIB/Render/Scenes/Key.hpp>
#include <BLIB/Render/ShaderResources/EntityComponentShaderResourceBase.hpp>
#include <BLIB/Signals.hpp>
#include <BLIB/Util/DirtyRange.hpp>
#include <span>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace bl
{
namespace sys
{
class RenderInstanceBufferSystem;
}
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
     * @brief Loads the component from the ECS registry for the given entity
     *
     * @param registry The ECS registry to use for component lookup
     * @param entity The ECS entity to load the component from
     */
    void load(ecs::Registry& registry, ecs::Entity entity) { component = registry.getComponent<TComponent>(entity); }

    /**
     * @brief Links the instanced component to the owning instance buffer component
     *
     * @param owner The owning instance buffer component
     * @param key The instance-local scene key of the instanced object
     */
    void link(rc::sr::EntityComponentShaderResourceBase* owner, rc::scene::Key key) {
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
struct IsRenderInstanceComponentImpl : std::false_type {};

template<
    typename TInstancePayload,
    typename TComponent,
    typename TPayload,
    TPayload TInstancePayload::* Member,
    typename TBufferPayload>
struct IsRenderInstanceComponentImpl<
    RenderInstanceComponent<TInstancePayload, TComponent, TPayload, Member>,
    TBufferPayload> : std::is_same<TInstancePayload, TBufferPayload> {};

template<typename T, typename TInstancePayload>
concept IsRenderInstanceComponent = IsRenderInstanceComponentImpl<T, TInstancePayload>::value;

template<typename T>
struct RenderInstanceComponentSignals {};

template<typename TInstancePayload, typename TComponent, typename TPayload, TPayload TInstancePayload::* Member>
struct RenderInstanceComponentSignals<RenderInstanceComponent<TInstancePayload, TComponent, TPayload, Member>> {
    using TRemoveEvent = ecs::event::ComponentRemoved<TComponent>;
    using TAddEvent    = ecs::event::ComponentAdded<TComponent>;
};

template<typename TInstancePayload>
using RenderInstanceBufferCopy = std::span<TInstancePayload>;

} // namespace detail

/**
 * @brief Base class for render instance group buffers. Aliased in the ECS
 *
 * @ingroup Components
 */
struct RenderInstanceBufferBase {
    /**
     * @brief Adds the given entity to the instance buffer
     *
     * @param registry The ECS registry
     * @param entity The entity to add
     * @param allowPartial True to allow some components to be missing, false to require all
     * @return True if the entity was able to be added, false if all components missing
     */
    virtual bool addInstanceFromEntity(ecs::Registry& registry, ecs::Entity entity, bool allowPartial = false) = 0;

    /**
     * @brief Removes the given entity from the buffer if present
     *
     * @param entity The entity to add to the buffer
     */
    virtual void removeInstanceByEntity(ecs::Entity entity) = 0;

    /**
     * @brief Syncs the instance count to draw with the given drawable component
     *
     * @param drawable The component to sync with
     */
    virtual void syncInstanceCount(rc::rcom::DrawableBase& drawable) = 0;
};

/**
 * @brief Buffer storage component for instanced rendering
 *
 * @tparam TInstancePayload The payload in the buffer for each instanced object
 * @tparam ...TComponents RenderInstanceComponent specializations for TInstancePayload
 * @ingroup Components
 */
template<typename TInstancePayload, typename... TComponents>
class RenderInstanceBuffer
: public RenderInstanceBufferBase
, public rc::sr::EntityComponentShaderResourceBase
, public ecs::trait::AliasesBase<RenderInstanceBufferBase>
, public rc::rcom::ShaderResourceComponentBase<
      RenderInstanceBuffer<TInstancePayload, TComponents...>,
      detail::RenderInstanceBufferCopy<TInstancePayload>>
, public detail::RenderInstanceComponentSignals<TComponents>...
, public sig::Listener<ecs::event::EntityDestroyed> {
    static_assert(
        (detail::IsRenderInstanceComponent<TComponents, TInstancePayload> && ...),
        "All TComponents must be RenderInstanceComponent specializations for TInstancePayload"
    );

public:
    using InstancePayloadType = TInstancePayload;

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
     * @brief Adds a new instance to the buffer from an ECS entity. An entry is always created regardless of component
     *        presence. If desired, the entry can be removed by the caller if the return value is false
     *
     * @param registry The ECS registry to use for component lookup
     * @param entity The ECS entity to add
     * @param allowPartial True to pass on some components being present, false to require all
     * @return True if the instance was added, false otherwise
     */
    virtual bool addInstanceFromEntity(ecs::Registry& registry, ecs::Entity entity, bool allowPartial = false) override;

    /**
     * @brief Gets the number of instances in the buffer
     *
     * @return The number of instances
     */
    std::size_t getInstanceCount() const;

    /**
     * @brief Syncs the instance count to draw with the given drawable component
     *
     * @param drawable The component to sync with
     */
    virtual void syncInstanceCount(rc::rcom::DrawableBase& drawable) override;

    /**
     * @brief Returns a reference to the instance payload at the given index. Marks the slot dirty
     *
     * @param index The index of the instance payload to return
     * @return A reference to the instance payload
     */
    TInstancePayload& getByIndexForChange(std::size_t index);

    /**
     * @brief Returns a reference to the instance payload at the given index
     *
     * @param index The index of the instance payload to return
     * @return A reference to the instance payload
     */
    const TInstancePayload& operator[](std::size_t index) const;

    /**
     * @brief Returns the payload for the given entity
     *
     * @param entity The entity to get the payload for
     * @return A pointer to the payload, nullptr if not present
     */
    TInstancePayload* getByEntity(ecs::Entity entity);

    /**
     * @brief Returns the payload for the given entity
     *
     * @param entity The entity to get the payload for
     * @return A pointer to the payload, nullptr if not present
     */
    const TInstancePayload* getByEntity(ecs::Entity entity) const;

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

    /**
     * @brief Called automatically by the renderer when necessary. Copies data from entities into the instance buffer
     *
     * @return The range of dirty components that were refreshed
     */
    util::DirtyRange refreshDirtyComponents();

private:
    struct InstanceMetadata {
        InstanceMetadata()
        : entity(ecs::InvalidEntity)
        , instanceIndex(std::numeric_limits<std::uint32_t>::max())
        , components() {}

        InstanceMetadata(ecs::Registry& registry, ecs::Entity entity, std::uint32_t index);

        bool isLoaded(bool allowPartial) const;

        ecs::Entity                entity;
        std::uint32_t              instanceIndex;
        std::tuple<TComponents...> components;
    };

    std::vector<TInstancePayload>                  instanceData;
    std::vector<InstanceMetadata>                  instanceMetadata;
    std::unordered_map<ecs::Entity, std::uint32_t> entityToInstanceIndex;
    sig::Router<
        typename detail::RenderInstanceComponentSignals<TComponents>::TRemoveEvent...,
        typename detail::RenderInstanceComponentSignals<TComponents>::TAddEvent...>
                            router;
    rc::rcom::DrawableBase* syncTo;

    virtual void refreshShaderPayload(detail::RenderInstanceBufferCopy<TInstancePayload>& payload) override;
    virtual void process(const ecs::event::EntityDestroyed& event) override;
    void         updateDrawCount();

    // from EntityComponentShaderResourceBase but not used here (never gets called)
    virtual void init(engine::Engine&, rc::RenderTarget&) override {}
    virtual void cleanup() override {}
    virtual void performTransfer() override {}
    virtual void copyFromSource() override {}
    virtual bool dynamicDescriptorUpdateRequired() const override { return false; }
    virtual bool staticDescriptorUpdateRequired() const override { return false; }
    virtual bool allocateObject(ecs::Entity, rc::scene::Key) override { return false; }
    virtual void releaseObject(ecs::Entity, rc::scene::Key) override {}
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

template<typename TInstancePayload, typename... TComponents>
RenderInstanceBuffer<TInstancePayload, TComponents...>::RenderInstanceBuffer(std::size_t sizeHint)
: syncTo(nullptr) {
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
    updateDrawCount();
    return newInstance;
}

template<typename TInstancePayload, typename... TComponents>
bool RenderInstanceBuffer<TInstancePayload, TComponents...>::addInstanceFromEntity(
    ecs::Registry& registry,
    ecs::Entity    entity,
    bool           allowPartial
) {
    TInstancePayload&     newInstance = instanceData.emplace_back();
    InstanceMetadata&     metadata    = instanceMetadata.emplace_back(registry, entity, instanceData.size() - 1);
    const rc::UpdateSpeed speed       = this->getSceneKey().updateFreq;
    std::apply(
        [this, &metadata, speed](auto&... component) {
            (component.link(this, rc::scene::Key(speed, metadata.instanceIndex)), ...);
        },
        metadata.components
    );
    std::apply([&newInstance](auto&... component) { (component.refresh(newInstance), ...); }, metadata.components);
    entityToInstanceIndex[entity] = metadata.instanceIndex;

    if (!this->isSubscribed()) {
        this->subscribe(registry.getSignalChannel());
        router.subscribe(registry.getSignalChannel());

        if constexpr (sizeof...(TComponents) > 0) {
            (router.route<typename detail::RenderInstanceComponentSignals<TComponents>::TRemoveEvent>(
                 [this](const typename detail::RenderInstanceComponentSignals<TComponents>::TRemoveEvent& event) {
                     for (auto& metadata : instanceMetadata) {
                         if (metadata.entity == event.entity) {
                             std::get<TComponents>(metadata.components).component = nullptr;
                             break;
                         }
                     }
                 }
             ),
             ...);

            (router.route<typename detail::RenderInstanceComponentSignals<TComponents>::TAddEvent>(
                 [this](const typename detail::RenderInstanceComponentSignals<TComponents>::TAddEvent& event) {
                     for (auto& metadata : instanceMetadata) {
                         if (metadata.entity == event.entity) {
                             auto& c     = std::get<TComponents>(metadata.components);
                             c.component = &event.component;
                             c.link(this, rc::scene::Key(this->getSceneKey().updateFreq, metadata.instanceIndex));
                             c.refresh(instanceData[metadata.instanceIndex]);
                             break;
                         }
                     }
                 }
             ),
             ...);
        }
    }

    updateDrawCount();

    return metadata.isLoaded(allowPartial);
}

template<typename TInstancePayload, typename... TComponents>
std::size_t RenderInstanceBuffer<TInstancePayload, TComponents...>::getInstanceCount() const {
    return instanceData.size();
}

template<typename TInstancePayload, typename... TComponents>
void RenderInstanceBuffer<TInstancePayload, TComponents...>::syncInstanceCount(rc::rcom::DrawableBase& drawable) {
    syncTo = &drawable;
    updateDrawCount();
}

template<typename TInstancePayload, typename... TComponents>
TInstancePayload& RenderInstanceBuffer<TInstancePayload, TComponents...>::getByIndexForChange(std::size_t index) {
    markInstanceDirty(index);
    return instanceData[index];
}

template<typename TInstancePayload, typename... TComponents>
const TInstancePayload& RenderInstanceBuffer<TInstancePayload, TComponents...>::operator[](std::size_t index) const {
    return instanceData[index];
}

template<typename TInstancePayload, typename... TComponents>
TInstancePayload* RenderInstanceBuffer<TInstancePayload, TComponents...>::getByEntity(ecs::Entity entity) {
    const auto it = entityToInstanceIndex.find(entity);
    return it != entityToInstanceIndex.end() && it->second < instanceData.size() ? &instanceData[it->second] : nullptr;
}

template<typename TInstancePayload, typename... TComponents>
const TInstancePayload* RenderInstanceBuffer<TInstancePayload, TComponents...>::getByEntity(ecs::Entity entity) const {
    const auto it = entityToInstanceIndex.find(entity);
    return it != entityToInstanceIndex.end() && it->second < instanceData.size() ? &instanceData[it->second] : nullptr;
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

    updateDrawCount();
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
util::DirtyRange RenderInstanceBuffer<TInstancePayload, TComponents...>::refreshDirtyComponents() {
    util::DirtyRange range = dirtyStatic;
    range.combine(dirtyDynamic);

    // per frame dirty range is handled in the buffers themselves
    dirtyStatic.reset();
    dirtyDynamic.reset();

    for (unsigned int i = range.start; i < range.start + range.size; ++i) {
        auto& payload = instanceData[i];
        std::apply(
            [&payload](auto&... component) { (component.refresh(payload), ...); },
            instanceMetadata[i].components
        );
    }

    return range;
}

template<typename TInstancePayload, typename... TComponents>
void RenderInstanceBuffer<TInstancePayload, TComponents...>::refreshShaderPayload(
    detail::RenderInstanceBufferCopy<TInstancePayload>& payload
) {
    const auto range = refreshDirtyComponents();
    const auto start = instanceData.begin() + range.start;
    payload          = detail::RenderInstanceBufferCopy<TInstancePayload>(start, range.size);
}

template<typename TInstancePayload, typename... TComponents>
void RenderInstanceBuffer<TInstancePayload, TComponents...>::process(const ecs::event::EntityDestroyed& event) {
    removeInstanceByEntity(event.entity);
}

template<typename TInstancePayload, typename... TComponents>
void RenderInstanceBuffer<TInstancePayload, TComponents...>::updateDrawCount() {
    if (syncTo) { syncTo->getDrawParametersForEdit().instanceCount = getInstanceCount(); }
}

template<typename TInstancePayload, typename... TComponents>
RenderInstanceBuffer<TInstancePayload, TComponents...>::InstanceMetadata::InstanceMetadata(
    ecs::Registry& registry,
    ecs::Entity    entity,
    std::uint32_t  index
)
: entity(entity)
, instanceIndex(index) {
    std::apply([&registry, entity](auto&... component) { (component.load(registry, entity), ...); }, components);
}

template<typename TInstancePayload, typename... TComponents>
bool RenderInstanceBuffer<TInstancePayload, TComponents...>::InstanceMetadata::isLoaded(bool allowPartial) const {
    if (!allowPartial) {
        bool all = false;
        std::apply([&all](auto&... component) { all = ((component.component != nullptr) && ...); }, components);
    }

    bool some = false;
    std::apply([&some](auto&... component) { some = ((component.component != nullptr) || ...); }, components);
    return some;
}

} // namespace com
} // namespace bl

#endif
