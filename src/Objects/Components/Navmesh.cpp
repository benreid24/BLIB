#include <BLIB/Objects/Components/Navmesh.hpp>

#include <BLIB/Engine/Engine.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
Navmesh::Navmesh()
: navmesh(nullptr) {}

bool Navmesh::createNavmesh(const com::Navmesh::BuildParams& params, const com::Navmesh::PostprocessingFlags& flags) {
    if (!navmesh) { navmesh = engine().ecs().emplaceComponent<com::Navmesh>(this->entity()); }

    return navmesh->build(params, getNavmeshGeometryInput(), flags);
}

} // namespace bcom
} // namespace obj
} // namespace bl
