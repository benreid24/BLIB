#ifndef BLIB_ECS_ALIASEDPOOL_HPP
#define BLIB_ECS_ALIASEDPOOL_HPP

#include <BLIB/ECS/ComponentPool.hpp>
#include <memory>
#include <typeindex>
#include <unordered_map>

namespace bl
{
namespace ecs
{
class Registry;

namespace detail
{
class AliasedPoolBase {
public:
    virtual ~AliasedPoolBase() = default;
};

template<typename TBase>
class AliasInstanceBase {
public:
    virtual ~AliasInstanceBase() = default;

    virtual TBase* get(Entity entity) const = 0;

    virtual void forEach(std::function<void(Entity, TBase&)>&&) = 0;
};

template<typename TBase, typename TAliased>
class AliasInstance : public AliasInstanceBase<TBase> {
public:
    AliasInstance(ComponentPool<TAliased>& pool)
    : pool(pool) {}

    virtual ~AliasInstance() = default;

    TBase* get(Entity entity) const override { return pool.get(entity); }

    virtual void forEach(std::function<void(Entity, TBase&)>&& cb) override { pool.forEach(cb); }

private:
    ComponentPool<TAliased>& pool;
};

} // namespace detail

/**
 * @brief Aliased component pool. Provides an interface to reason about base classes of components via the base class
 *        without having to be aware of all derived component types
 *
 * @tparam TBase The aliased base component type
 * @ingroup ECS
 */
template<typename TBase>
class AliasedPool : public detail::AliasedPoolBase {
public:
    /**
     * @brief Destroys the aliased pool
     */
    virtual ~AliasedPool() = default;

    /**
     * @brief Returns the first matching component for the given entity
     *
     * @param entity The entity to get the aliased component for
     * @return Any component derived from TBase (including TBase) owned by entity
     */
    TBase* get(Entity entity) const {
        for (auto& pair : aliasInstances) {
            TBase* component = pair.second->get(entity);
            if (component) { return component; }
        }
        return nullptr;
    }

    /**
     * @brief Invokes the given callback over all base and aliasing derived components
     *
     * @tparam TCallback Callback type. See ComponentPool::forEach
     * @param cb The callback to invoke on all base and aliasing derived components
     */
    template<typename TCallback>
    void forEach(const TCallback& cb) {
        for (auto& pair : aliasInstances) { pair.second->forEach(cb); }
    }

    /**
     * @brief Invokes the given callback over all base and aliasing derived components for the given entity
     *
     * @tparam TCallback Callback type. See ComponentPool::forEach
     * @param entity The entity to invoke the callback for
     * @param cb The callback to invoke on all base and aliasing derived components
     */
    template<typename TCallback>
    void forEach(Entity entity, const TCallback& cb) {
        for (auto& pair : aliasInstances) {
            TBase* component = pair.second->get(entity);
            if (component) { cb(*component); }
        }
    }

    /**
     * @brief Called by Registry to alias new component types as they are discovered
     *
     * @tparam TDerived The component type to alias
     * @param pool The component pool for the derived type
     */
    template<typename TDerived>
    void aliasType(ComponentPool<TDerived>& pool) {
        static_assert(std::is_base_of_v<TBase, TDerived>, "TDerived must be derived from TBase");
        const std::type_index tid = std::type_index(typeid(TDerived));
        if (aliasInstances.find(tid) == aliasInstances.end()) {
            aliasInstances[tid] = std::make_unique<detail::AliasInstance<TBase, TDerived>>(pool);
        }
    }

private:
    std::unordered_map<std::type_index, std::unique_ptr<detail::AliasInstanceBase<TBase>>> aliasInstances;
};

} // namespace ecs
} // namespace bl

#endif
