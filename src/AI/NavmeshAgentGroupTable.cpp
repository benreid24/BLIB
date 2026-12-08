#include <BLIB/AI/NavmeshAgentGroupTable.hpp>

#include <BLIB/Logging.hpp>

namespace bl
{
namespace ai
{
namespace nav
{
namespace
{
constexpr std::initializer_list<NavmeshAgentConfig> defaultConfigs = {
    NavmeshAgentConfig::Default(),
    NavmeshAgentConfig::Small(),
    NavmeshAgentConfig::Large()
};

const NavmeshAgentConfig fallback = NavmeshAgentConfig::Default();
} // namespace

NavmeshAgentGroupTable& NavmeshAgentGroupTable::getDefaultTable() {
    static NavmeshAgentGroupTable defaultTable(0);
    return defaultTable;
}

NavmeshAgentGroupTable::NavmeshAgentGroupTable(int)
: agentConfigs(defaultConfigs) {}

NavmeshAgentGroupTable::NavmeshAgentGroupTable()
: agentConfigs(getDefaultTable().agentConfigs) {}

void NavmeshAgentGroupTable::setGroupCount(unsigned int count) {
    agentConfigs.resize(count, NavmeshAgentConfig::Default());
}

void NavmeshAgentGroupTable::setGroupConfig(NavmeshAgentGroupId group, const NavmeshAgentConfig& config) {
    if (group >= agentConfigs.size()) {
        BL_LOG_WARN << "Navmesh agent group " << group << " is not configured, resizing table to accommodate";
        agentConfigs.resize(group + 1, fallback);
    }
    agentConfigs[group] = config;
}

const NavmeshAgentConfig& NavmeshAgentGroupTable::getGroupConfig(NavmeshAgentGroupId group) const {
    return group < agentConfigs.size() ? agentConfigs[group] : fallback;
}

NavmeshAgentGroupId NavmeshAgentGroupTable::findBestGroup(const glm::vec3& bounds) {
    const NavmeshAgentConfig* best = nullptr;
    const float               r    = glm::length(glm::vec2(bounds.x, bounds.z));
    for (std::size_t i = 0; i < agentConfigs.size(); ++i) {
        const NavmeshAgentConfig& cfg = agentConfigs[i];
        if (bounds.y <= cfg.height && r <= cfg.radius) {
            if (!best || (cfg.height < best->height && cfg.radius < best->radius)) { best = &cfg; }
        }
    }
    return best ? static_cast<NavmeshAgentGroupId>(best - &agentConfigs[0]) : NavmeshAgentConfig::DefaultGroupId;
}

} // namespace nav
} // namespace ai
} // namespace bl
