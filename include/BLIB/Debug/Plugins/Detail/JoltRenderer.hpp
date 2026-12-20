#ifndef BLIB_DEBUG_PLUGINS_DETAIL_JOLTRENDERER_HPP
#define BLIB_DEBUG_PLUGINS_DETAIL_JOLTRENDERER_HPP

#include <Jolt/Jolt.h>

#include <Jolt/Renderer/DebugRenderer.h>
#include <cstdint>

namespace bl
{
namespace engine
{
class Engine;
}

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

private:
    engine::Engine* engine;
    // TODO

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
