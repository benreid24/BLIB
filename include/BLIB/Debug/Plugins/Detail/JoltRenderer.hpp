#ifndef BLIB_DEBUG_PLUGINS_DETAIL_JOLTRENDERER_HPP
#define BLIB_DEBUG_PLUGINS_DETAIL_JOLTRENDERER_HPP

#include <Jolt/Jolt.h>

#include <BLIB/Objects/3D/Mesh.hpp>
#include <BLIB/Objects/3D/VertexBuffer.hpp>
#include <Jolt/Renderer/DebugRenderer.h>
#include <array>
#include <atomic>
#include <cstdint>

namespace bl
{
namespace engine
{
class Engine;
class World3D;
} // namespace engine

namespace debug
{
namespace plugins
{
/// Implementation details for debug plugins
namespace detail
{
/**
 * @brief Renderer for Jolt physics debugging
 *
 * @ingroup Debug
 */
class JoltRenderer : public JPH::DebugRenderer {
public:
    /**
     * @brief Creates the renderer
     */
    JoltRenderer();

    /**
     * @brief Destroys the renderer
     */
    virtual ~JoltRenderer() = default;

    /**
     * @brief Initializes the renderer
     *
     * @param engine The game engine instance
     */
    void init(engine::Engine& engine);

    /**
     * @brief Called once per frame to reset instanced draws and accumulated primitives
     */
    void reset();

private:
    struct InstancedBatchDraw {
        obj::o3d::BasicMesh mesh;
        // TODO - buffer for indexed draw

        void create(
            engine::Engine&                   engine,
            const std::vector<Vertex>&        vertices,
            const std::vector<std::uint32_t>& indices,
            std::uint32_t                     specialization
        );
        void reset();
        void add(JPH::RMat44Arg modelMatrix, JPH::ColorArg modelColor);
    };

    struct BatchImpl : public JPH::RefTargetVirtual {
        BatchImpl(engine::Engine& engine, const Triangle* inTriangles, int inTriangleCount);
        BatchImpl(
            engine::Engine&      engine,
            const Vertex*        inVertices,
            int                  inVertexCount,
            const std::uint32_t* inIndices,
            int                  inIndexCount
        );
        virtual ~BatchImpl() = default;

        virtual void AddRef() override { ++refCount; }
        virtual void Release() override {
            if (--refCount == 0) { delete this; }
        }

        engine::Engine&                    engine;
        std::array<InstancedBatchDraw, 12> drawsByPipeline;
        std::vector<Vertex>                sourceVertices;
        std::vector<std::uint32_t>         sourceIndices;

        void                reset();
        InstancedBatchDraw& getDraw(ECullMode cullMode, ECastShadow castShadow, EDrawMode drawMode);

    private:
        std::atomic<std::uint32_t> refCount = 0;
    };

    struct VertexAccumulator {
        obj::o3d::VertexBuffer buffer;

        void create(engine::Engine& engine, std::uint32_t specialization);
        void reset();
        void add(const JPH::Vec3Arg position, JPH::ColorArg color);
    };

    engine::Engine*                  engine;
    VertexAccumulator                accumulatedLines;
    VertexAccumulator                accumulatedTris;
    VertexAccumulator                accumulatedTrisNoShadow;
    std::vector<JPH::Ref<BatchImpl>> batches;

    virtual void DrawLine(const JPH::Vec3Arg inFrom, const JPH::Vec3Arg inTo, JPH::ColorArg inColor) override;

    virtual void DrawTriangle(
        const JPH::Vec3Arg inV1,
        const JPH::Vec3Arg inV2,
        const JPH::Vec3Arg inV3,
        JPH::ColorArg      inColor,
        ECastShadow        shadow
    ) override;

    virtual Batch CreateTriangleBatch(const Triangle* inTriangles, int inTriangleCount) override;

    virtual Batch CreateTriangleBatch(
        const Vertex*        inVertices,
        int                  inVertexCount,
        const std::uint32_t* inIndices,
        int                  inIndexCount
    ) override;

    virtual void DrawGeometry(
        JPH::RMat44Arg     modelMatrix,
        const JPH::AABox&  bounds,
        float              lodScaleSq,
        JPH::ColorArg      modelColor,
        const GeometryRef& geometry,
        ECullMode          cullMode,
        ECastShadow        castShadow,
        EDrawMode          drawMode
    ) override;

    virtual void DrawText3D(
        JPH::RVec3Arg           position,
        const std::string_view& text,
        JPH::ColorArg           color,
        float                   height
    ) override;
};

} // namespace detail
} // namespace plugins
} // namespace debug
} // namespace bl

#endif
