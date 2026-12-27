#ifndef BLIB_OBJECTS_COMPONENTS_COLOR_HPP
#define BLIB_OBJECTS_COMPONENTS_COLOR_HPP

#include <BLIB/Components/Color.hpp>
#include <BLIB/ECS/EntityBacked.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
/**
 * @brief Base class that provides a color component for objects
 *
 * @ingroup Objects
 */
class Color : protected virtual ecs::EntityBacked {
public:
    /**
     * @brief Does nothing
     */
    Color()
    : color(nullptr) {}

    /**
     * @brief Creates and sets the color component on this object, or just sets the color if component already exists
     *
     * @param c The color to make the object
     */
    void addColor(const rc::Color& c);

    /**
     * @brief Returns the color component on the object
     */
    com::Color* getColor() { return color; }

    /**
     * @brief Returns the color component on the object
     */
    const com::Color* getColor() const { return color; }

private:
    com::Color* color;
};

} // namespace bcom
} // namespace obj
} // namespace bl

#endif
