#ifndef BLIB_RENDER_RESOURCES_SHADERMODULECACHE_HPP
#define BLIB_RENDER_RESOURCES_SHADERMODULECACHE_HPP

#include <BLIB/Vulkan.hpp>
#include <string>
#include <unordered_map>

namespace bl
{
namespace as
{
class Repository;
}

namespace rc
{
class Renderer;

namespace vk
{
struct VulkanLayer;
}

namespace res
{
/**
 * @brief Basic cache for shaders to avoid re-loading/re-compiling the same shaders
 *
 * @ingroup Renderer
 */
class ShaderModuleCache {
public:
    /**
     * @brief Loads a new shader
     *
     * @param path The path to the shader
     * @return The new or existing shader. Nullptr on error
     */
    VkShaderModule loadShader(const std::string& path);

private:
    as::Repository*                                 repo;
    VkDevice                                        device;
    std::unordered_map<std::string, VkShaderModule> cache;

    ShaderModuleCache() = default;
    void init(as::Repository& repo, VkDevice device);
    void cleanup();

    friend struct vk::VulkanLayer;
    friend class bl::rc::Renderer;
};

} // namespace res
} // namespace rc
} // namespace bl

#endif
