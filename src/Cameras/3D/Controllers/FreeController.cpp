#include <BLIB/Cameras/3D/Controllers/FreeController.hpp>

#include <BLIB/Cameras/3D/Camera3D.hpp>
#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Engine/Player.hpp>
#include <BLIB/Input/Actor.hpp>
#include <BLIB/Math/Constants.hpp>

namespace bl
{
namespace cam
{
namespace c3d
{
namespace
{
constexpr float Pi           = glm::degrees(bl::math::Pi);
constexpr float TwoPi        = glm::degrees(bl::math::Pi * 2.f);
constexpr float HalfPi       = glm::degrees(bl::math::Pi * 0.5f);
constexpr float SafeHalfPi   = glm::degrees(HalfPi - 0.001f);
constexpr float StoppedSpeed = 0.01f;
} // namespace

FreeController::FreeController(float maxSpeed, float acceleration, float timeToStop)
: velocity(0.f)
, appliedMovement(0.f)
, appliedRotation(0.f)
, dampening(std::pow(StoppedSpeed, 1.f / timeToStop))
, acceleration(acceleration)
, maxSpeed(maxSpeed)
, actor(nullptr)
, controls{}
, speedFactor(1.f) {}

void FreeController::setControlScheme(const ControlScheme& scheme) { controls = scheme; }

void FreeController::subscribeToInput(engine::Player& player) { subscribeToInput(player.getInputActor()); }

void FreeController::subscribeToInput(input::Actor& actor) {
    actor.addListener(*this);
    this->actor = &actor;
}

void FreeController::unsubscribeFromInput() {
    if (actor) { actor->removeListener(*this); }
}

void FreeController::applyYaw(float factor) { appliedRotation.y = factor; }

void FreeController::applyPitch(float factor) { appliedRotation.x = factor; }

void FreeController::applyRoll(float factor) { appliedRotation.z = factor; }

void FreeController::moveForward(float factor) { appliedMovement.z = factor; }

void FreeController::moveRight(float factor) { appliedMovement.x = factor; }

void FreeController::moveUp(float factor) { appliedMovement.y = factor; }

void FreeController::update(float dt) {
    if (engine::Engine::getInstance()
        && (engine::Engine::getInstance()->getCurrentStateMask() & engine::StateMask::Paused) != 0) {
        appliedMovement = glm::vec3(0.f);
        appliedRotation = glm::vec3(0.f);
        return;
    }

    float yaw   = camera().getOrientation().getYaw();
    float pitch = camera().getOrientation().getPitch();
    float roll  = camera().getOrientation().getRoll();

    // orientation
    appliedRotation = glm::degrees(appliedRotation);
    yaw             = std::fmod(yaw + appliedRotation.y, TwoPi);

    pitch += appliedRotation.x;
    if (pitch > SafeHalfPi) { pitch = SafeHalfPi; }
    else if (pitch < -SafeHalfPi) { pitch = -SafeHalfPi; }

    roll += appliedRotation.z;
    if (roll > Pi) { roll -= TwoPi; }
    else if (roll < -Pi) { roll += TwoPi; }

    camera().getOrientationForChange().setEulerAngles(yaw, pitch, roll);
    appliedRotation = glm::vec3(0.f);

    // velocity
    const auto applyVelocity = [this, dt](float& v, float& applied) {
        if (applied != 0.f) {
            v += applied * acceleration * dt;
            if (maxSpeed > 0.f && std::abs(v) > maxSpeed) { v = std::copysign(maxSpeed, v); }
        }
        else { v *= std::pow(dampening, dt); }
        applied = 0.f;
    };
    applyVelocity(velocity.x, appliedMovement.x);
    applyVelocity(velocity.y, appliedMovement.y);
    applyVelocity(velocity.z, appliedMovement.z);

    // position
    const glm::vec3 forward       = camera().getOrientation().getForwardDir();
    const glm::vec3 right         = camera().getOrientation().getRightDir();
    const glm::vec3 up            = camera().getOrientation().getUpDir();
    glm::vec3       pos           = camera().getPosition();
    glm::vec3       worldVelocity = right * velocity.x + up * velocity.y + forward * velocity.z;
    pos += worldVelocity * dt * speedFactor;
    speedFactor = 1.f;
    camera().setPosition(pos);
}

bool FreeController::processControl(
    const input::Actor& actor,
    unsigned int        activatedControl,
    input::DispatchType eventType,
    bool
) {
    if (!this->actor || this->actor != &actor) { return false; }

    if (activatedControl == controls.movement) {
        switch (eventType) {
        case input::DispatchType::MovementForward:
            moveForward(1.f);
            return true;
        case input::DispatchType::MovementBackward:
            moveForward(-1.f);
            return true;
        case input::DispatchType::MovementRight:
            moveRight(1.f);
            return true;
        case input::DispatchType::MovementLeft:
            moveRight(-1.f);
            return true;
        default:
            break;
        }
    }
    else if (activatedControl == controls.up) {
        moveUp(1.f);
        return true;
    }
    else if (activatedControl == controls.down) {
        moveUp(-1.f);
        return true;
    }
    else if (activatedControl == controls.speed) {
        speedFactor = controls.speedFactor;
        return true;
    }
    else if (activatedControl == controls.direction) {
        const glm::vec2 dir = actor.readControl(activatedControl);
        applyYaw(dir.x * controls.rotationSpeed);
        applyPitch(dir.y * controls.rotationSpeed);
        return true;
    }

    return false;
}

} // namespace c3d
} // namespace cam
} // namespace bl
