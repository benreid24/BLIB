#ifndef BLIB_RENDER_DESCRIPTORS_STATICBUFFERSHADERINPUT_HPP
#define BLIB_RENDER_DESCRIPTORS_STATICBUFFERSHADERINPUT_HPP

#include <BLIB/Engine/HeaderHelpers.hpp>
#include <BLIB/Render/ShaderResources/BufferShaderResource.hpp>
#include <cstdint>
#include <type_traits>

namespace bl
{
namespace rc
{
namespace sr
{
/**
 * @brief Lightweight shader input wrapping a buffer that can be used for uniforms or SSBOs
 *
 * @tparam TBuffer The type of buffer to create
 * @tparam DefaultCapacity Optional size to create the buffer with on init
 * @tparam FullTransfer True to automatically transfer the full buffer every frame
 * @ingroup Renderer
 */
template<typename TBuffer, std::uint32_t DefaultCapacity, bool FullTransfer = false>
class StaticBufferShaderResource : public BufferShaderResource {
public:
    /**
     * @brief Initializes the buffer shader input
     */
    StaticBufferShaderResource()
    : renderer(nullptr) {}

    /**
     * @brief Destroys the buffer
     */
    virtual ~StaticBufferShaderResource() = default;

    /**
     * @brief Creates the buffer if DefaultCapacity is non-zero
     *
     * @param engine The gam engine instance
     * @param Unused
     */
    virtual void init(engine::Engine& engine, RenderTarget&) override {
        renderer = &engine::HeaderHelpers::getRenderer(engine);
        if constexpr (DefaultCapacity > 0) { buffer.create(*renderer, DefaultCapacity); }
        if constexpr (FullTransfer) {
            buffer.transferEveryFrame();
            buffer.setCopyFullRange(true);
        }
    }

    /**
     * @brief Does nothing, the destructor handles releasing the buffer
     */
    virtual void cleanup() override {}

    /**
     * @brief Queues immediate transfer if the buffer derives from Transferable
     */
    virtual void performTransfer() override {
        if constexpr (std::is_base_of_v<tfr::Transferable, TBuffer>) {
            buffer.queueTransfer(tfr::Transferable::SyncRequirement::Immediate);
        }
    }

    /**
     * @brief Does nothing. Derived classes may copy source data into the buffer here
     */
    virtual void copyFromSource() override {}

    /**
     * @brief Returns the underlying buffer for the given frame index
     *
     * @param Unused
     * @param frameIndex The frame index to get the buffer for
     * @param Unused
     */
    virtual const vk::Buffer& getBuffer(UpdateSpeed, std::uint32_t frameIndex, std::uint32_t) const override {
        return buffer.getBuffer(frameIndex);
    }

    /**
     * @brief Returns a reference to the underlying buffer
     */
    TBuffer& getBuffer() { return buffer; }

protected:
    Renderer* renderer;
    TBuffer   buffer;
};

} // namespace sr
} // namespace rc
} // namespace bl

#endif
