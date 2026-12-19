#ifndef BLIB_RENDER_CONFIG_PIPELINESPECIALIZATIONID_HPP
#define BLIB_RENDER_CONFIG_PIPELINESPECIALIZATIONID_HPP

#include <cstdint>

namespace bl
{
namespace rc
{
namespace cfg
{
/**
 * @brief Collection of helpers for pipeline specialization ids as bit fields
 *
 * @ingroup Renderer
 */
struct PipelineSpecializationId {
    /// The id to use to get the default pipeline settings
    static constexpr std::uint32_t Main = 0x0;

    /**
     * @brief Creates a specialization id from the given index
     *
     * @param index The pipeline local index of the specialization
     * @return The pipeline specialization id
     */
    static constexpr std::uint32_t createIdFromIndex(std::uint32_t index) { return 0x1 << index; }

    /**
     * @brief Parses the given specialization id bitset and extracts the index
     *
     * @param id The pipeline specialization id to parse
     * @return The index of the first set bit
     */
    static std::uint32_t parseIndexFromId(std::uint32_t id);

    /**
     * @brief Validates that the given specialization id has only a single bit set or is 0
     *
     * @param id The pipeline specialization id to validate
     * @return True if the id is 0 or has a single bit set, false otherwise
     */
    static bool validateSingleId(std::uint32_t id);
};

} // namespace cfg
} // namespace rc
} // namespace bl

#endif
