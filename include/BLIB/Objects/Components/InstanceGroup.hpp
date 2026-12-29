#ifndef BLIB_OBJECTS_COMPONENTS_INSTANCEGROUP_HPP
#define BLIB_OBJECTS_COMPONENTS_INSTANCEGROUP_HPP

#include <BLIB/Components/Color.hpp>
#include <BLIB/Components/RenderComponentBuffer.hpp>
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
namespace detail
{
class RenderComponentBufferBase;
}

/**
 * @brief Base component class for objects that support instanced rendering of themselves
 *
 * @ingroup Objects
 */
class InstanceGroup
: public virtual ecs::EntityBacked
, protected virtual DrawableProvider {
public:
    /**
     * @brief Does nothing
     */
    InstanceGroup();

    /**
     * @brief Creates the render instance buffer on this object
     *
     * @param instanceCountHint The initial capacity of instances
     */
    void createInstanceGroup(std::uint32_t instanceCountHint);

    /**
     * @brief Called automatically by create. Call manually if the instance buffer is created before the drawable
     *        component is created
     */
    void automaticallySyncInstanceCount();

private:
    detail::RenderComponentBufferBase* firstBufferMember;

    void registerBufferMember(detail::RenderComponentBufferBase* buffer);

    friend class detail::RenderComponentBufferBase;
};

} // namespace bcom
} // namespace obj
} // namespace bl

#endif
