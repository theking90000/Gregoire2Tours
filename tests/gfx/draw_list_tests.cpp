#include <g2t/gfx/camera.hpp>
#include <g2t/gfx/draw_list.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/approx.hpp>

using namespace g2t;
using namespace g2t::gfx;
using g2t::testing::allocation_count;

namespace {

constexpr ClipDepth kDepth = ClipDepth::ZeroToOne;
constexpr Sphere    kUnit{.center = {}, .radius = 1.0f};

// A camera looking down -Z: copies at negative z are in view.
Frustum view_frustum() {
    const Camera camera{.z_near = 1.0f, .z_far = 500.0f};
    return Frustum::from(camera.view_projection(kDepth), kDepth);
}

Transform at(f32 x, f32 z) {
    return {.position = {x, 0.0f, z}};
}

} // namespace

TEST_CASE("draw list groups copies by mesh, one batch per mesh") {
    DrawList list(16, 4);
    list.begin(view_frustum());
    CHECK(list.add(2, kUnit, at(0.0f, -10.0f)));
    CHECK(list.add(0, kUnit, at(1.0f, -20.0f)));
    CHECK(list.add(2, kUnit, at(2.0f, -30.0f)));
    CHECK(list.add(0, kUnit, at(3.0f, -40.0f)));
    CHECK(list.add(2, kUnit, at(4.0f, -50.0f)));
    list.finish();

    REQUIRE(list.batches().size() == 2);
    CHECK(list.instances().size() == 5);
    for (const DrawBatch& batch : list.batches()) {
        CHECK(batch.count == (batch.mesh == 2 ? 3 : 2));
        // The batch's instances are its mesh's, in the order they were added.
        f32 previous_x = -1.0f;
        for (u32 i = batch.first; i < batch.first + batch.count; ++i) {
            const f32 x = list.instances()[i].rows[0].w;
            CHECK(x > previous_x);
            CHECK(static_cast<int>(x) % 2 == (batch.mesh == 2 ? 0 : 1));
            previous_x = x;
        }
    }
    // Nearest batch first: mesh 2 has a copy 9 m away, mesh 0 only 19 m.
    CHECK(list.batches()[0].mesh == 2);
    CHECK(list.batches()[0].distance == doctest::Approx(9.0f));
    CHECK(list.stats().batches == 2);
}

TEST_CASE("draw list culls what the camera cannot see") {
    DrawList list(16, 2);
    list.begin(view_frustum());
    CHECK(list.add(0, kUnit, at(0.0f, -10.0f)));
    CHECK_FALSE(list.add(0, kUnit, at(0.0f, 10.0f)));    // behind
    CHECK_FALSE(list.add(0, kUnit, at(0.0f, -600.0f)));  // beyond the far plane
    CHECK_FALSE(list.add(0, kUnit, at(100.0f, -10.0f))); // far right
    // The sphere is moved with the copy: offset, rotated and scaled.
    const Sphere offset{.center = {0.0f, 0.0f, 20.0f}, .radius = 1.0f};
    CHECK(list.add(1, offset, at(0.0f, -30.0f))); // centre at z = -10
    CHECK_FALSE(list.add(1, offset, {.position = {0.0f, 0.0f, -30.0f}, .scale = 2.0f}));
    CHECK_FALSE(list.add(kNoMesh, kUnit, at(0.0f, -10.0f)));
    list.finish();
    CHECK(list.stats().submitted == 6);
    CHECK(list.stats().culled == 4);
    CHECK(list.stats().drawn == 2);
}

TEST_CASE("draw list refuses copies beyond its capacity and counts them") {
    DrawList list(3, 1);
    list.begin(view_frustum());
    for (int i = 0; i < 5; ++i) {
        list.add(0, kUnit, at(0.0f, -10.0f));
    }
    list.finish();
    CHECK(list.stats().drawn == 3);
    CHECK(list.stats().dropped == 2);
    CHECK(list.instances().size() == 3);

    // The next frame starts over.
    list.begin(view_frustum());
    list.add(0, kUnit, at(0.0f, -10.0f));
    list.finish();
    CHECK(list.stats().dropped == 0);
    CHECK(list.stats().drawn == 1);
}

TEST_CASE("draw list builds a frame without allocating") {
    DrawList      list(256, 8);
    const Frustum frustum = view_frustum();
    const usize   before  = allocation_count();
    for (int frame = 0; frame < 3; ++frame) {
        list.begin(frustum);
        for (u32 i = 0; i < 250; ++i) {
            list.add(static_cast<MeshId>(i % 8), kUnit, at(static_cast<f32>(i % 7), -20.0f));
        }
        list.finish();
    }
    CHECK(allocation_count() == before);
}

TEST_CASE("draw list culls where the bent world is drawn (C16 T7)") {
    // Looking along +z, as the game's camera does.
    const Camera  camera{.forward = {0.0f, 0.0f, 1.0f}, .z_near = 1.0f, .z_far = 1000.0f};
    const Frustum frustum = Frustum::from(camera.view_projection(kDepth), kDepth);
    // Above the view straight (its top is at 289 m, 500 m ahead), in it
    // once bent down by 250 m (500 m past a start at 0).
    const Transform high{.position = {0.0f, 400.0f, 500.0f}};
    DrawList        list(4, 1);
    list.begin(frustum);
    CHECK_FALSE(list.add(0, kUnit, high));
    list.begin(frustum, {.down = 1e-3f});
    CHECK(list.add(0, kUnit, high));
    // Straight up to the start: nothing moves before it.
    list.begin(frustum, {.down = 1e-3f, .start = 600.0f});
    CHECK_FALSE(list.add(0, kUnit, high));
    // In the view straight, under it once bent: culled.
    const Transform low{.position = {0.0f, -250.0f, 500.0f}};
    list.begin(frustum);
    CHECK(list.add(0, kUnit, low));
    list.begin(frustum, {.down = 1e-3f});
    CHECK_FALSE(list.add(0, kUnit, low));
    // The CPU bends as the shader does: square of the distance past the start.
    CHECK(bent({0.0f, 0.0f, 1300.0f}, {.down = 1e-4f, .start = 300.0f}).y ==
          doctest::Approx(-100.0f));
    CHECK(bent({0.0f, 0.0f, 200.0f}, {.down = 1e-4f, .start = 300.0f}).y == 0.0f);
}
