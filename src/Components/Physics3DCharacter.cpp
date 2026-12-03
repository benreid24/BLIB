#include <BLIB/Components/Physics3DCharacter.hpp>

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

JPH::CharacterSettings toJph(const Physics3DCharacter::Settings& s, JPH::Ref<JPH::Shape> shape) {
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

com::Transform3D* getOrCreateTransform(ecs::Entity entity, engine::World3D& world) {
    com::Transform3D* transform = world.engine().ecs().getComponent<com::Transform3D>(entity);
    if (!transform) {
        BL_LOG_WARN
            << "Physics3DCharacter component created for entity "
            << entity
            << " that does not have a Transform3D component. Adding one.";
        transform = world.engine().ecs().emplaceComponent<com::Transform3D>(entity);
    }
    return transform;
}

} // namespace

Physics3DCharacter::Physics3DCharacter(
    ecs::Entity          entity,
    engine::World3D&     world,
    JPH::Ref<JPH::Shape> shape,
    const Settings&      s
)
: settings(s)
, jphSettings(toJph(s, shape))
, transform(getOrCreateTransform(entity, world))
, character(
      &jphSettings,
      jvec(transform ? transform->getPosition() : glm::vec3()),
      jquat(transform ? transform->getRotation() : glm::quat(1.f, 0.f, 0.f, 0.f)),
      entity.id,
      &world.getPhysicsSystem()
  )
, maxSeparationDistance(MaxSeparationDistance)
, isAdded(false) {
    if (!transform) {
        BL_LOG_WARN
            << "Physics3DCharacter component created for entity "
            << entity
            << " that does not have a Transform3D component. Adding one.";
        transform = world.engine().ecs().emplaceComponent<Transform3D>(entity);
    }
}

Physics3DCharacter::~Physics3DCharacter() {
    if (isAdded) { character.RemoveFromPhysicsSystem(); }
}

void Physics3DCharacter::setLinearVelocity(const glm::vec3& velocity) { character.SetLinearVelocity(jvec(velocity)); }

void Physics3DCharacter::addLinearVelocity(const glm::vec3& velocity) { character.AddLinearVelocity(jvec(velocity)); }

void Physics3DCharacter::addImpulse(const glm::vec3& impulse) { character.AddImpulse(jvec(impulse)); }

void Physics3DCharacter::setPosition(const glm::vec3& position) { character.SetPosition(jvec(position)); }

void Physics3DCharacter::setRotation(const glm::quat& rotation) { character.SetRotation(jquat(rotation)); }

void Physics3DCharacter::rotateYaw(float degrees) {
    character.SetRotation((jquat(glm::normalize(glm::angleAxis(glm::radians(degrees), rc::cfg::Constants::UpDirection)))
                           * character.GetRotation())
                              .Normalized());
}

void Physics3DCharacter::moveForward(float factor) {
    const glm::vec3 dir = planar(transform->getGlobalForwardDir());
    glm::vec3       spd = factor * settings.movementSpeed * dir;
    spd.y               = character.GetLinearVelocity().GetY();
    character.SetLinearVelocity(jvec(spd));
}

void Physics3DCharacter::moveRight(float factor) {
    const glm::vec3 dir = planar(transform->getGlobalRightDir());
    glm::vec3       spd = factor * settings.movementSpeed * dir;
    spd.y               = character.GetLinearVelocity().GetY();
    character.SetLinearVelocity(jvec(spd));
}

void Physics3DCharacter::moveUp(float factor) {
    character.SetLinearVelocity(jvec(factor * settings.movementSpeed * rc::cfg::Constants::UpDirection));
}

void Physics3DCharacter::impulseUp(float factor) {
    character.AddImpulse(jvec(factor * settings.mass * settings.movementSpeed * rc::cfg::Constants::UpDirection));
}

void Physics3DCharacter::setPositionAndRotation(const glm::vec3& position, const glm::quat& rotation) {
    character.SetPositionAndRotation(jvec(position), jquat(rotation));
}

bool Physics3DCharacter::setShape(JPH::Ref<JPH::Shape> shape, float maxPenetrationDepth) {
    return character.SetShape(shape.GetPtr(), maxPenetrationDepth);
}

void Physics3DCharacter::addToSimulation(JPH::EActivation activation) {
    if (isAdded) { return; }
    character.AddToPhysicsSystem(activation);
    isAdded = true;
}

void Physics3DCharacter::removeFromSimulation() {
    if (!isAdded) { return; }
    character.RemoveFromPhysicsSystem();
    isAdded = false;
}

void Physics3DCharacter::postUpdate() {
    if (isAdded) {
        character.PostSimulation(maxSeparationDistance, true);

        JPH::RVec3 pos;
        JPH::Quat  rot;
        character.GetPositionAndRotation(pos, rot);
        transform->setPosition(glm::vec3(pos.GetX(), pos.GetY(), pos.GetZ()));
        transform->getOrientationForChange().setRotationQuaternion(
            glm::quat(rot.GetW(), rot.GetX(), rot.GetY(), rot.GetZ())
        );
    }
}

glm::vec3 Physics3DCharacter::getLinearVelocity() const {
    JPH::Vec3 vel = character.GetLinearVelocity();
    return glm::vec3(vel.GetX(), vel.GetY(), vel.GetZ());
}

} // namespace com
} // namespace bl
