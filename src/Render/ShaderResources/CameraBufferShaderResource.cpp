#include <BLIB/Render/ShaderResources/CameraBufferShaderResource.hpp>

#include <BLIB/Cameras/OverlayCamera.hpp>
#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Render/RenderTarget.hpp>

namespace bl
{
namespace rc
{
namespace sri
{
CameraBufferShaderResource::CameraBufferShaderResource(RenderTarget& owner)
: owner(owner)
, isOverlay(false) {}

CameraBufferShaderResource::CameraBufferShaderResource(RenderTarget& owner, Overlay&)
: owner(owner)
, isOverlay(true) {}

void CameraBufferShaderResource::init(engine::Engine& engine, RenderTarget& owner) {
    StaticBufferShaderResource::init(engine, owner);
    buffer.transferEveryFrame(tfr::Transferable::SyncRequirement::Immediate);
    buffer.setCopyFullRange(true);
}

void CameraBufferShaderResource::copyFromSource() {
    cam::Camera* camera = isOverlay ? &owner.getOverlayCamera() : owner.getCurrentCamera();
    if (camera) {
        auto& dst          = *buffer.getWriteAddress();
        dst.view           = camera->getViewMatrix();
        dst.projection     = camera->getProjectionMatrix(owner.getViewport());
        dst.cameraPosition = camera->getObserverPosition();
    }
}

} // namespace sri
} // namespace rc
} // namespace bl
