#ifndef BLIB_RENDER_SHADERRESOURCES_BUFFERSHADERRESOURCE_HPP
#define BLIB_RENDER_SHADERRESOURCES_BUFFERSHADERRESOURCE_HPP

#include <BLIB/Render/ShaderResources/ShaderResource.hpp>
#include <BLIB/Render/Vulkan/Buffer.hpp>

namespace bl
{
namespace rc
{
namespace sr
{
/**
 * @brief Base interface for shader resources that provide bindable buffers
 *
 * @ingroup Renderer
 */
class BufferShaderResource : public ShaderResource {
public:
    /**
     * @brief Derived classes should return the buffer to bind for the given parameters
     *
     * @param speed The update speed of the requested buffer
     * @param frameIndex The frame index of the requested buffer
     * @param objectSceneIndex The index of the object the buffer is requested for. Bindless resources can ignore
     * @return A reference to the buffer to bind for the given permutation of parameters
     */
    virtual const vk::Buffer& getBuffer(
        UpdateSpeed   speed,
        std::uint32_t frameIndex,
        std::uint32_t objectSceneIndex
    ) const = 0;
};

} // namespace sr
} // namespace rc
} // namespace bl

#endif
