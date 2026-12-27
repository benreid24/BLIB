#ifndef BLIB_ECS_DEPENDENCY_HPP
#define BLIB_ECS_DEPENDENCY_HPP

#include <BLIB/ECS/DependencyDestructionBehavior.hpp>
#include <BLIB/ECS/Entity.hpp>

namespace bl
{
namespace ecs
{
/**
 * @brief Basic struct which encodes a dependency that an entity may have on another
 *
 * @ingroup ECS
 */
struct Dependency {
    ecs::Entity                   entity   = InvalidEntity;
    DependencyDestructionBehavior behavior = DependencyDestructionBehavior::BlockResourceDestruction;
};

} // namespace ecs
} // namespace bl

#endif
