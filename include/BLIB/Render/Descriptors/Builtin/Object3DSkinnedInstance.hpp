#ifndef BLIB_RENDER_DESCRIPTORS_BUILTIN_OBJECT3DSKINNEDINSTANCE_HPP
#define BLIB_RENDER_DESCRIPTORS_BUILTIN_OBJECT3DSKINNEDINSTANCE_HPP

#include <BLIB/Render/Descriptors/Builtin/CommonBindings.hpp>

namespace bl
{
namespace rc
{
namespace dsi
{
namespace priv
{
using Object3DSkinnedBindings =
    ds::Bindings<Transform3DBinding, MaterialBinding, SkeletalBonesBinding, SkeletalBonesOffsetBinding>;

using Object3DSkinnedInstancedBindings = ds::
    Bindings<Transform3DInstancedBinding, MaterialInstancedBinding, SkeletalBonesBinding, SkeletalBonesOffsetBinding>;
} // namespace priv

/**
 * @brief Descriptor set instance used for skinned skeletal meshes
 *
 * @ingroup Renderer
 */
using Object3DSkinnedInstance = ds::GenericDescriptorSetInstance<priv::Object3DSkinnedBindings>;

/**
 * @brief Descriptor set instance used for skinned skeletal meshes that are instanced
 *
 * @ingroup Renderer
 */
using Object3DSkinnedInstancedInstance = ds::GenericDescriptorSetInstance<priv::Object3DSkinnedInstancedBindings>;

} // namespace dsi
} // namespace rc
} // namespace bl

#endif
