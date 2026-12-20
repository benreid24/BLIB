#include <BLIB/Debug/Plugins/Detail/JoltRenderer.hpp>

namespace bl
{
namespace debug
{
namespace plugins
{
namespace detail
{
JoltRenderer::JoltRenderer()
: engine(nullptr) {}

void JoltRenderer::init(engine::Engine& engine) {
    this->engine = &engine;
    Initialize();

    // TODO - init
}

void JoltRenderer::DrawLine(const JPH::Vec3Arg inFrom, const JPH::Vec3Arg inTo, JPH::ColorArg inColor) {
    // TODO
}

void JoltRenderer::DrawTriangle(
    const JPH::Vec3Arg inV1,
    const JPH::Vec3Arg inV2,
    const JPH::Vec3Arg inV3,
    JPH::ColorArg      inColor,
    ECastShadow        shadow
) {
    // TODO
}

JoltRenderer::Batch JoltRenderer::CreateTriangleBatch(const Triangle* inTriangles, int inTriangleCount) {
    // TODO
    return Batch();
}

JoltRenderer::Batch JoltRenderer::CreateTriangleBatch(
    const Vertex*        inVertices,
    int                  inVertexCount,
    const std::uint32_t* inIndices,
    int                  inIndexCount
) {
    // TODO
    return Batch();
}

void JoltRenderer::DrawGeometry(
    JPH::RMat44Arg     modelMatrix,
    const JPH::AABox&  bounds,
    float              lodScaleSq,
    JPH::ColorArg      modelColor,
    const GeometryRef& geometry,
    ECullMode          cullMode,
    ECastShadow        castShadow,
    EDrawMode          drawMode
) {
    // TODO
}

void JoltRenderer::DrawText3D(JPH::RVec3Arg position, const std::string_view& text, JPH::ColorArg color, float height) {
    // TODO
}

} // namespace detail
} // namespace plugins
} // namespace debug
} // namespace bl
