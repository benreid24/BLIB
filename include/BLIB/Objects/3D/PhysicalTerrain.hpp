#ifndef BLIB_OBJECTS_3D_PHYSICALTERRAIN_HPP
#define BLIB_OBJECTS_3D_PHYSICALTERRAIN_HPP

#include <BLIB/Objects/Components/Navmesh.hpp>
#include <BLIB/Objects/Components/Physics3D.hpp>

namespace bl
{
namespace obj
{
namespace o3d
{
class PhysicalTerrain
: public virtual bcom::Physics3D
, public virtual bcom::Navmesh {};

} // namespace o3d
} // namespace obj
} // namespace bl

#endif
