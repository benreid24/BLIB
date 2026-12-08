#include <BLIB/Objects/Components/Navmesh.hpp>

#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Engine/Worlds/World3D.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
Navmesh::Navmesh()
: navmesh(nullptr) {}

bool Navmesh::createNavmesh(const com::Navmesh::BuildParams& params, const com::Navmesh::PostprocessingFlags& flags) {
    auto world = engine().getWorldChecked<engine::World3D>(entity().getWorldIndex());
    if (!world.isValid()) {
        BL_LOG_ERROR << "Cannot create navmesh for entity " << entity() << " because it is not in a 3d world";
        return false;
    }

    if (!navmesh) { navmesh = engine().ecs().emplaceComponent<com::Navmesh>(this->entity()); }

    return navmesh->build(world->getNavmeshAgentGroupTable(), params, getNavmeshGeometryInput(), flags);
}

} // namespace bcom
} // namespace obj
} // namespace bl
