#ifndef BLIB_RENDER_DESCRIPTORS_BUILTIN_OBJECT3DINSTANCE_HPP
#define BLIB_RENDER_DESCRIPTORS_BUILTIN_OBJECT3DINSTANCE_HPP

#include <BLIB/Render/Descriptors/Builtin/CommonBindings.hpp>

namespace bl
{
namespace rc
{
namespace dsi
{
namespace priv
{
using Object3DBindings          = ds::Bindings<Transform3DBinding, MaterialBinding>;
using Object3DInstancedBindings = ds::Bindings<Transform3DInstancedBinding, MaterialInstancedBinding>;
} // namespace priv

/**
 * @brief Descriptor set instance used by all meshes in the engine default pipelines. Contains the
 *        object transform matrix and texture id
 *
 * @ingroup Renderer
 */
using Object3DInstance = ds::GenericDescriptorSetInstance<priv::Object3DBindings>;

/**
 * @brief Descriptor set instance used by 3d objects when using instanced rendering
 *
 * @ingroup Renderer
 */
using Object3DInstancedInstance = ds::GenericDescriptorSetInstance<priv::Object3DInstancedBindings>;

} // namespace dsi
} // namespace rc
} // namespace bl

#endif
