#ifndef BLIB_RENDER_CONFIG_DESCRIPTORFAMILY3D_HPP
#define BLIB_RENDER_CONFIG_DESCRIPTORFAMILY3D_HPP

namespace bl
{
namespace rc
{
namespace cfg
{
/**
 * @brief Collection of descriptor family ids used by the default 3d pipelines
 *
 * @ingroup Renderer
 */
struct DescriptorFamily3D {
    /// The default descriptor family which provides bindless buffers for all objects
    static constexpr std::uint32_t DefaultBindless = 0;

    /// Descriptor family which provides per-object buffers for instanced rendering
    static constexpr std::uint32_t InstancedBindful = 1;
};

} // namespace cfg
} // namespace rc
} // namespace bl

#endif
