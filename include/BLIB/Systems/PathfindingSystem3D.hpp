#ifndef BLIB_SYSTEMS_PATHFINDINGSYSTEM3D_HPP
#define BLIB_SYSTEMS_PATHFINDINGSYSTEM3D_HPP

#include <BLIB/Components/Navmesh.hpp>
#include <BLIB/Components/NavmeshAgent.hpp>
#include <BLIB/ECS/ComponentPool.hpp>
#include <BLIB/Engine/System.hpp>
#include <BLIB/Signals/Emitter.hpp>
#include <BLIB/Signals/Listener.hpp>
#include <vector>

namespace bl
{
namespace sys
{
/**
 * @brief System for performing pathfinding in 3d worlds
 *
 * @ingroup Systems
 */
class PathfindingSystem3D
: public engine::System
, public sig::Listener<ecs::event::ComponentAdded<com::Navmesh>, ecs::event::ComponentRemoved<com::Navmesh>> {
public:
    /**
     * @brief Creates the system
     */
    PathfindingSystem3D();

    /**
     * @brief Destroys the system
     */
    virtual ~PathfindingSystem3D() = default;

    /**
     * @brief Returns the navmesh for the given world index
     *
     * @param worldIndex The index of the world to get the navmesh for
     * @return The navmesh or nullptr if none exists
     */
    com::Navmesh* getNavmeshForWorld(std::uint32_t worldIndex) const;

    /**
     * @brief Returns the entity id of the entity that owns the navmesh for the given world
     *
     * @param worldIndex The world to get the navmesh entity for
     * @return The entity id of the navmesh owner. May be InvalidEntity
     */
    ecs::Entity getNavmeshEntityForWorld(std::uint32_t worldIndex) const;

private:
    struct WorldNavmeshes {
        ecs::Entity   entity  = ecs::InvalidEntity;
        com::Navmesh* navmesh = nullptr;
    };

    std::vector<WorldNavmeshes>                                         navmeshes;
    ecs::ComponentPool<com::NavmeshAgent>*                              agents;
    sig::Emitter<com::NavmeshAgent::Arrived, com::NavmeshAgent::Failed> emitter;

    virtual void init(engine::Engine& engine) override;
    virtual void update(std::mutex& stageMutex, float dt, float realDt, float residual, float realResidual) override;

    virtual void process(const ecs::event::ComponentAdded<com::Navmesh>& signal) override;
    virtual void process(const ecs::event::ComponentRemoved<com::Navmesh>& signal) override;
};

} // namespace sys
} // namespace bl

#endif
