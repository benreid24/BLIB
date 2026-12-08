#ifndef BLIB_AI_NAVMESHAGENTCONFIG_HPP
#define BLIB_AI_NAVMESHAGENTCONFIG_HPP

#include <glm/glm.hpp>

namespace bl
{
namespace ai
{
/// Collection of classes and types for navmesh pathfinding
namespace nav
{
/**
 * @brief Identifier used to id a navmesh agent group
 *
 * @ingroup AI
 */
using NavmeshAgentGroupId = unsigned int;

/**
 * @brief Parameters used for navmesh creation for an agent group
 *
 * @ingroup AI
 */
struct NavmeshAgentConfig {
    float     height                   = 2.f;
    float     radius                   = 0.5f;
    float     maxClimb                 = 0.9f;
    float     maxSlopeAngleDegrees     = 45.f;
    glm::vec3 topLeftBoundOverride     = glm::vec3(0.f);
    glm::vec3 bottomRightBoundOverride = glm::vec3(0.f);

    static constexpr NavmeshAgentGroupId DefaultGroupId = 0;
    static constexpr NavmeshAgentGroupId SmallGroupId   = 1;
    static constexpr NavmeshAgentGroupId LargeGroupId   = 2;

    /**
     * @brief Returns the config for the default agent group
     */
    static constexpr NavmeshAgentConfig Default() { return NavmeshAgentConfig(); }

    /**
     * @brief Returns the config for the default small agent group
     */
    static constexpr NavmeshAgentConfig Small() {
        return NavmeshAgentConfig{.height = 1.f, .radius = 0.25f, .maxClimb = 0.5f, .maxSlopeAngleDegrees = 45.f};
    }

    /**
     * @brief Returns the config for the default large agent group
     */
    static constexpr NavmeshAgentConfig Large() {
        return NavmeshAgentConfig{.height = 3.f, .radius = 1.f, .maxClimb = 1.2f, .maxSlopeAngleDegrees = 45.f};
    }
};

} // namespace nav
} // namespace ai
} // namespace bl

#endif
