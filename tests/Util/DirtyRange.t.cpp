#include <BLIB/Util/DirtyRange.hpp>
#include <gtest/gtest.h>

namespace bl
{
namespace util
{
namespace unittest
{
TEST(DirtyRange, Combine) {
    DirtyRange r1(0, 5);
    DirtyRange r2(3, 5);
    r1.combine(r2);
    EXPECT_EQ(r1.start, 0);
    EXPECT_EQ(r1.size, 8);

    DirtyRange r3(10, 5);
    r1.combine(r3);
    EXPECT_EQ(r1.start, 0);
    EXPECT_EQ(r1.size, 15);

    DirtyRange r4(20, 5);
    r1.combine(r4);
    EXPECT_EQ(r1.start, 0);
    EXPECT_EQ(r1.size, 25);
}

TEST(DirtyRange, MarkDirty) {
    DirtyRange r;
    r.markDirty(5, 3);
    EXPECT_EQ(r.start, 5);
    EXPECT_EQ(r.size, 3);

    r.markDirty(2, 2);
    EXPECT_EQ(r.start, 2);
    EXPECT_EQ(r.size, 6);

    r.markDirty(10, 5);
    EXPECT_EQ(r.start, 2);
    EXPECT_EQ(r.size, 13);
}

TEST(DirtyRange, Reset) {
    DirtyRange r(0, 5);
    r.reset();
    EXPECT_EQ(r.start, 0);
    EXPECT_EQ(r.size, 0);
}

} // namespace unittest
} // namespace util
} // namespace bl
