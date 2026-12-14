#include <BLIB/Systems/PathfindingSystem3D.hpp>

#include <BLIB/Engine/Engine.hpp>

namespace bl
{
namespace sys
{
PathfindingSystem3D::PathfindingSystem3D()
: System(engine::FrameStage::Update0, engine::StateMask::Running)
, agents(nullptr) {}

void PathfindingSystem3D::init(engine::Engine& engine) {
    agents = &engine.ecs().getAllComponents<com::NavmeshAgent>();
    emitter.connect(engine.getSignalChannel()); // TODO - better channel?
    subscribe(engine.ecs().getSignalChannel());
}

com::Navmesh* PathfindingSystem3D::getNavmeshForWorld(std::uint32_t worldIndex) const {
    if (worldIndex >= navmeshes.size()) { return nullptr; }
    return navmeshes[worldIndex].navmesh;
}

ecs::Entity PathfindingSystem3D::getNavmeshEntityForWorld(std::uint32_t worldIndex) const {
    if (worldIndex >= navmeshes.size()) { return ecs::InvalidEntity; }
    return navmeshes[worldIndex].entity;
}

void PathfindingSystem3D::update(std::mutex&, float dt, float, float, float) {
    agents->forEach([this, dt](ecs::Entity e, com::NavmeshAgent& agent) {
        if (!agent.navmesh) { return; }
        const com::NavmeshAgent::UpdateResult result = agent.update(dt);
        switch (result) {
        case com::NavmeshAgent::UpdateResult::ArrivedAtDestination:
            emitter.emit(com::NavmeshAgent::Arrived{e, &agent});
            break;
        case com::NavmeshAgent::UpdateResult::PathInvalidated:
            emitter.emit(com::NavmeshAgent::Failed{e, &agent});
            break;
        default:
            break;
        }
    });
}

void PathfindingSystem3D::process(const ecs::event::ComponentAdded<com::Navmesh>& signal) {
    const unsigned int world = signal.entity.getWorldIndex();
    if (world >= navmeshes.size()) { navmeshes.resize(world + 1); }

    if (navmeshes[world].navmesh != nullptr) {
        BL_LOG_WARN
            << "World "
            << world
            << " already has a navmesh, multiple navmeshes per world are not yet supported";
        return;
    }

    navmeshes[world].entity  = signal.entity;
    navmeshes[world].navmesh = &signal.component;
}

void PathfindingSystem3D::process(const ecs::event::ComponentRemoved<com::Navmesh>& signal) {
    const unsigned int world = signal.entity.getWorldIndex();
    if (world >= navmeshes.size()) { return; }

    if (navmeshes[world].navmesh == &signal.component) {
        navmeshes[world].navmesh = nullptr;
        navmeshes[world].entity  = ecs::InvalidEntity;
    }
}

} // namespace sys
} // namespace bl
