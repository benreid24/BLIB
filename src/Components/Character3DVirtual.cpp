#include <BLIB/Components/Character3DVirtual.hpp>

#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Engine/Worlds/World3D.hpp>
#include <BLIB/Systems/Physics3D.hpp>

namespace bl
{
namespace com
{
namespace
{
JPH::RVec3 jvec(const glm::vec3& v) { return JPH::RVec3(v.x, v.y, v.z); }

glm::vec3 gvec(const JPH::RVec3& v) { return glm::vec3(v.GetX(), v.GetY(), v.GetZ()); }

JPH::Quat jquat(const glm::quat& q) { return JPH::Quat(q.x, q.y, q.z, q.w); }

JPH::CharacterVirtualSettings toJph(const Character3DVirtual::Settings& s) {
    JPH::CharacterVirtualSettings jph;
    jph.mUp                          = jvec(rc::cfg::Constants::UpDirection);
    jph.mMaxSlopeAngle               = JPH::DegreesToRadians(50.f);
    jph.mEnhancedInternalEdgeRemoval = false;
    jph.mMass                        = s.mass;
    jph.mBackFaceMode                = s.backFaceMode;
    jph.mCharacterPadding            = s.characterPadding;
    jph.mCollisionTolerance          = s.collisionTolerance;
    jph.mInnerBodyLayer              = static_cast<JPH::ObjectLayer>(s.layer);
    jph.mInnerBodyShape              = s.shape;
    jph.mMaxStrength                 = s.maxStrengthNewtons;
    jph.mPenetrationRecoverySpeed    = s.penetrationRecoverySpeed;
    jph.mPredictiveContactDistance   = s.predictiveContactDistance;
    jph.mShapeOffset                 = jvec(s.shapeOffset);
    return jph;
}

} // namespace

com::Character3DVirtual::Character3DVirtual(ecs::Entity entity, engine::World3D& world, const Settings& settings)
: Character3DInterface(entity, world, this->settings, character)
, settings(settings)
, joltSettings(toJph(settings))
, character(
      &joltSettings,
      jvec(getTransform().getGlobalPosition()),
      jquat(getTransform().getGlobalRotation()),
      &world.getPhysicsSystem()
  )
, broadphaseFilter(
      world.engine().systems().getSystemMaybe<sys::Physics3D>()->getObjectLayerVsBroadphaseFilter(),
      static_cast<JPH::ObjectLayer>(settings.layer)
  )
, objectFilter(
      world.engine().systems().getSystemMaybe<sys::Physics3D>()->getObjectLayerPairFilter(),
      static_cast<JPH::ObjectLayer>(settings.layer)
  )
, tempAllocator(settings.updateAllocatorSize)
, system(&world.getPhysicsSystem())
, fallVelocity(0.f, 0.f, 0.f)
, isAdded(false) {
    updateSettings.mStickToFloorStepDown = jvec(settings.stickToFloorStepDown);
    updateSettings.mWalkStairsCosAngleForwardContact =
        JPH::Cos(JPH::DegreesToRadians(settings.walkStairsAngleForwardContactDegrees));
    updateSettings.mWalkStairsMinStepForward  = settings.walkStairsMinStepForward;
    updateSettings.mWalkStairsStepDownExtra   = jvec(settings.walkStairsStepDownExtra);
    updateSettings.mWalkStairsStepForwardTest = settings.walkStairsStepForwardTest;
    updateSettings.mWalkStairsStepUp          = jvec(settings.walkStairsStepUp);

    setShape(settings.shape, MaxSeparationDistance);
}

Character3DVirtual::~Character3DVirtual() {}

void Character3DVirtual::addToSimulation(JPH::EActivation) { isAdded = true; }

void Character3DVirtual::removeFromSimulation() { isAdded = false; }

glm::vec3 Character3DVirtual::getLinearVelocity() const { return gvec(character.GetLinearVelocity()); }

void Character3DVirtual::addImpulse(const glm::vec3& impulse) {
    character.SetLinearVelocity(character.GetLinearVelocity() + jvec(impulse) / settings.mass);
}

void Character3DVirtual::setPosition(const glm::vec3& position) { character.SetPosition(jvec(position)); }

void Character3DVirtual::setRotation(const glm::quat& rotation) { character.SetRotation(jquat(rotation)); }

void Character3DVirtual::setPositionAndRotation(const glm::vec3& position, const glm::quat& rotation) {
    character.SetPosition(jvec(position));
    character.SetRotation(jquat(rotation));
}

bool Character3DVirtual::setShape(JPH::Ref<JPH::Shape> shape, float maxPenetrationDepth) {
    return character.SetShape(
        shape.GetPtr(),
        maxPenetrationDepth,
        broadphaseFilter,
        objectFilter,
        bodyFilter,
        shapeFilter,
        tempAllocator
    );
}

void Character3DVirtual::update(float dt) {
    const auto gravity = system->GetGravity() * settings.gravityFactor;
    const auto v       = jvec(getControlVelocity());
    const JPH::Vec3 gravityDir      = gravity.Normalized();
    const JPH::Vec3 currentVelocity = character.GetLinearVelocity();
    const float     gravitySpeed    = currentVelocity.Dot(gravityDir);

    if (!isOnGround()) {
        fallVelocity = gravityDir * gravitySpeed + gravity * dt;
    }
    else {
        // Preserve upward jump launch velocity while grounded state transitions to airborne,
        // but do not keep downward gravity velocity while on the ground.
        fallVelocity = gravitySpeed < 0.f ? gravityDir * gravitySpeed : JPH::Vec3(0.f, 0.f, 0.f);
    }
    character.SetLinearVelocity(v + fallVelocity);

    character.ExtendedUpdate(
        dt,
        gravity,
        updateSettings,
        broadphaseFilter,
        objectFilter,
        bodyFilter,
        shapeFilter,
        tempAllocator
    );

    const JPH::RVec3 pos = character.GetPosition();
    const JPH::Quat  rot = character.GetRotation();
    getTransform().setPosition(glm::vec3(pos.GetX(), pos.GetY(), pos.GetZ()));
    getTransform().getOrientationForChange().setRotationQuaternion(
        glm::quat(rot.GetW(), rot.GetX(), rot.GetY(), rot.GetZ())
    );
}

} // namespace com
} // namespace bl
