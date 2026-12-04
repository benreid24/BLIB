#include <BLIB/Components/Character3DInterface.hpp>

#include <BLIB/Components/Transform3D.hpp>
#include <BLIB/Engine/Worlds/World3D.hpp>

namespace bl
{
namespace com
{
namespace
{
using Transaction =
    ecs::Transaction<ecs::tx::EntityRead, ecs::tx::ComponentRead<>, ecs::tx::ComponentWrite<Transform3D>>;
}

Character3DInterface::Character3DInterface(ecs::Entity entity, engine::World3D& world)
: entity(entity)
, localOrientation() {
    Transaction tx(world.engine().ecs());
    transform = world.engine().ecs().getComponent<Transform3D>(entity, tx);
    if (!transform) {
        BL_LOG_WARN << "Creating transform for entity " << entity << " that does not have a Transform3D component";
        transform = world.engine().ecs().emplaceComponentWithTx(entity, tx);
    }
}

glm::quat Character3DInterface::getGlobalRotation() const {
    return transform->getGlobalRotation() * localOrientation.getRotationQuaternion();
}

} // namespace com
} // namespace bl
