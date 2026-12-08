#ifndef BLIB_AI_NAVMESHAGENTGROUPTABLE_HPP
#define BLIB_AI_NAVMESHAGENTGROUPTABLE_HPP

#include <BLIB/AI/NavmeshAgentConfig.hpp>
#include <glm/glm.hpp>
#include <vector>

namespace bl
{
namespace ai
{
namespace nav
{
/**
 * @brief Table of navmesh agent group configs. Owned by World3D and initialized to sane defaults
 *
 * @ingroup AI
 */
class NavmeshAgentGroupTable {
public:
    /**
     * @brief Returns a reference to the default global table that is used to initialize each world table. Apply
     *        customization here before creating any worlds
     */
    static NavmeshAgentGroupTable& getDefaultTable();

    /**
     * @brief Creates a new table and initializes it to the global table
     */
    NavmeshAgentGroupTable();

    /**
     * @brief Sets the number of groups in the table. Must be called before configuring groups
     */
    void setGroupCount(unsigned int count);

    /**
     * @brief Sets the config for the given group
     */
    void setGroupConfig(NavmeshAgentGroupId group, const NavmeshAgentConfig& config);

    /**
     * @brief Returns the config for the given group id
     */
    const NavmeshAgentConfig& getGroupConfig(NavmeshAgentGroupId group) const;

    /**
     * @brief Returns the number of groups in the table
     */
    unsigned int getGroupCount() const { return static_cast<unsigned int>(agentConfigs.size()); }

    /**
     * @brief Finds the best existing group for the given agent bounds (size in world units)
     */
    NavmeshAgentGroupId findBestGroup(const glm::vec3& bounds);

private:
    std::vector<NavmeshAgentConfig> agentConfigs;

    NavmeshAgentGroupTable(int);
};

} // namespace nav
} // namespace ai
} // namespace bl

#endif
