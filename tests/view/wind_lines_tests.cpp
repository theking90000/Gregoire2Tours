#include <g2t/view/wind_lines.hpp>

#include <doctest/doctest.h>

#include <cmath>

using namespace g2t;
using namespace g2t::view;

namespace {

// A runner's camera, looking ahead and a little down.
[[nodiscard]] gfx::Camera camera_of(f32 aspect, f32 fov_y, f32 down) {
    return {
        .forward = normalize(Vec3{0.0f, -std::tan(radians(down)), 1.0f}),
        .up      = kUp,
        .fov_y   = radians(fov_y),
        .aspect  = aspect,
        .z_near  = 1.0f,
        .z_far   = 3000.0f,
    };
}

// A streak that must be flying.
[[nodiscard]] WindLine flying_line(u32 index, f64 distance, const gfx::Camera& camera) {
    const std::optional<WindLine> line = wind_line(index, distance, 200.0f, 1.0f, camera);
    REQUIRE(line.has_value());
    return line.value_or(WindLine{});
}

[[nodiscard]] u32 flying(f64 distance, f32 density, const gfx::Camera& camera) {
    u32 count = 0;
    for (u32 i = 0; i < WindLinesSettings{}.count; ++i) {
        count += wind_line(i, distance, 200.0f, density, camera) ? 1u : 0u;
    }
    return count;
}

} // namespace

TEST_CASE("wind lines: none below a speed, more and more above it (C18)") {
    const WindLinesSettings settings;
    CHECK(wind_density(0.0f) == 0.0f);
    CHECK(wind_density(settings.threshold) == 0.0f);
    CHECK(wind_density(1.0f) == 1.0f);
    CHECK(wind_density(0.6f) > wind_density(0.3f));

    const gfx::Camera camera = camera_of(16.0f / 9.0f, 50.0f, 6.0f);
    u32               sparse = 0;
    u32               dense  = 0;
    u32               none   = 0;
    for (int i = 0; i < 200; ++i) {
        const f64 distance = 37.0 * i;
        none += flying(distance, 0.0f, camera);
        sparse += flying(distance, 0.25f, camera);
        dense += flying(distance, 1.0f, camera);
    }
    CHECK(none == 0);
    CHECK(sparse > 0);
    CHECK(dense > 2 * sparse);
    CHECK(dense == 200 * settings.count); // all of them at the top
}

TEST_CASE("wind lines: around the edges, flying outwards, never over the plane (C18)") {
    const WindLinesSettings settings;
    for (const gfx::Camera& camera :
         {camera_of(16.0f / 9.0f, 50.0f, 6.0f), camera_of(390.0f / 844.0f, 80.0f, 30.0f)}) {
        const Mat4 view_projection = camera.view_projection(ClipDepth::ZeroToOne);
        for (u32 i = 0; i < settings.count; ++i) {
            std::optional<Vec2> before;
            for (int step = 0; step < 400; ++step) {
                const f64      distance = 0.5 * step;
                const WindLine line     = flying_line(i, distance, camera);
                CHECK(line.length >= 0.0f);
                CHECK(line.length <= 200.0f * settings.trail + 1e-3f);
                const std::optional<Vec2> seen = gfx::project(view_projection, line.centre);
                if (!seen) {
                    before.reset(); // behind the camera: gone
                    continue;
                }
                // From the centre of the picture, -1 to 1 to its edges, y up.
                const Vec2 from_centre{(2.0f * seen->x) - 1.0f, 1.0f - (2.0f * seen->y)};
                const f32  reach = length(from_centre);
                CHECK(reach >= settings.near_screen - 1e-3f);
                // Never in the bottom sector, where the plane is.
                CHECK(from_centre.y >= std::sin(settings.lowest) * reach - 1e-3f);
                if (before) {
                    const Vec2 was{(2.0f * before->x) - 1.0f, 1.0f - (2.0f * before->y)};
                    // Outwards, unless it went round to be born again.
                    if (reach < length(was) - 1e-3f) {
                        CHECK(line.length < 0.5f * 200.0f * settings.trail);
                    }
                }
                before = seen;
            }
        }
    }
}

TEST_CASE("wind lines: along the view, the same for the same distance (C18)") {
    const gfx::Camera camera = camera_of(16.0f / 9.0f, 50.0f, 6.0f);
    const WindLine    a      = flying_line(3, 1234.5, camera);
    const WindLine    b      = flying_line(3, 1234.5, camera);
    CHECK(a.centre == b.centre);
    CHECK(a.length == b.length);
    const Vec3 along = a.rotation * Vec3{0.0f, 0.0f, 1.0f};
    CHECK(dot(along, camera.forward) == doctest::Approx(1.0f));
    CHECK_FALSE(wind_line(WindLinesSettings{}.count, 1234.5, 200.0f, 1.0f, camera));
    CHECK_FALSE(wind_line(3, 1234.5, 0.0f, 1.0f, camera));
}
