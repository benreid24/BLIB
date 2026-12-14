#include <BLIB/Components/NavmeshAgent.hpp>

#include <BLIB/Components/Locomotion3DController.hpp>
#include <BLIB/Components/Navmesh.hpp>
#include <BLIB/Components/Orientation3D.hpp>
#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Engine/Worlds/World3D.hpp>
#include <BLIB/Systems/PathfindingSystem3D.hpp>
#include <glm/gtx/norm.hpp>

namespace bl
{
namespace com
{
namespace
{
struct CompareResult {
    glm::vec3 dx;
    glm::vec3 dir;
    float     d;
};

CompareResult comparePositions(const glm::vec3& from, const glm::vec3& to, const glm::vec3& fallbackDir) {
    const glm::vec3 dx  = to - from;
    glm::vec3       dir = fallbackDir;
    float           d   = glm::length2(dx);
    if (d > 0.f) {
        dir = glm::normalize(dx);
        d   = glm::sqrt(d);
    }
    return CompareResult{dx, dir, d};
}
} // namespace

NavmeshAgent::NavmeshAgent(engine::World3D& world, ecs::Entity entity, const Settings& settings)
: agentConfig(&world.getNavmeshAgentGroupTable().getGroupConfig(settings.navGroupId))
, settings(settings)
, entity(entity)
, navmesh(nullptr)
, navmeshEntity(ecs::InvalidEntity)
, controller(nullptr)
, currentNode(0)
, pathRecalculateTimer(0.f)
, registry(nullptr) {
    sys::PathfindingSystem3D* pathfinding = world.engine().systems().getSystemMaybe<sys::PathfindingSystem3D>();
    if (!pathfinding) {
        BL_LOG_ERROR
            << "Failed to create navmesh agent for entity "
            << entity
            << " because the pathfinding system is not present";
        return;
    }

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
    currentNode          = 0;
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

    const glm::vec3 startPos             = controller->getPosition();
    bool            firstNodeHasStartPos = false;
    status                               = query.findNearestPoly(
        &startPos.x,
        halfExtents,
        &filter,
        &startPoly,
        &startNearestPoint.x,
        &firstNodeHasStartPos
    );
    if (status != DT_SUCCESS || (startPoly == 0 && startNearestPoint == glm::vec3(0.f))) {
        BL_LOG_ERROR << "Agent " << entity << " failed to path from position outside of navmesh: " << startPos;
        return false;
    }

    std::vector<dtPolyRef> pathPolys(2048, 0);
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

    unsigned int navNodeCount = pathLength;
    if (!lastNodeHasDestination) { ++navNodeCount; }
    if (firstNodeHasStartPos) { --navNodeCount; }
    path.reserve(navNodeCount);
    for (int i = firstNodeHasStartPos ? 1 : 0; i < pathLength; ++i) {
        const Navmesh::Poly poly = navmesh->getPoly(settings.navGroupId, pathPolys[i]);
        auto&               node = path.emplace_back();
        node.poly                = pathPolys[i];
        if (i == 0) { node.pos = startNearestPoint; }
        else if (i == pathLength - 1) { node.pos = endNearestPoint; }
        else { node.pos = poly.computeRandomPoint(); }
    }
    if (!lastNodeHasDestination || path.empty()) {
        auto& node = path.emplace_back();
        node.pos   = destination;
        node.poly  = endPoly;
        if (glm::length2(faceDir) > 0.f) { node.dir = glm::normalize(faceDir); }
        else {
            glm::vec3 fallbackDir = destination - endNearestPoint;
            if (glm::length2(fallbackDir) <= 0.f || lastNodeHasDestination) {
                fallbackDir = destination - startPos;
                if (glm::length2(fallbackDir) <= 0.f) { node.dir = rc::cfg::Constants::ForwardDirection; }
            }
            node.dir = glm::normalize(fallbackDir);
        }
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
    if (!isPathing()) { return UpdateResult::Idle; }

    pathRecalculateTimer += dt;
    if (pathRecalculateTimer >= settings.pathRecalculateInterval) {
        pathRecalculateTimer = 0.f;
        const glm::vec3 dst  = path.back().pos; // need copies bc pass by reference
        const glm::vec3 dir  = path.back().dir;
        if (!findPath(dst, dir)) { return UpdateResult::PathInvalidated; }
    }

    const PathNode* target       = &path[currentNode];
    const glm::vec3 currentPos   = controller->getPosition();
    const glm::vec3 currentDir   = controller->getForwardDir();
    float           currentYaw   = controller->getYaw();
    float           currentPitch = controller->getPitch();

    while (glm::length2(currentPos - target->pos)
           <= settings.arrivalDistanceThreshold * settings.arrivalDistanceThreshold) {
        if (currentNode == path.size() - 1) {
            controller->stop();
            return UpdateResult::ArrivedAtDestination;
        }
        ++currentNode;
        target = &path[currentNode];
    }

    const auto [toTarget, toTargetDir, toTargetDist] = comparePositions(currentPos, target->pos, target->dir);
    const float     nDirFactor = glm::clamp(1.f - toTargetDist / settings.arrivalDistanceThreshold, 0.f, 1.f);
    const glm::vec3 desiredDir = glm::normalize(glm::mix(toTargetDir, target->dir, nDirFactor));

    float moveFactor = 1.f;
    if (currentNode == path.size() - 1) {
        // TODO - take into account move speed?
        moveFactor = glm::clamp(toTargetDist / settings.arrivalDistanceThreshold, 0.f, 1.f);
    }
    controller->move(glm::vec2(toTargetDir.x, toTargetDir.z), moveFactor);

    const Orientation3D desiredOrienation(desiredDir, 0.f);
    const float         desiredYaw   = desiredOrienation.getYaw();
    const float         desiredPitch = desiredOrienation.getPitch();
    const float         tickRotation = controller->getLocomotionSettings().rotationSpeed * dt;

    const float yawDiff   = glm::mod(desiredYaw - currentYaw + 180.f, 360.f) - 180.f;
    const float yawSign   = glm::sign(yawDiff);
    const float yawFactor = yawSign * glm::clamp(std::abs(yawDiff) / tickRotation, 0.f, 1.f);
    controller->rotateYaw(yawFactor);

    const float pitchDiff   = desiredPitch - currentPitch;
    const float pitchSign   = glm::sign(pitchDiff);
    const float pitchFactor = pitchSign * glm::clamp(std::abs(pitchDiff) / tickRotation, 0.f, 1.f);
    controller->rotatePitch(pitchFactor);

    return UpdateResult::StillPathing;
}

bool NavmeshAgent::isPathing() const { return !path.empty(); }

} // namespace com
} // namespace bl
