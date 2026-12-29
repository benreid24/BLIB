#include <BLIB/Objects/Components/RenderComponentBuffer.hpp>

#include <BLIB/Objects/Components/InstanceGroup.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
namespace detail
{
RenderComponentBufferBase::RenderComponentBufferBase(InstanceGroup& me)
: next(nullptr) {
    me.registerBufferMember(this);
}

} // namespace detail
} // namespace bcom
} // namespace obj
} // namespace bl
