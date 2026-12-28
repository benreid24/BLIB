#ifndef BLIB_RENDER_SHADERRESOURCES_ENTITYDIRTYRANGETRACKER_HPP
#define BLIB_RENDER_SHADERRESOURCES_ENTITYDIRTYRANGETRACKER_HPP

#include <BLIB/Render/Scenes/Key.hpp>
#include <BLIB/Util/DirtyRange.hpp>

namespace bl
{
namespace rc
{
namespace sr
{
/**
 * @brief Utility class to track dirty ranges of scene objects that need their data transfered
 *
 * @ingroup Renderer
 */
class EntityDirtyRangeTracker {
public:
    /**
     * @brief Marks the given object's descriptors dirty for this frame
     *
     * @param key The scene key of the object that refreshed descriptors
     */
    void markObjectDirty(scene::Key key);

    /**
     * @brief Returns the ranges of dirty dynamic elements
     */
    const util::DirtyRange& dirtyDynamicRange() const;

    /**
     * @brief Returns the ranges of static dynamic elements
     */
    const util::DirtyRange& dirtyStaticRange() const;

    /**
     * @brief Resets both dirty ranges
     */
    void reset();

protected:
    util::DirtyRange dirtyDynamic;
    util::DirtyRange dirtyStatic;
};

//////////////////////////// INLINE FUNCTIONS /////////////////////////////////

inline void EntityDirtyRangeTracker::markObjectDirty(scene::Key key) {
    auto& range = key.updateFreq == UpdateSpeed::Dynamic ? dirtyDynamic : dirtyStatic;
    range.markDirty(key.sceneId, 1);
}

inline const util::DirtyRange& EntityDirtyRangeTracker::dirtyDynamicRange() const { return dirtyDynamic; }

inline const util::DirtyRange& EntityDirtyRangeTracker::dirtyStaticRange() const { return dirtyStatic; }

inline void EntityDirtyRangeTracker::reset() {
    dirtyDynamic.reset();
    dirtyStatic.reset();
}

} // namespace sr
} // namespace rc
} // namespace bl

#endif
