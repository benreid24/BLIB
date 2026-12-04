#include <BLIB/Components/Character3DRigid.hpp>

#include <BLIB/Components/Transform3D.hpp>
#include <BLIB/Engine/Worlds/World3D.hpp>

namespace bl
{
namespace com
{
namespace
{
JPH::RVec3 jvec(const glm::vec3& v) { return JPH::RVec3(v.x, v.y, v.z); }

JPH::Quat jquat(const glm::quat& q) { return JPH::Quat(q.x, q.y, q.z, q.w); }

glm::vec3 planar(const glm::vec3& v) { return glm::normalize(glm::vec3(v.x, 0.f, v.z)); }

JPH::CharacterSettings toJph(const Character3DRigid::Settings& s, JPH::Ref<JPH::Shape> shape) {
    JPH::CharacterSettings jph;
    jph.mUp                          = jvec(rc::cfg::Constants::UpDirection);
    jph.mMaxSlopeAngle               = JPH::DegreesToRadians(50.f);
    jph.mEnhancedInternalEdgeRemoval = false;
    jph.mLayer                       = static_cast<JPH::ObjectLayer>(s.layer);
    jph.mMass                        = s.mass;
    jph.mFriction                    = s.friction;
    jph.mGravityFactor               = s.gravityFactor;
    jph.mAllowedDOFs                 = s.allowedDOFs;
    jph.mShape                       = shape;
    return jph;
}

} // namespace

Character3DRigid::Character3DRigid(
    ecs::Entity          entity,
    engine::World3D&     world,
    JPH::Ref<JPH::Shape> shape,
    const Settings&      s
)
: Character3DInterface(entity, world)
, settings(s)
, jphSettings(toJph(s, shape))
, character(
      &jphSettings,
      jvec(getTransform().getGlobalPosition()),
      jquat(getTransform().getGlobalRotation()),
      entity.id,
      &world.getPhysicsSystem()
  )
, isAdded(false) {}

Character3DRigid::~Character3DRigid() {
    if (isAdded) { character.RemoveFromPhysicsSystem(); }
}

void Character3DRigid::setLinearVelocity(const glm::vec3& velocity) { character.SetLinearVelocity(jvec(velocity)); }

void Character3DRigid::addLinearVelocity(const glm::vec3& velocity) { character.AddLinearVelocity(jvec(velocity)); }

void Character3DRigid::addImpulse(const glm::vec3& impulse) { character.AddImpulse(jvec(impulse)); }

void Character3DRigid::setPosition(const glm::vec3& position) { character.SetPosition(jvec(position)); }

void Character3DRigid::setRotation(const glm::quat& rotation) { character.SetRotation(jquat(rotation)); }

void Character3DRigid::rotateYaw(float degrees) {
    character.SetRotation((jquat(glm::normalize(glm::angleAxis(glm::radians(degrees), rc::cfg::Constants::UpDirection)))
                           * character.GetRotation())
                              .Normalized());
}

void Character3DRigid::moveForward(float factor) {
    const glm::vec3 dir = planar(getTransform().getGlobalForwardDir());
    glm::vec3       spd = factor * settings.movementSpeed * dir;
    spd.y               = character.GetLinearVelocity().GetY();
    character.SetLinearVelocity(jvec(spd));
}

void Character3DRigid::moveRight(float factor) {
    const glm::vec3 dir = planar(getTransform().getGlobalRightDir());
    glm::vec3       spd = factor * settings.movementSpeed * dir;
    spd.y               = character.GetLinearVelocity().GetY();
    character.SetLinearVelocity(jvec(spd));
}

void Character3DRigid::moveUp(float factor) {
    character.SetLinearVelocity(jvec(factor * settings.movementSpeed * rc::cfg::Constants::UpDirection));
}

void Character3DRigid::impulseUp(float factor) {
    character.AddImpulse(jvec(factor * settings.mass * settings.movementSpeed * rc::cfg::Constants::UpDirection));
}

void Character3DRigid::setPositionAndRotation(const glm::vec3& position, const glm::quat& rotation) {
    character.SetPositionAndRotation(jvec(position), jquat(rotation));
}

bool Character3DRigid::setShape(JPH::Ref<JPH::Shape> shape, float maxPenetrationDepth) {
    return character.SetShape(shape.GetPtr(), maxPenetrationDepth);
}

void Character3DRigid::addToSimulation(JPH::EActivation activation) {
    if (isAdded) { return; }
    character.AddToPhysicsSystem(activation);
    isAdded = true;
}

void Character3DRigid::removeFromSimulation() {
    if (!isAdded) { return; }
    character.RemoveFromPhysicsSystem();
    isAdded = false;
}

void Character3DRigid::postUpdate() {
    if (isAdded) {
        character.PostSimulation(MaxSeparationDistance, true);

        JPH::RVec3 pos;
        JPH::Quat  rot;
        character.GetPositionAndRotation(pos, rot);
        getTransform().setPosition(glm::vec3(pos.GetX(), pos.GetY(), pos.GetZ()));
        getTransform().getOrientationForChange().setRotationQuaternion(
            glm::quat(rot.GetW(), rot.GetX(), rot.GetY(), rot.GetZ())
        );
    }
}

glm::vec3 Character3DRigid::getLinearVelocity() const {
    JPH::Vec3 vel = character.GetLinearVelocity();
    return glm::vec3(vel.GetX(), vel.GetY(), vel.GetZ());
}

} // namespace com
} // namespace bl
