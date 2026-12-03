#include <BLIB/Objects/3D/ModelStatic.hpp>

namespace bl
{
namespace obj
{
namespace o3d
{
namespace
{
constexpr glm::mat4 Identity = glm::mat4(1.f);
}

ModelStatic::ModelStatic() {}

bool ModelStatic::create(engine::World& world, const std::string& file, std::uint32_t mpid) {
    auto model = world.engine().assets().getAssetFromSourcePath<asi::ModelPayload>(file);
    if (!model) { return false; }
    return create(world, model, mpid);
}

bool ModelStatic::create(engine::World& world, as::TypedRef<asi::ModelPayload> model, std::uint32_t mpid) {
    ecs = &world.engine().ecs();

    DrawableObject3D::createWithMaterial(world, mpid);
    DrawableObject::setRequiresComponentOnSelf(false);

    drawableEntities.reserve(model->getMeshes().getMeshCount());

    Tx tx(world.engine().ecs());
    processNode(world, tx, entity(), mpid, model, model->getRoot());

    // compute and store physics bounds
    const auto  bounds   = model->getBoundingBox();
    const float radius   = std::max(bounds.second.x - bounds.first.x, bounds.second.z - bounds.first.z) * 0.5f;
    physicsShapeSettings = JPH::CapsuleShapeSettings((bounds.second.y - bounds.first.y) * 0.5f, radius);

    return true;
}

com::BasicMesh* ModelStatic::createComponents(
    engine::World&                         world,
    Tx&                                    tx,
    ecs::Entity                            entity,
    std::uint32_t                          mpid,
    const as::TypedRef<asi::ModelPayload>& model,
    const mdl::Mesh&                       src,
    const glm::mat4&                       tfrm
) {
    com::Transform3D* transform = world.engine().ecs().emplaceComponentWithTx<com::Transform3D>(entity, tx);
    transform->setTransform(tfrm);

    auto* mesh = world.engine().ecs().emplaceComponentWithTx<com::BasicMesh>(entity, tx);
    mesh->create(world.engine().renderer(), src);

    auto mat =
        world.engine().renderer().materialPool().getOrCreateFromAsset(model->getMaterialRef(src.getMaterialIndex()));
    auto* matInstance =
        world.engine()
            .ecs()
            .emplaceComponentWithTx<com::MaterialInstance>(entity, tx, world.engine().renderer(), *mesh, mpid, mat);
    mesh->init(matInstance);

    return mesh;
}

void ModelStatic::createChild(
    engine::World&                         world,
    Tx&                                    tx,
    ecs::Entity                            parent,
    std::uint32_t                          mpid,
    const as::TypedRef<asi::ModelPayload>& model,
    const mdl::Mesh&                       src
) {
    auto child = world.createEntity(tx);
    world.engine().ecs().setEntityParent(child, parent, tx);
    auto* mesh = createComponents(world, tx, child, mpid, model, src, Identity);
    drawableEntities.emplace_back(EntityNode{child, mesh});
}

void ModelStatic::processNode(
    engine::World&                         world,
    Tx&                                    tx,
    ecs::Entity                            parent,
    std::uint32_t                          mpid,
    const as::TypedRef<asi::ModelPayload>& model,
    const mdl::Node&                       node
) {
    const bool        isRoot        = (&node == &model->getRoot());
    const ecs::Entity currentEntity = isRoot ? entity() : world.createEntity(tx);

    if (currentEntity != parent) { world.engine().ecs().setEntityParent(currentEntity, parent, tx); }

    bool meshOnSelf = false;
    for (const auto& meshIdx : node.getMeshes()) {
        if (meshOnSelf) { createChild(world, tx, currentEntity, mpid, model, model->getMeshes().getMesh(meshIdx)); }
        else {
            meshOnSelf = true;
            auto* mesh = createComponents(
                world,
                tx,
                currentEntity,
                mpid,
                model,
                model->getMeshes().getMesh(node.getMeshes().front()),
                node.getTransform()
            );
            drawableEntities.emplace_back(EntityNode{currentEntity, mesh});
        }
    }

    for (const auto& childNode : node.getChildren()) {
        processNode(world, tx, currentEntity, mpid, model, model->getNodes().getNode(childNode));
    }
}

void ModelStatic::onAdd(rc::Scene* scene, rc::UpdateSpeed updateFreq) {
    for (auto& child : drawableEntities) { child.mesh->addToScene(*ecs, child.entity, scene, updateFreq); }
}

void ModelStatic::onRemove() {
    for (auto& child : drawableEntities) { child.mesh->removeFromScene(*ecs, child.entity); }
}

JPH::Ref<JPH::Shape> ModelStatic::createPhysicsShape(JPH::Ref<JPH::PhysicsMaterial> material) {
    physicsShapeSettings.mMaterial = material;
    return physicsShapeSettings.Create().Get();
}

} // namespace o3d
} // namespace obj
} // namespace bl
