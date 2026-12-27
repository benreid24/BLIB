#ifndef BLIB_ECS_DEPENDENCYDESTRUCTIONBEHAVIOR_HPP
#define BLIB_ECS_DEPENDENCYDESTRUCTIONBEHAVIOR_HPP

#include <cstdint>

namespace bl
{
namespace ecs
{
/**
 * @brief Defines the behavior of entity dependencies when depended on entities are destroyed
 *
 * @ingroup ECS
 */
enum struct DependencyDestructionBehavior : std::uint8_t {
    /// The dependent entity will block destruction of the entity it depends on
    BlockResourceDestruction = 0,

    /// The dependent entity will be destroyed when the entity it depends on is destroyed
    DestroyDependent = 1,
};

} // namespace ecs
} // namespace bl

#endif
