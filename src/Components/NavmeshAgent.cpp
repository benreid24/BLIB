#include <BLIB/Components/NavmeshAgent.hpp>

#include <BLIB/Components/Locomotion3DController.hpp>
#include <BLIB/Components/Navmesh.hpp>
#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Engine/Worlds/World3D.hpp>
#include <BLIB/Systems/PathfindingSystem3D.hpp>
#include <glm/gtx/norm.hpp>

namespace bl
{
namespace com
{
NavmeshAgent::NavmeshAgent(engine::World3D& world, ecs::Entity entity, const Settings& settings)
: agentConfig(&world.getNavmeshAgentGroupTable().getGroupConfig(settings.navGroupId))
, settings(settings)
, entity(entity)
, controller(nullptr)
, currentPoly(0)
, pathRecalculateTimer(0.f)
, registry(nullptr) {
    sys::PathfindingSystem3D* pathfinding =
        &world.engine().systems().registerSystemIfNotExists<sys::PathfindingSystem3D>();
    navmesh = pathfinding->getNavmeshForWorld(entity.getWorldIndex());
    if (!navmesh) {
        BL_LOG_ERROR << "Failed to create navmesh agent for entity " << entity << " because the world has no navmesh";
        return;
    }

    controller = world.engine().ecs().getComponent<Locomotion3DController>(entity);
    if (!controller) {
        BL_LOG_ERROR
            << "Failed to create navmesh agent for entity "
            << entity
            << " because it has no locomotion controller";
    }

    navmeshEntity = pathfinding->getNavmeshEntityForWorld(entity.getWorldIndex());
    world.engine().ecs().addDependency(navmeshEntity, entity);
    registry = &world.engine().ecs();
}

NavmeshAgent::~NavmeshAgent() {
    if (registry) { registry->removeDependency(navmeshEntity, entity); }
}

bool NavmeshAgent::findPath(const glm::vec3& destination, const glm::vec3& faceDir) {
    if (!navmesh) {
        BL_LOG_ERROR << "Failed to create find path for entity " << entity << " because the world has no navmesh";
        return false;
    }
    if (!controller) {
        BL_LOG_ERROR << "Failed to find path for entity " << entity << " because it has no locomotion controller";
        return false;
    }

    path.clear();
    currentPoly          = 0;
    pathRecalculateTimer = 0.f;

    dtQueryFilter   filter; // TODO - do we want to support custom areas & costs?
    dtNavMeshQuery& query          = navmesh->getNavmeshQuery(settings.navGroupId);
    const float     halfExtents[3] = {agentConfig->radius, agentConfig->height, agentConfig->radius};

    dtPolyRef startPoly = 0;
    dtPolyRef endPoly   = 0;
    glm::vec3 startNearestPoint(0.f);
    glm::vec3 endNearestPoint(0.f);

    bool     lastNodeHasDestination = false;
    dtStatus status                 = query.findNearestPoly(
        &destination.x,
        halfExtents,
        &filter,
        &endPoly,
        &endNearestPoint.x,
        &lastNodeHasDestination
    );
    if (status != DT_SUCCESS || (endPoly == 0 && endNearestPoint == glm::vec3(0.f))) {
        BL_LOG_ERROR << "Agent " << entity << " failed to path to position outside of navmesh: " << destination;
        return false;
    }

    const glm::vec3 startPos = controller->getPosition();
    status = query.findNearestPoly(&startPos.x, halfExtents, &filter, &startPoly, &startNearestPoint.x);
    if (status != DT_SUCCESS || (startPoly == 0 && startNearestPoint == glm::vec3(0.f))) {
        BL_LOG_ERROR << "Agent " << entity << " failed to path from position outside of navmesh: " << startPos;
        return false;
    }

    std::vector<dtPolyRef> pathPolys(0, 2048);
    int                    pathLength = 0;
    status                            = query.findPath(
        startPoly,
        endPoly,
        &startNearestPoint.x,
        &endNearestPoint.x,
        &filter,
        pathPolys.data(),
        &pathLength,
        pathPolys.size()
    );
    if (status != DT_SUCCESS && status != DT_BUFFER_TOO_SMALL) {
        BL_LOG_ERROR << "Agent " << entity << " failed to find path from " << startPos << " to " << destination;
        return false;
    }
    if (status == DT_BUFFER_TOO_SMALL) {
        BL_LOG_WARN
            << "Agent "
            << entity
            << " path from "
            << startPos
            << " to "
            << destination
            << " was too long and was truncated";
    }

    path.reserve(pathLength + (lastNodeHasDestination ? 0 : 1));
    for (int i = 0; i < pathLength; ++i) {
        const Navmesh::Poly poly = navmesh->getPoly(settings.navGroupId, pathPolys[i]);
        auto&               node = path.emplace_back();
        node.poly                = pathPolys[i];
        if (i == 0) { node.pos = startNearestPoint; }
        else if (i == pathLength - 1) { node.pos = endNearestPoint; }
        else { node.pos = poly.computeRandomPoint(); }
    }
    if (!lastNodeHasDestination) {
        auto& node = path.emplace_back();
        node.pos   = destination;
        node.poly  = endPoly;
        node.dir   = glm::length2(faceDir) > 0.f ? glm::normalize(faceDir) :
                                                   glm::normalize(destination - endNearestPoint);
    }

    if (path.size() > 1) {
        for (unsigned int i = 0; i < path.size() - 1; ++i) {
            auto& node = path[i];
            node.dir   = glm::normalize(path[i + 1].pos - node.pos);
        }
    }

    return true;
}

NavmeshAgent::UpdateResult NavmeshAgent::update(float dt) {
    // TODO
    return UpdateResult::Idle;
}

} // namespace com
} // namespace bl
