#include <BLIB/Debug/Plugins/Detail/JoltRenderer.hpp>

#include <BLIB/Cameras/3D/Camera3D.hpp>
#include <BLIB/Components/RenderInstanceBuffer.hpp>
#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Render/Config/Specializations3D.hpp>

// TODO - remove
#include <BLIB/Components/Color.hpp>
#include <BLIB/Objects/3D/InstancedObject3D.hpp>
#include <BLIB/Objects/Components/InstanceGroup.hpp>

namespace bl
{
namespace debug
{
namespace plugins
{
namespace detail
{
namespace
{
constexpr std::uint32_t InitialVertexCapacity = 1024;

struct InstancePayload {
    JPH::Mat44 modelMatrix;
    glm::vec4  color;
};

using InstanceBufferComponent = com::RenderInstanceBuffer<InstancePayload>;

// TODO - shader resource
// TODO - descriptor binding
// TODO - descriptor set
// TODO - pipeline + shaders
//
// TODO - add instance groups to base drawable classes
// TODO - create physics shape component + refactor object classes & components
// TODO - add color component object class
// TODO - create instanced object class, inherits from transform, color, physics shape
// TODO - physics shape class support creating in instanced mode to inherit shape from instance group
//        - consider just treating physics3D as the source there and avoid larger refactor and split

} // namespace

JoltRenderer::JoltRenderer()
: engine(nullptr) {}

void JoltRenderer::init(engine::Engine& engine) {
    Initialize();

    // TODO - init
    // TODO - need to put objects in correct scene(s)
}

void JoltRenderer::reset() {
    accumulatedLines.reset();
    accumulatedTris.reset();
    accumulatedTrisNoShadow.reset();
    for (BatchImpl* batch : batches) { batch->reset(); }
}

void JoltRenderer::DrawLine(const JPH::Vec3Arg inFrom, const JPH::Vec3Arg inTo, JPH::ColorArg inColor) {
    accumulatedLines.add(inFrom, inColor);
    accumulatedLines.add(inTo, inColor);
}

void JoltRenderer::DrawTriangle(
    const JPH::Vec3Arg inV1,
    const JPH::Vec3Arg inV2,
    const JPH::Vec3Arg inV3,
    JPH::ColorArg      inColor,
    ECastShadow        shadow
) {
    VertexAccumulator& accumulator = shadow == ECastShadow::On ? accumulatedTris : accumulatedTrisNoShadow;
    accumulator.add(inV1, inColor);
    accumulator.add(inV2, inColor);
    accumulator.add(inV3, inColor);
}

JoltRenderer::Batch JoltRenderer::CreateTriangleBatch(const Triangle* inTriangles, int inTriangleCount) {
    BatchImpl* batch = new BatchImpl(*engine, inTriangles, inTriangleCount);
    batches.push_back(batch);
    return batch;
}

JoltRenderer::Batch JoltRenderer::CreateTriangleBatch(
    const Vertex*        inVertices,
    int                  inVertexCount,
    const std::uint32_t* inIndices,
    int                  inIndexCount
) {
    BatchImpl* batch = new BatchImpl(*engine, inVertices, inVertexCount, inIndices, inIndexCount);
    batches.push_back(batch);
    return batch;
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
    const LOD*           lod = geometry->mLODs.data();
    const cam::Camera3D* cam = engine->getPlayer().getRenderObserver().getCurrentCamera<cam::Camera3D>();
    if (cam) {
        const glm::vec3 pos = cam->getPosition();
        lod                 = &geometry->GetLOD(JPH::Vec3(pos.x, pos.y, pos.z), bounds, lodScaleSq);
    }

    BatchImpl*          batch = static_cast<BatchImpl*>(lod->mTriangleBatch.GetPtr());
    InstancedBatchDraw& draw  = batch->getDraw(cullMode, castShadow, drawMode);
    draw.add(modelMatrix, modelColor);
}

void JoltRenderer::DrawText3D(JPH::RVec3Arg position, const std::string_view& text, JPH::ColorArg color, float height) {
    // TODO
}

void JoltRenderer::VertexAccumulator::create(engine::Engine& engine, std::uint32_t specialization) {
    buffer.create(engine.debug().getWorld(), InitialVertexCapacity);
    buffer.material().setPipelineSpecializations(specialization);
    // TODO - need to put objects in correct scene(s)
}

void JoltRenderer::VertexAccumulator::reset() { buffer.component().getDrawParametersForEdit().vertexCount = 0; }

void JoltRenderer::VertexAccumulator::add(const JPH::Vec3Arg position, JPH::ColorArg color) {
    // TODO - ensure capacity, add vertex, increment vertex count
}

JoltRenderer::BatchImpl::BatchImpl(engine::Engine& engine, const Triangle* inTriangles, int inTriangleCount)
: engine(engine) {
    // TODO
}

JoltRenderer::BatchImpl::BatchImpl(
    engine::Engine&      engine,
    const Vertex*        inVertices,
    int                  inVertexCount,
    const std::uint32_t* inIndices,
    int                  inIndexCount
)
: engine(engine) {
    // TODO
}

void JoltRenderer::BatchImpl::reset() {
    for (InstancedBatchDraw& draw : drawsByPipeline) { draw.reset(); }
}

JoltRenderer::InstancedBatchDraw& JoltRenderer::BatchImpl::getDraw(
    ECullMode   cullMode,
    ECastShadow castShadow,
    EDrawMode   drawMode
) {
    constexpr std::size_t ShadowC = 2;
    constexpr std::size_t ModeC   = 2;
    const std::size_t     i       = static_cast<std::size_t>(cullMode) * ShadowC * ModeC
                                  + static_cast<std::size_t>(castShadow) * ModeC
                                  + static_cast<std::size_t>(drawMode);
    InstancedBatchDraw&   draw    = drawsByPipeline[i];
    if (!draw.mesh.exists()) {
        std::uint32_t spec = 0;
        switch (cullMode) {
        case ECullMode::CullBackFace:
            // TODO
            break;
        case ECullMode::CullFrontFace:
            // TODO
            break;
        case ECullMode::Off:
            spec |= rc::cfg::Specializations3D::FaceCullingDisabled;
            break;
        }
        switch (drawMode) {
        case EDrawMode::Solid:
            // noop
            break;
        case EDrawMode::Wireframe:
            spec |= rc::cfg::Specializations3D::PolygonModeLines;
            break;
        }
        if (castShadow == ECastShadow::Off) {
            // TODO - different material pipeline for no shadow
        }
        draw.create(engine, sourceVertices, sourceIndices, spec);
    }
    return draw;
}

void JoltRenderer::InstancedBatchDraw::create(
    engine::Engine&                   engine,
    const std::vector<Vertex>&        vertices,
    const std::vector<std::uint32_t>& indices,
    std::uint32_t                     specialization
) {
    // TODO
}

void JoltRenderer::InstancedBatchDraw::reset() { mesh.component().getDrawParametersForEdit().instanceCount = 0; }

void JoltRenderer::InstancedBatchDraw::add(JPH::RMat44Arg modelMatrix, JPH::ColorArg modelColor) {
    // TODO - add to instance buffer
    mesh.component().getDrawParametersForEdit().instanceCount += 1;
}

} // namespace detail
} // namespace plugins
} // namespace debug
} // namespace bl
