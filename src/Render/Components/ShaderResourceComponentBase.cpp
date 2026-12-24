#include <BLIB/Render/Components/ShaderResourceComponentBase.hpp>

#include <BLIB/Render/ShaderResources/EntityComponentShaderResourceBase.hpp>

namespace bl
{
namespace rc
{
namespace rcom
{
namespace priv
{
ShaderResourceComponentBase::ShaderResourceComponentBase()
: shaderResource(nullptr)
, sceneKey(UpdateSpeed::Static, scene::Key::InvalidSceneId) {}

void ShaderResourceComponentBase::markDirtyOnShaderResource() {
    if (shaderResource != nullptr) { shaderResource->markObjectDirty(sceneKey); }
}

} // namespace priv
} // namespace rcom
} // namespace rc
} // namespace bl
