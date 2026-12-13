#ifndef BLIB_OBJECTS_3D_CONTROLLABLEOBJECT3D_HPP
#define BLIB_OBJECTS_3D_CONTROLLABLEOBJECT3D_HPP

#include <BLIB/Objects/3D/PhysicalObject3D.hpp>
#include <BLIB/Objects/Components/NavmeshAgent.hpp>
#include <BLIB/Objects/Components/Physics3DCharacter.hpp>

namespace bl
{
namespace obj
{
namespace o3d
{
/**
 * @brief Intermediate helper class that provides the components for a physical object to be controllable
 *
 * @ingroup Objects
 */
class ControllableObject3D
: public virtual PhysicalObject3D
, public virtual bcom::Physics3DCharacter
, public virtual bcom::NavmeshAgent {};

} // namespace o3d
} // namespace obj
} // namespace bl

#endif
