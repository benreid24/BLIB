#ifndef BLIB_OBJECTS_COMPONENTS_INSTANCEGROUP_HPP
#define BLIB_OBJECTS_COMPONENTS_INSTANCEGROUP_HPP

#include <BLIB/Components/Color.hpp>
#include <BLIB/Components/RenderInstanceBuffer.hpp>
#include <BLIB/Components/Transform2D.hpp>
#include <BLIB/Components/Transform3D.hpp>
#include <BLIB/ECS/EntityBacked.hpp>
#include <BLIB/Objects/Components/DrawableProvider.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
/**
 * @brief Base component class for objects that support instanced rendering of themselves
 *
 * @tparam TInstanceBuffer The instance buffer ECS component type
 * @ingroup Objects
 */
template<typename TInstanceBuffer>
class InstanceGroup
: protected virtual ecs::EntityBacked
, protected virtual DrawableProvider {
public:
    /**
     * @brief Does nothing
     */
    InstanceGroup()
    : instanceBuffer(nullptr) {}

    /**
     * @brief Creates the render instance buffer on this object
     *
     * @param instanceCountHint The initial capacity of instances
     */
    void createInstanceGroup(std::uint32_t instanceCountHint) {
        instanceBuffer = this->engine().ecs().emplaceComponent<TInstanceBuffer>(entity(), instanceCountHint);
        automaticallySyncInstanceCount();
        instanceBuffer->addInstanceFromEntity(this->engine().ecs(), entity(), true);
    }

    /**
     * @brief Called automatically by create. Call manually if the instance buffer is created before the drawable
     *        component is created
     */
    void automaticallySyncInstanceCount() {
        if (instanceBuffer && this->getDrawable()) { instanceBuffer->syncDrawCountTo(*this->getDrawable()); }
    }

    /**
     * @brief Returns the render instance ECS component buffer
     */
    TInstanceBuffer* getInstanceBuffer() { return instanceBuffer; }

    /**
     * @brief Returns the render instance ECS component buffer
     */
    const TInstanceBuffer* getInstanceBuffer() const { return instanceBuffer; }

private:
    TInstanceBuffer* instanceBuffer;
};

/// Private implementation details
namespace detail
{
struct DefaultInstancePayload {
    glm::mat4 modelMatrix;
    glm::vec4 color;
};

using Transform3DInstanceComponent = com::
    RenderInstanceComponent<DefaultInstancePayload, com::Transform3D, glm::mat4, &DefaultInstancePayload::modelMatrix>;

using Transform2DInstanceComponent = com::
    RenderInstanceComponent<DefaultInstancePayload, com::Transform2D, glm::mat4, &DefaultInstancePayload::modelMatrix>;

using ColorInstanceComponent =
    com::RenderInstanceComponent<DefaultInstancePayload, com::Color, glm::vec4, &DefaultInstancePayload::color>;

using DefaultInstanceBuffer2D =
    com::RenderInstanceBuffer<DefaultInstancePayload, Transform2DInstanceComponent, ColorInstanceComponent>;

using DefaultInstanceBuffer3D =
    com::RenderInstanceBuffer<DefaultInstancePayload, Transform3DInstanceComponent, ColorInstanceComponent>;

} // namespace detail

/**
 * @brief Render instance group for 2d objects. Per-instance data is a transform and a color
 *
 * @ingroup Objects
 */
using DefaultInstanceGroup2D = InstanceGroup<detail::DefaultInstanceBuffer2D>;

/**
 * @brief Render instance group for 3d objects. Per-instance data is a transform and a color
 *
 * @ingroup Objects
 */
using DefaultInstanceGroup3D = InstanceGroup<detail::DefaultInstanceBuffer3D>;

} // namespace bcom
} // namespace obj
} // namespace bl

#endif
