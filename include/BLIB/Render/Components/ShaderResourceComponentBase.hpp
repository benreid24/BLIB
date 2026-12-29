#ifndef BLIB_RENDER_COMPONENTS_SHADERRESOURCECOMPONENTBASE_HPP
#define BLIB_RENDER_COMPONENTS_SHADERRESOURCECOMPONENTBASE_HPP

#include <BLIB/Logging.hpp>
#include <BLIB/Render/Scenes/Key.hpp>
#include <type_traits>

namespace bl
{
namespace rc
{
namespace sr
{
class EntityDirtyRangeTracker;
}
namespace vk
{
struct VulkanLayer;
}

namespace rcom
{
template<typename TCom, typename TFirstPayload, typename... TPayloads>
class ShaderResourceComponentBase;

namespace priv
{
class ShaderResourceComponentBase {
public:
    ShaderResourceComponentBase();

    virtual ~ShaderResourceComponentBase() = default;

protected:
    sr::EntityDirtyRangeTracker* shaderResource;
    scene::Key                   sceneKey;

private:
    void markDirtyOnShaderResource();

    template<typename TCom, typename TFirstPayload, typename... TPayloads>
    friend class ::bl::rc::rcom::ShaderResourceComponentBase;
};

/**
 * @brief Base class helper for ShaderResourceComponentBase. Provides the interface for refreshing a
 *        single payload type
 *
 * @tparam TCom The ECS component type with the descriptor data
 * @tparam TPayload The descriptor payload itself
 */
template<typename TCom, typename TPayload>
class ShaderResourceComponentPayloadBase {
public:
    /**
     * @brief Derived classes should implement this to perform refresh+sync logic
     *
     * @param payload The payload in the descriptor set buffer to update
     */
    virtual void refreshShaderPayload(TPayload& payload) = 0;
};
} // namespace priv

/**
 * @brief Base class for ECS components that map into descriptor sets. Derived classes provide methods to copy their
 *        state into the render payloads. They can optionally also define a static setDefaultShaderPayload method for
 *        each payload type to set defaults if the component is not present on an object (such as setting default color)
 *
 * @tparam TCom The type of the derived class
 * @tparam TFirstPayload The first type of descriptor payload that can be populated
 * @tparam TPayloads The other types of descriptor payloads the component can populate
 * @ingroup Renderer
 */
template<typename TCom, typename TFirstPayload, typename... TPayloads>
class ShaderResourceComponentBase
: public priv::ShaderResourceComponentBase
, public priv::ShaderResourceComponentPayloadBase<TCom, TFirstPayload>
, public priv::ShaderResourceComponentPayloadBase<TCom, TPayloads>... {
public:
    /**
     * @brief Performs basic setup
     */
    ShaderResourceComponentBase();

    /**
     * @brief Links this component to an object in a scene
     *
     * @param shaderResource The descriptor set module to link to
     * @param sceneKeyh The key of the object in the scene
     */
    void link(sr::EntityDirtyRangeTracker* shaderResource, scene::Key sceneKey);

    /**
     * @brief Unlinks the component from a scene object
     */
    void unlink();

    /**
     * @brief Refreshes and syncs the descriptor value and marks as clean
     */
    template<typename TPayload = TFirstPayload>
    void refresh(TPayload& payload);

    /**
     * @brief Returns the scene key of this entity
     */
    scene::Key getSceneKey() const { return sceneKey; }

    /**
     * @brief Returns whether the object has been marked dirty and has not been refreshed yet
     */
    bool isDirty() const;

protected:
    /**
     * @brief Call this when the component is modified
     *
     * @return True if the object was marked dirty, false if already dirty
     */
    bool markDirty();

private:
    bool dirty;
};

/**
 * @brief Helper to determine if a shader resource component can set a default value
 *
 * @ingroup Renderer
 */
template<typename TCom, typename TPayload>
concept ShaderResourceComponentProvidesDefault = requires(TPayload& payload) {
    { TCom::setDefaultShaderPayload(payload) } -> std::same_as<void>;
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

template<typename TCom, typename TFirstPayload, typename... TPayloads>
ShaderResourceComponentBase<TCom, TFirstPayload, TPayloads...>::ShaderResourceComponentBase()
: priv::ShaderResourceComponentBase()
, dirty(false) {
    static_assert(
        std::is_base_of_v<ShaderResourceComponentBase<TCom, TFirstPayload, TPayloads...>, TCom>,
        "Shader resource component must inherit ShaderResourceComponentBase"
    );
}

template<typename TCom, typename TFirstPayload, typename... TPayloads>
void ShaderResourceComponentBase<TCom, TFirstPayload, TPayloads...>::link(
    sr::EntityDirtyRangeTracker* set,
    scene::Key                   k
) {
#ifdef BLIB_DEBUG
    if (shaderResource != nullptr && shaderResource != set) {
        BL_LOG_ERROR << "Component is used in more than one shader resource module";
    }
#endif
    shaderResource = set;
    if (k.sceneId != scene::Key::InvalidSceneId) {
        sceneKey = k;
        dirty    = false;
        markDirty();
    }
}

template<typename TCom, typename TFirstPayload, typename... TPayloads>
inline void ShaderResourceComponentBase<TCom, TFirstPayload, TPayloads...>::unlink() {
    shaderResource = nullptr;
    dirty          = false;
}

template<typename TCom, typename TFirstPayload, typename... TPayloads>
template<typename TPayload>
void ShaderResourceComponentBase<TCom, TFirstPayload, TPayloads...>::refresh(TPayload& payload) {
    using PayloadBase = priv::ShaderResourceComponentPayloadBase<TCom, TPayload>;
    static_cast<PayloadBase*>(this)->refreshShaderPayload(payload);
    dirty = false;
}

template<typename TCom, typename TFirstPayload, typename... TPayloads>
bool ShaderResourceComponentBase<TCom, TFirstPayload, TPayloads...>::markDirty() {
    if (!dirty && shaderResource != nullptr) {
        dirty = true;
        this->markDirtyOnShaderResource();
        return true;
    }
    return false;
}

template<typename TCom, typename TFirstPayload, typename... TPayloads>
bool ShaderResourceComponentBase<TCom, TFirstPayload, TPayloads...>::isDirty() const {
    return dirty;
}

} // namespace rcom
} // namespace rc
} // namespace bl

#endif
