#ifndef BLIB_RENDER_DESCRIPTORS_BUFFERSHADERINPUT_HPP
#define BLIB_RENDER_DESCRIPTORS_BUFFERSHADERINPUT_HPP

#include <BLIB/Engine/HeaderHelpers.hpp>
#include <BLIB/Render/Buffers/Alignment.hpp>
#include <BLIB/Render/ShaderResources/ShaderResource.hpp>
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
 * @ingroup Renderer
 */
template<typename TBuffer, std::uint32_t DefaultCapacity>
class BufferShaderResource : public ShaderResource {
public:
    /**
     * @brief Initializes the buffer shader input
     */
    BufferShaderResource()
    : renderer(nullptr) {}

    /**
     * @brief Destroys the buffer
     */
    virtual ~BufferShaderResource() = default;

    /**
     * @brief Creates the buffer if DefaultCapacity is non-zero
     *
     * @param engine The gam engine instance
     * @param Unused
     */
    virtual void init(engine::Engine& engine, RenderTarget&) override {
        renderer = &engine::HeaderHelpers::getRenderer(engine);
        if constexpr (DefaultCapacity > 0) { buffer.create(*renderer, DefaultCapacity); }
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
     * @brief Always returns false
     */
    virtual bool dynamicDescriptorUpdateRequired() const override { return false; }

    /**
     * @brief Always returns false
     */
    virtual bool staticDescriptorUpdateRequired() const override { return false; }

    /**
     * @brief Returns the underlying buffer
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
