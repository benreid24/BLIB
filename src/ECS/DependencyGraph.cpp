#include <BLIB/ECS/DependencyGraph.hpp>

namespace bl
{
namespace ecs
{
ecs::DependencyGraph::DependencyGraph(std::size_t capacityHint)
: parentsToChildren(capacityHint)
, childrenToParents(capacityHint) {}

void DependencyGraph::addDependency(Entity parent, Entity child, DependencyDestructionBehavior behavior) {
    parentsToChildren.add(parent.getIndex(), Dependency{child, behavior});
    childrenToParents.add(child.getIndex(), Dependency{parent, behavior});
}

bool DependencyGraph::hasDependencies(Entity parent) const { return parentsToChildren.hasValues(parent.getIndex()); }

bool DependencyGraph::hasBlockingDependencies(Entity parent) const {
    return parentsToChildren.hasValueIf(parent.getIndex(), [](const Dependency& dep) {
        return dep.behavior == DependencyDestructionBehavior::BlockResourceDestruction;
    });
}

void DependencyGraph::removeDependency(Entity parent, Entity child) {
    parentsToChildren.removeIf(parent.getIndex(), [child](const Dependency& dep) { return dep.entity == child; });
    childrenToParents.removeIf(child.getIndex(), [parent](const Dependency& dep) { return dep.entity == parent; });
}

void DependencyGraph::clear() {
    parentsToChildren.clear();
    childrenToParents.clear();
}

ctr::IndexMappedList<std::uint32_t, Dependency>::Range DependencyGraph::getDependedOn(Entity child) {
    return childrenToParents.getValues(child.getIndex());
}

ctr::IndexMappedList<std::uint32_t, Dependency>::Range DependencyGraph::getDependsOn(Entity parent) {
    return parentsToChildren.getValues(parent.getIndex());
}

bool DependencyGraph::dependencyExists(Entity parent, Entity child) const {
    return parentsToChildren.hasValueIf(parent.getIndex(), [child](const Dependency& dep) {
        return dep.entity == child;
    });
}

void DependencyGraph::removeEntity(Entity entity) {
    const std::uint32_t index = entity.getIndex();

    auto                    raw = parentsToChildren.getValues(index);
    std::vector<Dependency> values(raw.begin(), raw.end());
    for (const Dependency& dep : values) {
        childrenToParents.removeIf(dep.entity.getIndex(), [entity](const Dependency& d) { return d.entity == entity; });
    }

    raw = childrenToParents.getValues(index);
    values.clear();
    values.insert(values.end(), raw.begin(), raw.end());
    for (const Dependency& dep : values) {
        parentsToChildren.removeIf(dep.entity.getIndex(), [entity](const Dependency& d) { return d.entity == entity; });
    }

    parentsToChildren.remove(index);
    childrenToParents.remove(index);
}

} // namespace ecs
} // namespace bl
