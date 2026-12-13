#include <BLIB/Objects/Components/NavmeshAgent.hpp>

#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Engine/Worlds/World3D.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
NavmeshAgent::NavmeshAgent()
: agent(nullptr) {}

void NavmeshAgent::createNavmeshAgent(const com::NavmeshAgent::Settings& settings) {
    if (agent) {
        BL_LOG_WARN
            << "Navmesh agent already created for entity "
            << entity()
            << ". Ignoring request to create a new navmesh agent";
        return;
    }
    engine::World3D* world = engine().getWorldChecked<engine::World3D>(entity().getWorldIndex()).get();
    if (!world) {
        BL_LOG_ERROR
            << "Failed to create navmesh agent for entity "
            << entity()
            << " because the world is not a 3D world";
        return;
    }
    agent = engine().ecs().emplaceComponent<com::NavmeshAgent>(entity(), *world, entity(), settings);
}

} // namespace bcom
} // namespace obj
} // namespace bl
