#ifndef BLIB_RENDER_SHADERRESOURCES_ENTITYCOMPONENTSHADERRESOURCES_HPP
#define BLIB_RENDER_SHADERRESOURCES_ENTITYCOMPONENTSHADERRESOURCES_HPP

#include <BLIB/Render/Scenes/Key.hpp>
#include <BLIB/Render/ShaderResources/ShaderResource.hpp>
#include <BLIB/Util/DirtyRange.hpp>

namespace bl
{
namespace rc
{
namespace sr
{
/**
 * @brief Base class for shader inputs derived from ECS components
 *
 * @ingroup Renderer
 */
class EntityComponentShaderResourceBase : public sr::ShaderResource {
public:
    /**
     * @brief Does nothing
     */
    virtual ~EntityComponentShaderResourceBase() = default;

    /**
     * @brief Marks the given object's descriptors dirty for this frame
     *
     * @param key The scene key of the object that refreshed descriptors
     */
    virtual void markObjectDirty(scene::Key key);

    /**
     * @brief Returns the ranges of dirty dynamic elements
     */
    const util::DirtyRange& dirtyDynamicRange() const;

    /**
     * @brief Returns the ranges of static dynamic elements
     */
    const util::DirtyRange& dirtyStaticRange() const;

protected:
    util::DirtyRange dirtyDynamic;
    util::DirtyRange dirtyStatic;
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

inline void EntityComponentShaderResourceBase::markObjectDirty(scene::Key key) {
    auto& range = key.updateFreq == UpdateSpeed::Dynamic ? dirtyDynamic : dirtyStatic;
    range.markDirty(key.sceneId, 1);
}

inline const util::DirtyRange& EntityComponentShaderResourceBase::dirtyDynamicRange() const { return dirtyDynamic; }

inline const util::DirtyRange& EntityComponentShaderResourceBase::dirtyStaticRange() const { return dirtyStatic; }

} // namespace sr
} // namespace rc
} // namespace bl

#endif
