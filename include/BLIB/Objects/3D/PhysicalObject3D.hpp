#ifndef BLIB_OBJECTS_3D_PHYSICALOBJECT3D_HPP
#define BLIB_OBJECTS_3D_PHYSICALOBJECT3D_HPP

#include <BLIB/Objects/Components/Camera3D.hpp>
#include <BLIB/Objects/Components/Physics3D.hpp>
#include <BLIB/Objects/Components/Transform3D.hpp>

namespace bl
{
namespace obj
{
namespace o3d
{
/**
 * @brief Intermediate helper class that bundles the required components for an object to have a physical presence in
 *        the 3d world
 *
 * @ingroup Objects
 */
class PhysicalObject3D
: public virtual bcom::Transform3D
, public virtual bcom::Camera3D
, public virtual bcom::Physics3D {};

} // namespace o3d
} // namespace obj
} // namespace bl

#endif
