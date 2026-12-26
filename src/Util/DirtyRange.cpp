#include <BLIB/Util/DirtyRange.hpp>

#include <algorithm>

namespace bl
{
namespace util
{
DirtyRange::DirtyRange()
: start(0)
, size(0) {}

DirtyRange::DirtyRange(std::uint32_t i, std::uint32_t n)
: start(i)
, size(n) {}

void DirtyRange::combine(const DirtyRange& other) {
    if (size == 0) {
        start = other.start;
        size  = other.size;
        return;
    }
    if (other.size == 0) { return; }

    const std::uint32_t end = std::max(start + size, other.start + other.size);
    start                   = std::min(start, other.start);
    size                    = end - start;
}

void DirtyRange::reset() {
    start = 0;
    size  = 0;
}

void DirtyRange::markDirty(std::uint32_t i, std::uint32_t n) { combine(DirtyRange{i, n}); }

} // namespace util
} // namespace bl
