#include <BLIB/Render/Resources/PipelineLayoutCache.hpp>

namespace bl
{
namespace rc
{
namespace res
{
PipelineLayoutCache::PipelineLayoutCache(Renderer& renderer)
: renderer(renderer) {}

vk::PipelineLayout* PipelineLayoutCache::getLayout(vk::PipelineLayout::LayoutParams&& params) {
    const auto result = cache.try_emplace(
        static_cast<const vk::PipelineLayout::LayoutParams&>(params),
        renderer,
        std::forward<vk::PipelineLayout::LayoutParams>(params)
    );
    return &(result.first->second);
}

vk::PipelineLayout* PipelineLayoutCache::getLayout(
    const vk::PipelineLayout&          parent,
    vk::PipelineLayout::LayoutParams&& params
) {
    const auto result = cache.try_emplace(
        static_cast<const vk::PipelineLayout::LayoutParams&>(params),
        parent,
        std::forward<vk::PipelineLayout::LayoutParams>(params)
    );
    return &(result.first->second);
}

void PipelineLayoutCache::cleanup() { cache.clear(); }

} // namespace res
} // namespace rc
} // namespace bl
