#include <BLIB/Components/Transform2D.hpp>

#include <BLIB/Render/Config/Constants.hpp>
#include <BLIB/Render/Vulkan/VulkanLayer.hpp>
#include <glm/gtx/transform.hpp>

namespace bl
{
namespace com
{
Transform2D::Transform2D()
: origin(0.f, 0.f)
, position(0.f, 0.f)
, scaleFactors(1.f, 1.f)
, rotation(0.f)
, depth(0.f) {}

Transform2D::Transform2D(const glm::vec2& pos, float rotation)
: origin(0.f, 0.f)
, position(pos)
, scaleFactors(1.f, 1.f)
, rotation(rotation)
, depth(0.f) {
    clampAngle();
}

void Transform2D::setOrigin(const glm::vec2& o) {
    origin = o;
    makeDirty();
}

void Transform2D::setPosition(const glm::vec2& pos) {
    position = pos;
    makeDirty();
}

void Transform2D::move(const glm::vec2& delta) {
    position += delta;
    makeDirty();
}

glm::vec2 Transform2D::getGlobalPosition() const {
    glm::vec2          result = position;
    const Transform2D* t      = this;
    while (t->hasParent()) {
        t = &t->getParent();
        result += t->getLocalPosition();
    }
    return result;
}

void Transform2D::setDepth(float d) {
    depth = d;
    makeDirty();
}

void Transform2D::addDepth(float delta) {
    depth += delta;
    makeDirty();
}

float Transform2D::getDepth() const { return depth; }

float Transform2D::getGlobalDepth() const {
    if (hasParent()) { return getParent().getGlobalDepth() + depth; }
    return depth;
}

void Transform2D::setScale(const glm::vec2& factors) {
    scaleFactors = factors;
    makeDirty();
}

void Transform2D::setScale(float factor) {
    scaleFactors.x = factor;
    scaleFactors.y = factor;
    makeDirty();
}

void Transform2D::scale(const glm::vec2& factors) {
    scaleFactors.x *= factors.x;
    scaleFactors.y *= factors.y;
    makeDirty();
}

void Transform2D::scale(float factor) {
    scaleFactors.x *= factor;
    scaleFactors.y *= factor;
    makeDirty();
}

void Transform2D::setRotation(float angle) {
    rotation = angle;
    clampAngle();
    makeDirty();
}

void Transform2D::rotate(float delta) {
    rotation += delta;
    clampAngle();
    makeDirty();
}

void Transform2D::refreshShaderPayload(glm::mat4& dest) { dest = getGlobalTransform(); }

glm::mat4 Transform2D::createTransformMatrix(
    const glm::vec2& origin,
    const glm::vec3& position,
    const glm::vec2& scale,
    float            rotation
) {
    glm::mat4 result = glm::translate(position);
    result           = glm::scale(result, glm::vec3(scale, 1.f));
    result           = glm::rotate(result, glm::radians(rotation), rc::cfg::Constants::Rotate2DAxis);
    result           = glm::translate(result, glm::vec3(-origin, 0.f));
    return result;
}

glm::mat4 Transform2D::getLocalTransform() const {
    return createTransformMatrix(origin, glm::vec3(position, depth), scaleFactors, rotation);
}

const glm::mat4& Transform2D::getGlobalTransform() {
    ensureUpdated();
    return cachedGlobalTransform;
}

bool Transform2D::isDirty() const {
    if (ParentAwareVersioned::refreshRequired()) { return true; }
    return ShaderResourceComponentBase::isDirty();
}

void Transform2D::makeDirty() {
    if (markDirty()) { incrementVersion(); }
}

void Transform2D::ensureUpdated() {
    if (ParentAwareVersioned::refreshRequired()) {
        incrementVersion(); // for children to pick up change
        ShaderResourceComponentBase::markDirty();
        markRefreshed();

        if (hasParent()) {
            // TODO - only parent position? how to anchor in case of scaled/rotated parent?
            //      - use parentTform*pos to compute anchor point?
            cachedGlobalTransform = computeGlobalTransform();
        }
        else { cachedGlobalTransform = getLocalTransform(); }
    }
}

glm::vec3 Transform2D::transformPoint(const glm::vec3& src) const {
    glm::mat4        localMat(1.f);
    const glm::mat4* mat = &localMat;
    if (refreshRequired()) { localMat = computeGlobalTransform(); }
    else { mat = &cachedGlobalTransform; }

    const glm::vec4 np = (*mat) * glm::vec4(src, 1.f);
    return {np.x, np.y, np.z};
}

glm::mat4 Transform2D::computeGlobalTransform() const {
    return createTransformMatrix(origin, glm::vec3(getGlobalPosition(), getGlobalDepth()), scaleFactors, rotation);
}

void Transform2D::clampAngle() {
    if (rotation >= 360.f) {
        const float div       = rotation / 360.f;
        const float rotations = std::floor(div);
        rotation -= rotations * 360.f;
    }
    else if (rotation < 0.f) {
        const float div       = rotation / -360.f;
        const float rotations = std::floor(div) + 1;
        rotation += rotations * 360.f;
    }
}

} // namespace com
} // namespace bl
