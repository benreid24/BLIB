#ifndef BLIB_RENDER_CONFIG_SPECIALIZATIONS3D_HPP
#define BLIB_RENDER_CONFIG_SPECIALIZATIONS3D_HPP

#include <BLIB/Render/Config/PipelineSpecializationId.hpp>

namespace bl
{
namespace rc
{
namespace cfg
{
/**
 * @brief Built-in specializations for 3D pipelines
 *
 * @ingroup Renderer
 */
struct Specializations3D {
    static constexpr std::uint32_t LightingDisabled    = PipelineSpecializationId::createIdFromIndex(0);
    static constexpr std::uint32_t StencilWriteNoTest  = PipelineSpecializationId::createIdFromIndex(1);
    static constexpr std::uint32_t StencilTestNoWrite  = PipelineSpecializationId::createIdFromIndex(2);
    static constexpr std::uint32_t StencilWriteAndTest = PipelineSpecializationId::createIdFromIndex(3);
    static constexpr std::uint32_t DepthTestDisabled   = PipelineSpecializationId::createIdFromIndex(4);
    static constexpr std::uint32_t DepthWriteDisabled  = PipelineSpecializationId::createIdFromIndex(5);
    static constexpr std::uint32_t PrimitivePoints     = PipelineSpecializationId::createIdFromIndex(6);
    static constexpr std::uint32_t PrimitiveLines      = PipelineSpecializationId::createIdFromIndex(7);
    static constexpr std::uint32_t WideLines2          = PipelineSpecializationId::createIdFromIndex(8);
    static constexpr std::uint32_t FaceCullingDisabled = PipelineSpecializationId::createIdFromIndex(9);
    static constexpr std::uint32_t PolygonModePoints   = PipelineSpecializationId::createIdFromIndex(10);
    static constexpr std::uint32_t PolygonModeLines    = PipelineSpecializationId::createIdFromIndex(11);
};

} // namespace cfg
} // namespace rc
} // namespace bl

#endif
