#ifndef BLIB_RENDER_DESCRIPTORS_DESCRIPTORSETENUMS_HPP
#define BLIB_RENDER_DESCRIPTORS_DESCRIPTORSETENUMS_HPP

namespace bl
{
namespace rc
{
namespace ds
{
/**
 * @brief Bind mode of a descriptor set
 *
 * @ingroup Render
 */
enum struct EntityBindMode {
    /// The descriptor set is bound once for all entities being rendered
    Bindless,

    /// The descriptor set exists per-entity and is bound before each draw call
    Bindful
};

/**
 * @brief Whether or not the descriptor set needs to be re-bound for different update speeds
 *
 * @ingroup Render
 */
enum struct SpeedBucketSetting {
    RebindForNewSpeed,
    SpeedAgnostic
};

} // namespace ds
} // namespace rc
} // namespace bl

#endif
