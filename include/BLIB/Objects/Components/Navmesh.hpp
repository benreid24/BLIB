#ifndef BLIB_OBJECTS_COMPONENTS_NAVMESH_HPP
#define BLIB_OBJECTS_COMPONENTS_NAVMESH_HPP

#include <BLIB/Components/Navmesh.hpp>
#include <BLIB/Objects/Components/Transform3D.hpp>
#include <BLIB/Objects/Object.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
/**
 * @brief Base class for objects that can provide navmeshes
 *
 * @ingroup Objects
 */
class Navmesh
: protected virtual Object
, protected virtual Transform3D {
public:
    /**
     * @brief Does nothing
     */
    Navmesh();

    /**
     * @brief Does nothing
     */
    virtual ~Navmesh() = default;

    /**
     * @brief Creates a navmesh for the terrain and registers it with the world
     *
     * @param params The parameters to use for navmesh generation
     * @param flags The postprocessing flags to use for navmesh generation
     * @return True if the navmesh was created successfully, false otherwise
     */
    bool createNavmesh(const com::Navmesh::BuildParams& params, const com::Navmesh::PostprocessingFlags& flags = {});

    /**
     * @brief Returns the navmesh component for this terrain
     */
    com::Navmesh* getNavmesh() const { return navmesh; }

protected:
    /**
     * @brief Defined by derived types to provide geometry to Recast
     */
    virtual com::Navmesh::GeometryInput getNavmeshGeometryInput() const = 0;

private:
    com::Navmesh* navmesh;
};

} // namespace bcom
} // namespace obj
} // namespace bl

#endif
