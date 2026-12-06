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
        desired = getNonGravityVelocity();

        // if going up need to cancel one tick worth of gravity
        if (glm::dot(desired, g) < 0.f) {
            const glm::vec3 groundNormal = gvec(characterBase.GetGroundNormal());
            const glm::vec3 slopeGravity = g - groundNormal * glm::dot(g, groundNormal);
            extra = glm::length(slopeGravity) * glm::normalize(desired) * settingsBase.gravityFactor * dt;
        }
    }
    else {
        g       = glm::normalize(g);
        desired = controlVelocity;
        current -= g * glm::dot(current, g);
    }

    const bool  accelerating = glm::length2(desired) > glm::length2(current);
    const float at           = accelerating ? settingsBase.accelerationTime : settingsBase.decelerationTime;
    const float a            = glm::clamp(dt / at, 0.f, 1.f);
    return glm::mix(current, desired, a) - current + extra;
}

glm::quat Character3DInterface::getGlobalRotation() const {
    return transform->getGlobalRotation() * localOrientation.getRotationQuaternion();
}

void Character3DInterface::setControlVelocity(const glm::vec3& velocity) { controlVelocity = velocity; }

void Character3DInterface::addControlVelocity(const glm::vec3& velocity) { controlVelocity += velocity; }

void Character3DInterface::zeroLinearVelocity() { controlVelocity = glm::vec3(0.f); }

const glm::vec3& Character3DInterface::getControlVelocity() const { return controlVelocity; }

void Character3DInterface::moveForward(float factor) {
    glm::vec3 dir   = removeGravity(getTransform().getGlobalForwardDir(), physics);
    dir             = alongGround(dir);
    controlVelocity = factor * settingsBase.movementSpeed * dir;
}

void Character3DInterface::moveRight(float factor) {
    glm::vec3 dir   = removeGravity(getTransform().getGlobalRightDir(), physics);
    dir             = alongGround(dir);
    controlVelocity = factor * settingsBase.movementSpeed * dir;
}

void Character3DInterface::moveUp(float factor) {
    controlVelocity = factor * settingsBase.movementSpeed * gvec(physics->GetGravity().Normalized());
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

} // namespace com
} // namespace bl
