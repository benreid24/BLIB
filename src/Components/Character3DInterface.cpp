#include <BLIB/Components/Character3DInterface.hpp>

#include <BLIB/Components/Transform3D.hpp>
#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Engine/Worlds/World3D.hpp>

namespace bl
{
namespace com
{
namespace
{
using Transaction =
    ecs::Transaction<ecs::tx::EntityRead, ecs::tx::ComponentRead<>, ecs::tx::ComponentWrite<Transform3D>>;

glm::vec3 gvec(const JPH::RVec3& v) { return glm::vec3(v.GetX(), v.GetY(), v.GetZ()); }

glm::vec3 removeGravity(glm::vec3 v, JPH::PhysicsSystem* physics) {
    const glm::vec3 g = gvec(physics->GetGravity().Normalized());
    v -= g * glm::dot(v, g);
    return glm::length2(v) > 0.f ? glm::normalize(v) : v;
}

} // namespace

Character3DInterface::Character3DInterface(
    ecs::Entity         entity,
    engine::World3D&    world,
    Settings&           settings,
    JPH::CharacterBase& characterBase
)
: entity(entity)
, localOrientation()
, settingsBase(settings)
, characterBase(characterBase)
, controlVelocity(0.f) {
    Transaction tx(world.engine().ecs());
    transform = world.engine().ecs().getComponent<Transform3D>(entity, tx);
    if (!transform) {
        BL_LOG_WARN << "Creating transform for entity " << entity << " that does not have a Transform3D component";
        transform = world.engine().ecs().emplaceComponentWithTx(entity, tx);
    }
}

glm::vec3 Character3DInterface::getNonGravityVelocity() const {
    glm::vec3 v = controlVelocity;
    if (isOnGround()) {
        v += glm::vec3(
            characterBase.GetGroundVelocity().GetX(),
            characterBase.GetGroundVelocity().GetY(),
            characterBase.GetGroundVelocity().GetZ()
        );
    }
    return v;
}

glm::vec3 Character3DInterface::computeVelocityDiff(float dt) {
    glm::vec3 desired;
    glm::vec3 current = getLinearVelocity();
    glm::vec3 g       = gvec(physics->GetGravity());
    glm::vec3 extra   = glm::vec3(0.f);

    if (isOnGround()) {
        desired               = getNonGravityVelocity();
        const glm::vec3 gNorm = glm::normalize(g);
        current -= gNorm * glm::dot(current, gNorm);

        if (glm::length2(desired) > 0.f) {
            const glm::vec3 desiredDir   = glm::normalize(removeGravity(desired, physics));
            const glm::vec3 groundNormal = gvec(characterBase.GetGroundNormal());
            const glm::vec3 slopeGravity = g - groundNormal * glm::dot(g, groundNormal);

            // Cancel only the component of slope gravity that opposes intended movement.
            const float uphillCompensation = -glm::dot(slopeGravity, desiredDir);
            if (uphillCompensation > 0.f) { extra = desiredDir * uphillCompensation * settingsBase.gravityFactor * dt; }
        }
    }
    else {
        g       = glm::normalize(g);
        desired = controlVelocity;
        current -= g * glm::dot(current, g);
    }

    return desired - current + extra;
}

glm::quat Character3DInterface::getGlobalRotation() const {
    return transform->getGlobalRotation() * localOrientation.getRotationQuaternion();
}

void Character3DInterface::setControlVelocity(const glm::vec3& velocity) { controlVelocity = velocity; }

void Character3DInterface::addControlVelocity(const glm::vec3& velocity) { controlVelocity += velocity; }

void Character3DInterface::zeroControlVelocity() { controlVelocity = glm::vec3(0.f); }

const glm::vec3& Character3DInterface::getControlVelocity() const { return controlVelocity; }

void Character3DInterface::rotateYaw(float degrees) {
    const glm::quat rot = glm::normalize(glm::angleAxis(glm::radians(degrees), rc::cfg::Constants::UpDirection));
    setRotation(glm::normalize(rot * getTransform().getGlobalRotation()));
}

void Character3DInterface::moveForward(float speed) { moveDirection(getTransform().getGlobalForwardDir(), speed); }

void Character3DInterface::moveRight(float speed) { moveDirection(getTransform().getGlobalRightDir(), speed); }

void Character3DInterface::moveUp(float speed) {
    controlVelocity = speed * gvec(physics->GetGravity().Normalized()) * settingsBase.gravityFactor;
}

void Character3DInterface::moveDirection(const glm::vec3& dir, float speed) {
    const glm::vec3 d = removeGravity(dir, physics);
    controlVelocity   = speed * d;
}

void Character3DInterface::moveLocalDirection(const glm::vec3& dir, float speed) {
    const glm::quat rot = getTransform().getGlobalRotation();
    moveDirection(rot * dir, speed);
}

void Character3DInterface::impulseUp(float impulse) {
    const glm::vec3 g = gvec(physics->GetGravity().Normalized());
    addImpulse(impulse * -g);
}

void Character3DInterface::impulseVelocityUp(float velocity) {
    const glm::vec3 g = gvec(physics->GetGravity().Normalized());
    addImpulse(velocity * -g * settingsBase.mass);
}

glm::vec3 Character3DInterface::alongGround(const glm::vec3& dir) const {
    if (!isOnGround()) { return dir; }
    const glm::vec3 groundNormal = gvec(characterBase.GetGroundNormal());
    const glm::vec3 nv           = dir - groundNormal * glm::dot(dir, groundNormal);
    return glm::length2(nv) > 0.f ? glm::normalize(nv) : nv;
}

bool Character3DInterface::isOnGround() const {
    return characterBase.GetGroundState() == JPH::CharacterBase::EGroundState::OnGround
        || characterBase.GetGroundState() == JPH::CharacterBase::EGroundState::OnSteepGround;
}

glm::vec3 Character3DInterface::getGroundPosition() const {
    if (isOnGround()) { return gvec(characterBase.GetGroundPosition()); }
    return getTransform().getGlobalPosition();
}

glm::vec3 Character3DInterface::getGravity() const { return gvec(physics->GetGravity()) * settingsBase.gravityFactor; }

Orientation3D Character3DInterface::getGlobalOrientation() const {
    return Orientation3D::combine(transform->getGlobalOrientation(), localOrientation);
}

} // namespace com
} // namespace bl
