#ifndef BLIB_OBJECTS_DRAWABLE_HPP
#define BLIB_OBJECTS_DRAWABLE_HPP

#include <BLIB/Components/MaterialInstance.hpp>
#include <BLIB/Components/Toggler.hpp>
#include <BLIB/ECS.hpp>
#include <BLIB/Engine.hpp>
#include <BLIB/Engine/HeaderHelpers.hpp>
#include <BLIB/Objects/Components/DrawableProvider.hpp>
#include <BLIB/Objects/Object.hpp>
#include <BLIB/Render/Components/DrawableBase.hpp>
#include <BLIB/Render/Scenes/CodeScene.hpp>
#include <type_traits>

namespace bl
{
namespace engine
{
class Engine;
class World;
} // namespace engine

/// Collection of SFML-like classes for drawing
namespace obj
{
/**
 * @brief Base class for Drawable objects. A Drawable object should inherit this class for the
 *        drawable component that it wraps
 *
 * @tparam TCom The drawable component type (ie Sprite)
 * @ingroup Objects
 */
template<typename TCom>
class DrawableObject
: public virtual Object
, public virtual bcom::DrawableProvider {
    static_assert(std::is_base_of_v<rc::rcom::DrawableBase, TCom>, "TCom must derive from DrawableBase");

public:
    /**
     * @brief Assumes ownership of the underlying entity from the given drawable
     *
     * @param move The drawable to move from
     */
    DrawableObject(DrawableObject&& move) = default;

    /**
     * @brief Destroys the entity
     */
    virtual ~DrawableObject();

    /**
     * @brief Assumes ownership of the underlying entity from the given drawable
     *
     * @param move The drawable to move from
     * @return A reference to this object
     */
    DrawableObject& operator=(DrawableObject&& move) = default;

    /**
     * @brief Adds this entity to the given scene
     *
     * @param scene The scene to add to
     * @param updateFreq Whether the entity is expected to be dynamic or static
     */
    void addToScene(rc::Scene* scene, rc::UpdateSpeed updateFreq);

    /**
     * @brief Set whether the entity is hidden or not. May only be called on entities in a scene
     *
     * @param hide True to block rendering, false to render normally
     */
    void setHidden(bool hide);

    /**
     * @brief Returns whether the entity is hidden or not. May only be called on entities in a scene
     *
     * @return True if hidden, false if visible
     */
    bool isHidden() const;

    /**
     * @brief Removes the entity from the scene or overlay that it is in
     */
    void removeFromScene();

    /**
     * @brief Returns the drawable component. Only call after create()
     */
    TCom& component();

    /**
     * @brief Returns the drawable component. Only call after create()
     */
    const TCom& component() const;

    /**
     * @brief Returns the material instance for this entity. Only call after create()
     */
    com::MaterialInstance& material();

    /**
     * @brief Returns the material instance for this entity. Only call after create()
     */
    const com::MaterialInstance& material() const;

    /**
     * @brief Causes the drawable to flash with the given settings
     *
     * @param onPeriod The amount of time to be visible, in seconds
     * @param offPeriod The amount of time to be hidden, in seconds
     */
    void flash(float onPeriod, float offPeriod);

    /**
     * @brief If actively flashing: Resets state to visible and restarts flash timer
     */
    void resetFlash();

    /**
     * @brief Stops the component from flashing
     */
    void stopFlashing();

    /**
     * @brief Manually issue the required commands to draw this object. Must be called within the
     *        context of a CodeScene
     *
     * @param ctx The CodeScene rendering context
     */
    void draw(rc::scene::CodeScene::RenderContext& ctx);

protected:
    /**
     * @brief Initializes the drawable
     */
    DrawableObject();

    /**
     * @brief Creates the ECS entity and drawable component. Will destroy the prior instance if any
     *
     * @tparam ...TArgs Argument types to the component's constructor
     * @param world The world to create the object in
     * @param ...args Arguments to the component's constructor
     */
    template<typename... TArgs>
    void create(engine::World& world, TArgs&&... args);

    /**
     * @brief Creates the ECS entity and drawable component using specific material parameters. Will
     *        destroy the prior instance if any
     *
     * @tparam ...TArgs Argument types to the component's constructor
     * @param world The world to create the object in
     * @param materialPipelineId The material pipeline id to render with
     * @param ...args Arguments to the component's constructor
     */
    template<typename... TArgs>
    void createWithMaterial(engine::World& world, std::uint32_t materialPipelineId, TArgs&&... args);

    /**
     * @brief Creates the ECS entity and drawable component using specific material parameters. Will
     *        destroy the prior instance if any
     *
     * @tparam ...TArgs Argument types to the component's constructor
     * @param world The world to create the object in
     * @param materialPipelineId The material pipeline id to render with
     * @param material The material to use
     * @param ...args Arguments to the component's constructor
     */
    template<typename... TArgs>
    void createWithMaterial(
        engine::World&                  world,
        std::uint32_t                   materialPipelineId,
        const bl::rc::res::MaterialRef& material,
        TArgs&&... args
    );

    /**
     * @brief Creates the component for the drawable. Must only be called after entity creation
     *
     * @tparam ...TArgs Argument types to the components constructor
     * @param world The world to create the object in
     * @param existingEntity An already existing entity to add components to
     * @param ...args Arguments to the components constructor
     */
    template<typename... TArgs>
    void createComponentOnly(engine::World& world, ecs::Entity existingEntity, TArgs&&... args);

    /**
     * @brief Called after the entity is added to a scene. Allows derived to sync data if required
     *
     * @param scene The scene the object is being added to
     * @param updateFreq The expected update frequency of the object's descriptors
     */
    virtual void onAdd(rc::Scene* scene, rc::UpdateSpeed updateFreq);

    /**
     * @brief Called after the entity is removed from a scene
     */
    virtual void onRemove();

    /**
     * @brief Sets whether the component must be created on the root entity for scene add
     *
     * @param require True to require, false to not
     */
    void setRequiresComponentOnSelf(bool require);

    /**
     * @brief Returns the drawable component. May be nullptr
     */
    virtual rc::rcom::DrawableBase* getDrawable() override { return handle; }

private:
    TCom*                  handle;
    com::MaterialInstance* materialInstance;
    bool                   isNoHandleError;

    template<typename U>
    friend class DrawableObject;

    void doFlash(float on, float off);
    void retryFlash(float on, float off);
    void initMaterial();
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

template<typename TCom>
DrawableObject<TCom>::DrawableObject()
: handle(nullptr)
, isNoHandleError(true) {}

template<typename TCom>
DrawableObject<TCom>::~DrawableObject() {
    if (exists()
        && component().getSceneRef().scene
        && component().getSceneRef().object
        && entityIsDeletedOnDestruction()
        && engine::HeaderHelpers::getPhase(engine()) == engine::Phase::Running) {
        removeFromScene();
    }
}

template<typename TCom>
void DrawableObject<TCom>::addToScene(rc::Scene* scene, rc::UpdateSpeed updateFreq) {
    const bool hasHandle = handle != nullptr;

    if (entity() == ecs::InvalidEntity || (!hasHandle && isNoHandleError)) {
        throw std::runtime_error("DrawableObject must be created before adding to scene");
    }

    if (hasHandle) { component().addToScene(engine().ecs(), entity(), scene, updateFreq); }
    onAdd(scene, updateFreq);
}

template<typename TCom>
void DrawableObject<TCom>::setHidden(bool hide) {
    if (!handle) {
        BL_LOG_DEBUG << "Cannot set hidden on DrawableObject without a component";
        return;
    }

    component().setHidden(hide);
}

template<typename TCom>
bool DrawableObject<TCom>::isHidden() const {
    if (!handle) {
        BL_LOG_DEBUG << "Cannot get hidden on DrawableObject without a component";
        return true;
    }
    return component().isHidden();
}

template<typename TCom>
void DrawableObject<TCom>::removeFromScene() {
#ifdef BLIB_DEBUG
    if (entity() == ecs::InvalidEntity) {
        throw std::runtime_error("DrawableObject must be created before removing from scene");
    }
#endif

    stopFlashing();
    if (handle) { component().removeFromScene(engine().ecs(), entity()); }
    onRemove();
}

template<typename TCom>
TCom& DrawableObject<TCom>::component() {
    return *handle;
}

template<typename TCom>
const TCom& DrawableObject<TCom>::component() const {
    return *handle;
}

template<typename TCom>
com::MaterialInstance& DrawableObject<TCom>::material() {
    return *materialInstance;
}

template<typename TCom>
const com::MaterialInstance& DrawableObject<TCom>::material() const {
    return *materialInstance;
}

template<typename TCom>
void DrawableObject<TCom>::flash(float onPeriod, float offPeriod) {
    if (component().getSceneRef().object) { doFlash(onPeriod, offPeriod); }
    else {
        engine().renderer().getCleanupManager().add([this, onPeriod, offPeriod]() { retryFlash(onPeriod, offPeriod); });
    }
}

template<typename TCom>
void DrawableObject<TCom>::retryFlash(float onPeriod, float offPeriod) {
    if (component().getSceneRef().object) { doFlash(onPeriod, offPeriod); }
    else { BL_LOG_WARN << "Failed to flash object (" << entity() << ") Not in scene after delayed retry"; }
}

template<typename TCom>
void DrawableObject<TCom>::initMaterial() {
    materialInstance =
        engine().ecs().template emplaceComponent<com::MaterialInstance>(entity(), engine().renderer(), component());
    component().init(materialInstance);
}

template<typename TCom>
void DrawableObject<TCom>::doFlash(float onPeriod, float offPeriod) {
    // swap off/on period because we have hidden toggle instead of visible toggle
    engine()
        .ecs()
        .template emplaceComponent<com::Toggler>(entity(), offPeriod, onPeriod, handle->getVisibleFlagForToggler());
}

template<typename TCom>
void DrawableObject<TCom>::resetFlash() {
    com::Toggler* tog = engine().ecs().template getComponent<com::Toggler>(entity());
    if (tog) {
        tog->time   = 0.f;
        *tog->value = false;
    }
}

template<typename TCom>
void DrawableObject<TCom>::stopFlashing() {
    if (entity() != ecs::InvalidEntity) { engine().ecs().template removeComponent<com::Toggler>(entity()); }
}

template<typename TCom>
void DrawableObject<TCom>::onAdd(rc::Scene*, rc::UpdateSpeed) {}

template<typename TCom>
void DrawableObject<TCom>::onRemove() {}

template<typename TCom>
void DrawableObject<TCom>::setRequiresComponentOnSelf(bool require) {
    isNoHandleError = require;
}

template<typename TCom>
template<typename... TArgs>
void DrawableObject<TCom>::createWithMaterial(engine::World& world, std::uint32_t materialPipelineId, TArgs&&... args) {
    if (handle != nullptr) { destroy(); }
    createEntityOnly(world);
    handle           = world.engine().ecs().template emplaceComponent<TCom>(entity(), std::forward<TArgs>(args)...);
    materialInstance = engine().ecs().template emplaceComponent<com::MaterialInstance>(
        entity(),
        engine().renderer(),
        component(),
        materialPipelineId
    );
    component().init(materialInstance);
}

template<typename TCom>
template<typename... TArgs>
void DrawableObject<TCom>::createWithMaterial(
    engine::World&                  world,
    std::uint32_t                   materialPipelineId,
    const bl::rc::res::MaterialRef& material,
    TArgs&&... args
) {
    if (handle != nullptr) { destroy(); }
    createEntityOnly(world);
    handle           = world.engine().ecs().template emplaceComponent<TCom>(entity(), std::forward<TArgs>(args)...);
    materialInstance = engine().ecs().template emplaceComponent<com::MaterialInstance>(
        entity(),
        engine().renderer(),
        component(),
        materialPipelineId,
        material
    );
    component().init(materialInstance);
}

template<typename TCom>
template<typename... TArgs>
void DrawableObject<TCom>::createComponentOnly(engine::World& world, ecs::Entity existing, TArgs&&... args) {
    if (handle != nullptr) { destroy(); }
    createFromExistingEntity(world, existing);
    handle = engine().ecs().template emplaceComponent<TCom>(entity(), std::forward<TArgs>(args)...);
    initMaterial();
}

template<typename TCom>
template<typename... TArgs>
void DrawableObject<TCom>::create(engine::World& world, TArgs&&... args) {
    if (handle != nullptr) { destroy(); }
    createEntityOnly(world);
    handle = world.engine().ecs().template emplaceComponent<TCom>(entity(), std::forward<TArgs>(args)...);
    initMaterial();
}

template<typename TCom>
void DrawableObject<TCom>::draw(rc::scene::CodeScene::RenderContext& ctx) {
    ctx.renderObject(*handle);
}

} // namespace obj
} // namespace bl

#endif
