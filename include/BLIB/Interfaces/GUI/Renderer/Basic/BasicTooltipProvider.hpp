#ifndef BLIB_GUI_RENDERER_BASIC_BASICTOOLTIPPROVIDER_HPP
#define BLIB_GUI_RENDERER_BASIC_BASICTOOLTIPPROVIDER_HPP

#include <BLIB/Interfaces/GUI/Renderer/TooltipProvider.hpp>
#include <BLIB/Objects/2D/Rectangle.hpp>
#include <BLIB/Objects/2D/Text.hpp>

namespace bl
{
namespace gui
{
namespace defcoms
{
/**
 * @brief Renders tooltips using a basic rectangle background and text with nice defaults
 *
 * @ingroup GUI
 */
class BasicTooltipProvider : public rdr::TooltipProvider {
public:
    /**
     * @brief Does some basic initialization
     */
    BasicTooltipProvider();

    /**
     * @brief Destroys the provider
     */
    virtual ~BasicTooltipProvider() = default;

    /**
     * @brief Updates the provider
     *
     * @param dt Elapsed time in seconds
     */
    virtual void update(float dt) override;

    /**
     * @brief Called when an element needs a tooltip displayed
     *
     * @param element The element to show the tooltip for
     */
    virtual void displayTooltip(Element* element, const glm::vec2& mousePos) override;

    /**
     * @brief Called when the current tooltip, if any, should be dismissed
     */
    virtual void dismissTooltip() override;

    /**
     * @brief Creates the entities required to render tooltips
     *
     * @param world The world to create entities in
     */
    virtual void doCreate(engine::World& world) override;

    /**
     * @brief Called when the provider should be added to a scene
     *
     * @param overlay The scene to add to
     */
    virtual void doSceneAdd(rc::Overlay* overlay) override;

    /**
     * @brief Called when the provider should be removed from the scene
     */
    virtual void doSceneRemove() override;

    /**
     * @brief Called when an element is destroyed or removed
     *
     * @param element The element being destroyed or removed
     */
    virtual void notifyDestroyed(const Element* element) override;

private:
    Element*            currentElement;
    obj::o2d::Rectangle box;
    obj::o2d::Text      text;
};

} // namespace defcoms
} // namespace gui
} // namespace bl

#endif
