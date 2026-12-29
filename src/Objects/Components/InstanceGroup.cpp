#include <BLIB/Objects/Components/InstanceGroup.hpp>

#include <BLIB/Engine/Engine.hpp>
#include <BLIB/Objects/Components/RenderComponentBuffer.hpp>

namespace bl
{
namespace obj
{
namespace bcom
{
InstanceGroup::InstanceGroup()
: firstBufferMember(nullptr) {}

void InstanceGroup::createInstanceGroup(std::uint32_t instanceCount) {
    BL_ASSERT(firstBufferMember != nullptr, "Instance group must have at least one render component buffer member");

    detail::RenderComponentBufferBase* buffer = firstBufferMember;
    while (buffer) {
        buffer->createBuffer(engine().ecs(), entity(), instanceCount);
        buffer = buffer->next;
    }
    automaticallySyncInstanceCount();
}

void InstanceGroup::automaticallySyncInstanceCount() {
    BL_ASSERT(firstBufferMember != nullptr, "Instance group must have at least one render component buffer member");

    firstBufferMember->automaticallySyncInstanceCount(getDrawable());
}

void InstanceGroup::registerBufferMember(detail::RenderComponentBufferBase* buffer) {
    if (!firstBufferMember) { firstBufferMember = buffer; }
    else {
        detail::RenderComponentBufferBase* current = firstBufferMember;
        while (current->next) { current = current->next; }
        current->next = buffer;
    }
}

} // namespace bcom
} // namespace obj
} // namespace bl
