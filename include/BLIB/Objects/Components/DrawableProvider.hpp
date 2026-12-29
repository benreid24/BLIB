#ifndef BLIB_OBJECTS_COMPONENTS_DRAWABLEPROVIDER_HPP
#define BLIB_OBJECTS_COMPONENTS_DRAWABLEPROVIDER_HPP

#include <BLIB/Render/Components/DrawableBase.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
/**
 * @brief Helper class to provide access to the drawable component for the object
 *
 * @ingroup Objects
 */
class DrawableProvider {
protected:
    /**
     * @brief Derived classes should return a pointer to the drawable component here
     */
    virtual rc::rcom::DrawableBase* getDrawable() { return nullptr; }

    /**
     * @brief Returns a pointer to the drawable component for this object if one is present
     */
    const rc::rcom::DrawableBase* getDrawable() const { return const_cast<DrawableProvider*>(this)->getDrawable(); }
};

} // namespace bcom
} // namespace obj
} // namespace bl

#endif
