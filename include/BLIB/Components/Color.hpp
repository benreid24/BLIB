#ifndef BLIB_COMPONENTS_COLOR_HPP
#define BLIB_COMPONENTS_COLOR_HPP

#include <BLIB/Components/RenderComponentBuffer.hpp>
#include <BLIB/Render/Color.hpp>
#include <BLIB/Render/Components/ShaderResourceComponentBase.hpp>
#include <cstdint>

namespace bl
{
namespace com
{
/**
 * @brief Basic component to store a color on an entity
 *
 * @ingroup Components
 */
class Color : public rc::rcom::ShaderResourceComponentBase<Color, glm::vec4, rc::Color> {
public:
    /**
     * @brief Creates the color component with the default color
     */
    Color()
    : color() {}

    /**
     * @brief Creates the color component with the given color
     *
     * @param c The color to be
     */
    Color(const rc::Color& c)
    : color(c) {}

    /**
     * @brief Creates the color component with the given color
     *
     * @param c The color to be
     */
    Color(const glm::vec4& c)
    : color(c) {}

    /**
     * @brief Destroys the color component
     */
    virtual ~Color() = default;

    /**
     * @brief Updates the color of the component and marks for transfer if being used in a shader resource
     *
     * @param c The new color to be
     */
    void setColor(const rc::Color& c) {
        color = c;
        this->markDirty();
    }

    /**
     * @brief Updates the color of the component and marks for transfer if being used in a shader resource
     *
     * @param c The new color to be
     */
    void setColor(const glm::vec4& c) {
        color = c;
        this->markDirty();
    }

    /**
     * @brief Updates the color of the component and marks for transfer if being used in a shader resource
     *
     * @param c The new color to be
     */
    void setColor(const glm::vec3& c) {
        color = rc::Color(c.x, c.y, c.z);
        this->markDirty();
    }

    /**
     * @brief Updates the color of the component and marks for transfer if being used in a shader resource
     *
     * @param c The new color to be
     */
    void setColor(std::uint8_t r, std::uint8_t g, std::uint8_t b, std::uint8_t a = 255) {
        color = rc::Color(r, g, b, a);
        this->markDirty();
    }

    /**
     * @brief Returns the color of the component
     */
    rc::Color getColor() const { return color; }

    /**
     * @brief Returns the color of the component
     */
    const glm::vec4& getColorVec() const { return color; }

    /**
     * @brief Returns the color of the component
     */
    glm::vec3 getColorVec3() const { return color; }

    /**
     * @brief Returns the color of the component
     */
    sf::Color getSfColor() const { return color; }

    /**
     * @brief PRovides a default color of white for objects that do not have a color component
     *
     * @param payload The renderer payload to set
     */
    static void setDefaultShaderPayload(glm::vec4& payload) { payload = rc::Color(1.f, 1.f, 1.f, 1.f); }

    /**
     * @brief PRovides a default color of white for objects that do not have a color component
     *
     * @param payload The renderer payload to set
     */
    static void setDefaultShaderPayload(rc::Color& payload) { payload = rc::Color(1.f, 1.f, 1.f, 1.f); }

private:
    rc::Color color;

    virtual void refreshShaderPayload(glm::vec4& payload) override { payload = color; }

    virtual void refreshShaderPayload(rc::Color& payload) override { payload = color; }
};

/**
 * @brief Specialization of the RenderComponentBuffer component for storing colors
 *
 * @ingroup Components
 */
using ColorRenderComponentBuffer = RenderComponentBuffer<glm::vec4, RenderBufferComponent<glm::vec4, Color>>;

} // namespace com
} // namespace bl

#endif
