#include <BLIB/ECS/DependencyGraph.hpp>

namespace bl
{
namespace ecs
{
ecs::DependencyGraph::DependencyGraph(std::size_t capacityHint)
: parentsToChildren(capacityHint)
, childrenToParents(capacityHint) {}

void DependencyGraph::addDependency(Entity parent, Entity child) {
    parentsToChildren.add(parent.getIndex(), child);
    childrenToParents.add(child.getIndex(), parent);
}

bool DependencyGraph::hasDependencies(Entity parent) const { return parentsToChildren.hasValues(parent.getIndex()); }

void DependencyGraph::removeDependency(Entity parent, Entity child) {
    parentsToChildren.removeValue(parent.getIndex(), child);
    childrenToParents.removeValue(child.getIndex(), parent);
}

void DependencyGraph::clear() {
    parentsToChildren.clear();
    childrenToParents.clear();
}

ctr::IndexMappedList<std::uint32_t, Entity>::Range DependencyGraph::getResources(Entity child) {
    return childrenToParents.getValues(child.getIndex());
}

bool DependencyGraph::dependencyExists(Entity parent, Entity child) const {
    return parentsToChildren.hasValue(parent.getIndex(), child);
}

void DependencyGraph::removeEntity(Entity entity) {
    const std::uint32_t index = entity.getIndex();

    auto                raw = parentsToChildren.getValues(index);
    std::vector<Entity> values(raw.begin(), raw.end());
    for (Entity child : values) { childrenToParents.removeValue(child.getIndex(), entity); }

    raw = childrenToParents.getValues(index);
    values.clear();
    values.insert(values.end(), raw.begin(), raw.end());
    for (Entity parent : values) { parentsToChildren.removeValue(parent.getIndex(), entity); }

    parentsToChildren.remove(index);
    childrenToParents.remove(index);
}

} // namespace ecs
} // namespace bl
