#include <g2t/gfx/line_list.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

using namespace g2t;
using namespace g2t::gfx;

TEST_CASE("a line list keeps both ends and the colour as sRGB bytes") {
    LineList lines(4);
    lines.begin();
    CHECK(lines.line({1.0f, 2.0f, 3.0f}, {4.0f, 5.0f, 6.0f}, 0x40E0FF));
    REQUIRE(lines.vertices().size() == 2);
    CHECK(lines.lines() == 1);
    CHECK(lines.vertices()[0].position == Vec3{1.0f, 2.0f, 3.0f});
    CHECK(lines.vertices()[1].position == Vec3{4.0f, 5.0f, 6.0f});
    CHECK(lines.vertices()[1].color == std::array<u8, 4>{0x40, 0xE0, 0xFF, 0xFF});
}

TEST_CASE("a box is its twelve edges, and an empty box nothing") {
    LineList lines(32);
    lines.begin();
    lines.box({.min = {-1.0f, 0.0f, -2.0f}, .max = {1.0f, 3.0f, 2.0f}}, 0xFF0000);
    CHECK(lines.lines() == 12);
    for (const LineVertex& end : lines.vertices()) {
        CHECK((end.position.x == -1.0f || end.position.x == 1.0f));
        CHECK((end.position.y == 0.0f || end.position.y == 3.0f));
        CHECK((end.position.z == -2.0f || end.position.z == 2.0f));
    }
    lines.begin();
    lines.box(kEmptyBox, 0xFF0000);
    CHECK(lines.lines() == 0);
}

TEST_CASE("a full line list drops and counts, without allocating, and begin() empties it") {
    LineList lines(2);
    lines.begin();
    {
        const usize before = testing::allocation_count();
        CHECK(lines.line({}, {1.0f, 0.0f, 0.0f}, 0xFFFFFF));
        CHECK(lines.line({}, {0.0f, 1.0f, 0.0f}, 0xFFFFFF));
        CHECK_FALSE(lines.line({}, {0.0f, 0.0f, 1.0f}, 0xFFFFFF));
        CHECK(testing::allocation_count() == before);
    }
    CHECK(lines.lines() == 2);
    CHECK(lines.dropped() == 1);
    lines.begin();
    CHECK(lines.lines() == 0);
    CHECK(lines.dropped() == 0);
}
