#include <BLIB/Components/Locomotion3DController.hpp>

#include <BLIB/Components/Character3DInterface.hpp>
#include <cmath>

namespace bl
{
namespace com
{
namespace
{
float mix(float current, float target, float acceleration, float deceleration, float dt) {
    const float a = std::signbit(target) != std::signbit(current) ?
                        acceleration + deceleration :
                        (std::abs(target) > std::abs(current) ? acceleration : deceleration);
    if (a <= 0.f) { return target; }
    const float s = current < target ? 1.f : -1.f;
    return glm::clamp(current + a * s * dt, std::min(current, target), std::max(current, target));
}
} // namespace

Locomotion3DController::Locomotion3DController(Character3DInterface& character, const Settings& settings)
: settings(settings)
, character(character)
, accumulatedMoveFactors(0.f)
, desiredControlVelocity(0.f)
, rotationFactors(0.f) {}

void Locomotion3DController::moveForward(float factor, bool replace) {
    const glm::vec3 d = factor * rc::cfg::Constants::ForwardDirection;
    if (replace) { accumulatedMoveFactors = d; }
    else { accumulatedMoveFactors += d; }
}

void Locomotion3DController::moveRight(float factor, bool replace) {
    const glm::vec3 d = factor * rc::cfg::Constants::RightDirection;
    if (replace) { accumulatedMoveFactors = d; }
    else { accumulatedMoveFactors += d; }
}

void Locomotion3DController::moveUp(float factor, bool replace) {
    const glm::vec3 d = factor * rc::cfg::Constants::UpDirection;
    if (replace) { accumulatedMoveFactors = d; }
    else { accumulatedMoveFactors += d; }
}

void Locomotion3DController::move(const glm::vec3& dir) { desiredControlVelocity = dir * settings.movementSpeed; }

void Locomotion3DController::move(const glm::vec3& dir, float factor) {
    desiredControlVelocity = glm::normalize(dir) * factor * settings.movementSpeed;
}

void Locomotion3DController::move(const glm::vec2& dir) {
    desiredControlVelocity = glm::vec3(dir.x, 0.f, dir.y) * settings.movementSpeed;
}

void Locomotion3DController::move(const glm::vec2& dir, float factor) {
    desiredControlVelocity = glm::normalize(glm::vec3(dir.x, 0.f, dir.y)) * factor * settings.movementSpeed;
}

void Locomotion3DController::stop() {
    accumulatedMoveFactors = glm::vec3(0.f);
    desiredControlVelocity = glm::vec3(0.f);
}

void Locomotion3DController::jump(float factor, bool mustBeOnGround) {
    if (mustBeOnGround && !character.isOnGround()) { return; }

    const float h = settings.jumpHeight * factor;
    const float v = std::sqrt(2.f * h * glm::length(character.getGravity()));
    character.impulseVelocityUp(v);
}

void Locomotion3DController::rotateYaw(float factor) { rotationFactors.y += factor; }

void Locomotion3DController::setYaw(float degrees) {
    const glm::quat rot = glm::normalize(glm::angleAxis(glm::radians(degrees), rc::cfg::Constants::UpDirection));
    character.setRotation(rot);
}

float Locomotion3DController::getYaw() const { return character.getTransform().getOrientation().getYaw(); }

void Locomotion3DController::rotatePitch(float factor) { rotationFactors.x += factor; }

void Locomotion3DController::setPitch(float degrees) { character.getLocalOrientation().setPitch(degrees); }

float Locomotion3DController::getPitch() const { return character.getGlobalOrientation().getPitch(); }

void Locomotion3DController::rotateRoll(float factor) { rotationFactors.z += factor; }

void Locomotion3DController::setRoll(float degrees) { character.getLocalOrientation().setRoll(degrees); }

float Locomotion3DController::getRoll() const { return character.getGlobalOrientation().getRoll(); }

void Locomotion3DController::update(float dt) {
    if (rotationFactors != glm::vec3(0.f)) {
        const glm::vec3 rot = rotationFactors * settings.rotationSpeed * dt;
        character.getLocalOrientation().applyPitch(rot.x);
        character.rotateYaw(rot.y);
        character.getLocalOrientation().applyRoll(rot.z);
        rotationFactors = glm::vec3(0.f);
    }

    if (accumulatedMoveFactors != glm::vec3(0.f)) {
        const float m = glm::max(
            glm::max(std::abs(accumulatedMoveFactors.x), std::abs(accumulatedMoveFactors.y)),
            std::abs(accumulatedMoveFactors.z)
        );
        accumulatedMoveFactors = glm::normalize(accumulatedMoveFactors);
        desiredControlVelocity = settings.movementSpeed * m * accumulatedMoveFactors;
        accumulatedMoveFactors = glm::vec3(0.f);
    }

    const glm::quat rot                        = character.getTransform().getGlobalRotation();
    const glm::vec3 actualControlVelocityLocal = glm::inverse(rot) * character.getControlVelocity();
    const glm::vec3 newActualControlVelocity(
        mix(actualControlVelocityLocal.x, desiredControlVelocity.x, settings.acceleration, settings.deceleration, dt),
        mix(actualControlVelocityLocal.y, desiredControlVelocity.y, settings.acceleration, settings.deceleration, dt),
        mix(actualControlVelocityLocal.z, desiredControlVelocity.z, settings.acceleration, settings.deceleration, dt)
    );

    if (glm::length2(newActualControlVelocity) > 0.f) {
        // this method compensates for gravity direction and ground slope
        character.moveLocalDirection(glm::normalize(newActualControlVelocity), glm::length(newActualControlVelocity));
    }
    else { character.zeroControlVelocity(); }

    if (settings.requireContinuedInputToMove) { desiredControlVelocity = glm::vec3(0.f); }
}

glm::vec3 Locomotion3DController::getPosition() const { return character.getTransform().getGlobalPosition(); }

glm::vec3 Locomotion3DController::getForwardDir() const { return character.getTransform().getGlobalForwardDir(); }

} // namespace com
} // namespace bl
