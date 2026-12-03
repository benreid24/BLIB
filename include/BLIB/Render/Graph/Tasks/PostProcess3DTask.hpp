#ifndef BLIB_RENDER_GRAPH_TASKS_POSTPROCESS3D_HPP
#define BLIB_RENDER_GRAPH_TASKS_POSTPROCESS3D_HPP

#include <BLIB/Render/Buffers/IndexBuffer.hpp>
#include <BLIB/Render/Descriptors/Builtin/InputAttachmentInstance.hpp>
#include <BLIB/Render/Graph/Task.hpp>
#include <BLIB/Render/Vulkan/AttachmentImageSet.hpp>
#include <BLIB/Render/Vulkan/Pipeline.hpp>
#include <optional>

namespace bl
{
namespace rc
{
namespace rgi
{
/**
 * @brief Render graph task that performs post-processing for 3D scenes
 *
 * @ingroup Renderer
 */
class PostProcess3DTask : public rg::Task {
public:
    /**
     * @brief Initializes the task
     */
    PostProcess3DTask();

    /**
     * @brief Destroys the task
     */
    virtual ~PostProcess3DTask() = default;

private:
    Renderer*                                   renderer;
    Scene*                                      scene;
    buf::IndexBuffer                            indexBuffer;
    vk::Pipeline*                               pipeline;
    std::optional<dsi::InputAttachmentInstance> colorAttachmentSet;
    std::optional<dsi::InputAttachmentInstance> bloomAttachmentSet;
    std::optional<vk::AttachmentImageSet>       dummyBloomBuffer;

    virtual void create(const rg::InitContext& ctx) override;
    virtual void onGraphInit() override;
    virtual void execute(const rg::ExecutionContext& ctx, rg::Asset* output) override;
    virtual void update(float dt) override;
};

} // namespace rgi
} // namespace rc
} // namespace bl

#endif
