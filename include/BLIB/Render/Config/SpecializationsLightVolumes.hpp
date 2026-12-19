#ifndef BLIB_RENDER_CONFIG_SPECIALIZATIONSLIGHTVOLUMES_HPP
#define BLIB_RENDER_CONFIG_SPECIALIZATIONSLIGHTVOLUMES_HPP

#include <BLIB/Render/Config/PipelineSpecializationId.hpp>

namespace bl
{
namespace rc
{
namespace cfg
{
/**
 * @brief Specialization ids for light volume shaders
 *
 * @ingroup Renderer
 */
struct SpecializationsLightVolumes {
    static constexpr std::uint32_t Sunlight         = PipelineSpecializationId::Main;
    static constexpr std::uint32_t SpotlightShadow  = PipelineSpecializationId::createIdFromIndex(0);
    static constexpr std::uint32_t Spotlight        = PipelineSpecializationId::createIdFromIndex(1);
    static constexpr std::uint32_t PointlightShadow = PipelineSpecializationId::createIdFromIndex(2);
    static constexpr std::uint32_t Pointlight       = PipelineSpecializationId::createIdFromIndex(3);
};

} // namespace cfg
} // namespace rc
} // namespace bl

#endif
