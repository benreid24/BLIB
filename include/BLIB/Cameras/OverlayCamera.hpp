#ifndef BLIB_CAMERAS_OVERLAYCAMERA_HPP
#define BLIB_CAMERAS_OVERLAYCAMERA_HPP

#include <BLIB/Cameras/Camera.hpp>
#include <optional>

namespace bl
{
namespace cam
{
/**
 * @brief Special camera that provides a fixed view for overlays
 *
 * @ingroup Renderer
 */
class OverlayCamera : public Camera {
public:
    /// The minimum depth for objects rendered in overlays
    static constexpr float MaxDepth = 1000.f;

    /// The maximum depth for objects rendered in overlays
    static constexpr float MinDepth = -1000.f;

    /**
     * @brief Creates the overlay camera
     */
    OverlayCamera();

    /**
     * @brief Destroys the overlay camera
     */
    virtual ~OverlayCamera() = default;

    /**
     * @brief Configures the width and height of the virtual coordinate space for all overlays. The
     *        engine configs "blib.overlay.width" and "blib.overlay.height" are used to populate the
     *        default if present, otherwise (1.f, 1.f) is used
     *
     * @param width The width in units
     * @param height The height in units
     */
    static void setOverlayCoordinateSpace(float width, float height);

    /**
     * @brief Returns the size of the Overlay coordinate space
     */
    static const glm::vec2& getOverlayCoordinateSpace();

    /**
     * @brief Ensures that the overlay coordinate space is current
     *
     * @param dt Ignored
     */
    virtual void update(float dt) override;

    /**
     * @brief Returns the size of the rendered pane in camera units
     */
    virtual glm::vec2 getViewerSize() const override;

    /**
     * @brief Returns the position that the camera is observing from
     */
    virtual glm::vec3 getObserverPosition() const override;

    /**
     * @brief Sets the coordinate space for this specific overlay camera
     *
     * @param override The coordinate space to use, regardless of global value
     */
    void setCoordinateSpaceOverride(const glm::vec2& override);

private:
    unsigned int             settingVersion;
    std::optional<glm::vec2> coordSpaceOverride;

    virtual void refreshViewMatrix(glm::mat4& view) override;
    virtual void refreshProjMatrix(glm::mat4& proj, const VkViewport& viewport) override;
};

} // namespace cam
} // namespace bl

#endif
