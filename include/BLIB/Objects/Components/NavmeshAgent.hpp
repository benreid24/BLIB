#ifndef BLIB_OBJECTS_COMPONENTS_NAVMESHAGENT_HPP
#define BLIB_OBJECTS_COMPONENTS_NAVMESHAGENT_HPP

#include <BLIB/Components/NavmeshAgent.hpp>
#include <BLIB/ECS/EntityBacked.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
/**
 * @brief Component class for objects that can have navmesh agents attached to them
 *
 * @ingroup Objects
 */
class NavmeshAgent : public virtual ecs::EntityBacked {
public:
    /**
     * @brief Does nothing
     */
    NavmeshAgent();

    /**
     * @brief Does nothing
     */
    virtual ~NavmeshAgent() = default;

    /**
     * @brief Creates the navmesh agent component on the entity
     *
     * @param settings The settings to use when creating the agent
     */
    void createNavmeshAgent(const com::NavmeshAgent::Settings& settings = com::NavmeshAgent::Settings());

    /**
     * @brief Returns the navmesh agent on the entity
     */
    com::NavmeshAgent* getNavmeshAgent() { return agent; }

private:
    com::NavmeshAgent* agent;
};

} // namespace bcom
} // namespace obj
} // namespace bl

#endif
