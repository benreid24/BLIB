#include <BLIB/Render/Config/PipelineSpecializationId.hpp>

#include <bit>

namespace bl
{
namespace rc
{
namespace cfg
{
std::uint32_t PipelineSpecializationId::parseIndexFromId(std::uint32_t id) {
    if (id == 0) { return 0; }
    return std::countr_zero(id);
}

bool PipelineSpecializationId::validateSingleId(std::uint32_t id) { return (id == 0) || std::has_single_bit(id); }

} // namespace cfg
} // namespace rc
} // namespace bl
