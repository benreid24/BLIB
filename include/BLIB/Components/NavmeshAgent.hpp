#ifndef BLIB_COMPONENTS_NAVMESHPHYSICSPATHER_HPP
#define BLIB_COMPONENTS_NAVMESHPHYSICSPATHER_HPP

#include <BLIB/AI/NavmeshAgentConfig.hpp>
#include <BLIB/ECS/Entity.hpp>
#include <DetourNavMeshQuery.h>
#include <glm/glm.hpp>
#include <mutex>
#include <vector>

namespace bl
{
namespace ecs
{
class Registry;
}
namespace sys
{
class PathfindingSystem3D;
}
namespace engine
{
class World3D;
}

namespace com
{
class Navmesh;
class Locomotion3DController;

/**
 * @brief Component for pathing a 3d entity along a navmesh using physics
 *
 * @ingroup Components
 */
class NavmeshAgent {
public:
    /**
     * @brief Fired on the engine signal channel when an agent arrives where it was pathing to
     */
    struct Arrived {
        ecs::Entity   entity;
        NavmeshAgent* agent;
    };

    /**
     * @brief Fired on the engine signal channel when an agent fails to find a path to its destination
     */
    struct Failed {
        ecs::Entity   entity;
        NavmeshAgent* agent;
    };

    /**
     * @brief Settings used to configure the agent
     */
    struct Settings {
        /// The id of the agent group this belongs to
        ai::nav::NavmeshAgentGroupId navGroupId = ai::nav::NavmeshAgentConfig::DefaultGroupId;

        /// Distance in world units that the agent will start rotating towards the next node while approaching the
        /// current node. Larger values result in smoother movement but too large can look unnatural
        float nodeApproachDistanceBeforeTurning = 0.5f;

        /// Interval in seconds that the path is recalculated on to route around dynamic obstacles
        float pathRecalculateInterval = 1.f;

        /// The distance in world units at which the agent is considered at a node or destination. Going lower than
        /// 0.05f is not recommended due to jitter
        float arrivalDistanceThreshold = 0.05f;
    };

    /**
     * @brief The result of an update call
     */
    enum struct UpdateResult {
        ArrivedAtDestination,
        StillPathing,
        PathInvalidated,
        Idle
    };

    /**
     * @brief Creates the pather for the given entity in the world
     *
     * @param world The world the entity is in
     * @param entity The entity to create the pather for
     * @param settings The settings to use for the agent
     */
    NavmeshAgent(engine::World3D& world, ecs::Entity entity, const Settings& settings);

    /**
     * @brief Cleans up ECS dependencies
     */
    ~NavmeshAgent();

    /**
     * @brief Finds the path to the given destination and stores it
     *
     * @param destination The position to path to
     * @param faceDir The direction to face on arrival
     * @return True if a path was found, false if not
     */
    bool findPath(const glm::vec3& destination, const glm::vec3& faceDir = glm::vec3(0.f));

    /**
     * @brief Stops character movement and pathing
     */
    void stop();

    /**
     * @brief Performs pathfinding if the entity is currently pathing. Called by PathfindingSystem3D
     *
     * @param dt Elapsed engine time in seconds
     */
    UpdateResult update(float dt);

    /**
     * @brief Returns whether or not the entity is currently pathing
     */
    bool isPathing() const;

private:
    struct PathNode {
        glm::vec3 pos;
        glm::vec3 dir;
        dtPolyRef poly;
    };

    mutable std::mutex                 mutex;
    const ai::nav::NavmeshAgentConfig* agentConfig;
    Settings                           settings;
    ecs::Entity                        entity;
    ecs::Entity                        navmeshEntity;
    Navmesh*                           navmesh;
    ecs::Registry*                     registry;
    Locomotion3DController*            controller;
    std::vector<PathNode>              path;
    unsigned int                       currentNode;
    float                              pathRecalculateTimer;

    void stopLocked();
    bool isPathingLocked() const;
    bool findPathLocked(const glm::vec3& destination, const glm::vec3& faceDir);

    friend class sys::PathfindingSystem3D;
};

} // namespace com
} // namespace bl

#endif
