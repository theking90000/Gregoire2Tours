#include <g2t/anim/ease.hpp>
#include <g2t/anim/smooth.hpp>
#include <g2t/core/math.hpp>
#include <g2t/core/random.hpp>
#include <g2t/view/scene_view.hpp>

#include "particle_meshes.hpp"

#include <array>
#include <bit>
#include <cmath>

namespace g2t::view {

CarpetRide CarpetMotion::update(const CarpetFrame& frame, Quat attitude, Vec2 velocity, f32 boost,
                                f32 dt) noexcept {
    if (frame.left <= 0.0) {
        *this = {};
        return {.craft = attitude, .cloth = attitude};
    }
    const auto age  = static_cast<f32>(frame.duration - frame.left);
    const f32  open = anim::ease(anim::Ease::SineInOut, age / 0.52f);
    const f32  size = anim::ease(anim::Ease::QuadOut, age / 0.12f) *
                      anim::ease(anim::Ease::SineInOut, static_cast<f32>(frame.left) / 0.48f) *
                      (1.0f - smoothstep(0.0f, 0.6f, boost));
    // Lead the normal attitude springs at the start of the lane change.
    // The hem carries on moving for a moment when the wheels straighten.
    lean_             = anim::damp(lean_, clamp(velocity.x / 200.0f, -1.0f, 1.0f), 0.021f, dt);
    turn_             = anim::damp(turn_, lean_, 0.075f, dt);
    climb_            = anim::damp(climb_, clamp(velocity.y / 115.0f, -1.0f, 1.0f), 0.055f, dt);
    const f32  weight = size * open;
    const Quat craft =
        attitude * flight_rotation(radians(7) * lean_ * weight, 0, radians(4) * lean_ * weight);
    const f32 pivot = radians(6) * clamp(turn_ - lean_, -1.0f, 1.0f);
    return {
        .craft    = craft,
        .cloth    = craft * Quat::from_axis_angle(kUp, pivot),
        .lift     = 1.3f * size * std::sin(kPi * smoothstep(0.12f, 0.60f, age)),
        .size     = size,
        .unfurled = open,
        .bend     = climb_,
    };
}

namespace {

constexpr f32 kHalfLength = 16.0f;
constexpr f32 kHalfWidth  = 8.5f;

// A 2 m strip across the carpet. Both meshes share this profile: the
// fabric sits low under the landing gear and curls up along the piping.
[[nodiscard]] constexpr f32 edge_height(f32 x) noexcept {
    return 0.95f * smoothstep(5.9f, 9.0f, std::abs(x));
}

[[nodiscard]] ModelRef strip(gfx::MeshStore& meshes, bool decorated) {
    constexpr u32               kRed   = 0xD7263D;
    constexpr u32               kBlue  = 0x1B2A41;
    constexpr u32               kGold  = 0xFFC62E;
    constexpr u32               kIvory = 0xFFF6A8;
    std::array<gfx::Vertex, 96> vertices{};
    std::array<u32, 144>        indices{};
    Box                         bounds = kEmptyBox;
    usize                       count  = 0;
    const auto                  patch  = [&](u32 color, Vec3 a, Vec3 b, Vec3 c, Vec3 d) {
        const auto rgba   = vertex_color(color);
        const Vec3 normal = normalize(cross(b - a, c - a));
        const u32  first  = static_cast<u32>(count * 4);
        u32        v      = first;
        for (const Vec3 p : {a, b, c, d}) {
            vertices.at(v++) = {.position = p, .normal = normal, .color = rgba};
            bounds           = enclose(bounds, p);
        }
        usize index = 6 * count++;
        for (const u32 i : {0u, 1u, 2u, 0u, 2u, 3u}) {
            indices.at(index++) = first + i;
        }
    };
    // Small overlap where the strips hinge. Give the cloth a dark reverse
    // side, visible when it rolls up and when it tears.
    const auto band = [&](u32 color, f32 x0, f32 x1) {
        const Vec3 a{x0, edge_height(x0), -1.16f};
        const Vec3 b{x1, edge_height(x1), -1.16f};
        const Vec3 along{0, 0, 2.32f};
        const Vec3 under{0, -0.12f, 0};
        patch(color, a, a + along, b + along, b);
        patch(color == kRed ? 0xA30E28 : color, a + under, b + under, b + under + along,
              a + under + along);
    };
    band(kRed, -5.9f, 5.9f);
    for (const f32 side : {-1.0f, 1.0f}) {
        const auto border = [&](u32 color, f32 inner, f32 outer) {
            band(color, side > 0 ? inner : -outer, side > 0 ? outer : -inner);
        };
        border(kGold, 5.9f, 6.3f);
        border(kBlue, 6.3f, 8.1f);
        border(kGold, 8.1f, kHalfWidth);
        if (decorated) {
            // Paired, forward-pointing runway chevrons and ivory diamonds.
            const f32  inner = 2.1f * side;
            const f32  outer = 5.45f * side;
            const f32  h     = 0.09f;
            const Vec3 a{inner, h, -0.12f};
            const Vec3 b{inner, h, 0.96f};
            const Vec3 c{outer, h, 0.12f};
            const Vec3 d{outer, h, -0.96f};
            patch(kGold, a, side > 0 ? b : d, c, side > 0 ? d : b);
            const auto jewel = [&](f32 at, f32 z) {
                return Vec3{
                    at,
                    lerp(edge_height(6.3f), edge_height(8.1f), (std::abs(at) - 6.3f) / 1.8f) + h,
                    z};
            };
            const f32 mid = 7.2f * side;
            patch(kIvory, jewel(mid - 0.64f, 0), jewel(mid, 0.96f), jewel(mid + 0.64f, 0),
                  jewel(mid, -0.96f));
        }
    }
    const auto id = meshes.add({.vertices = std::span(vertices).first(4 * count),
                                .indices  = std::span(indices).first(6 * count),
                                .bounds   = bounds,
                                .label    = decorated ? "runway embroidery" : "carpet"});
    return {.mesh = id, .bounds = bounding_sphere(bounds), .is_silhouette = false};
}

// At the moving fold the remainder winds under the deck, out of the
// wheels' way. A wave travels nose to tail; only the loose ends lift.
[[nodiscard]] Vec3 spine(f32 z, f32 fold, f32 time, f32 bend) noexcept {
    if (z > fold) {
        constexpr f32 kRadius = 2.1f;
        const f32     angle   = (z - fold) / kRadius;
        return {0, kRadius * (std::cos(angle) - 1), fold + kRadius * std::sin(angle)};
    }
    const f32 tail = smoothstep(-6, -16, z);
    const f32 nose = smoothstep(13, 16, z);
    const f32 wind =
        0.86f * std::sin(0.39f * z + 7.5f * time) + 0.22f * std::sin(0.68f * z + 12 * time);
    const f32 wave = tail * (wind - 0.48f - 1.9f * bend) + nose * (0.32f * wind + 0.46f);
    return {0, wave * smoothstep(0, 4, fold - z), z};
}

} // namespace

void SceneView::make_carpet() {
    cloth_                      = strip(meshes_, false);
    embroidered_                = strip(meshes_, true);
    glow_.at(cloth_.mesh)       = 0.28f;
    glow_.at(embroidered_.mesh) = 0.28f;
}

void SceneView::add_carpet_tear(Vec3d base, Seconds time, Vec3d eye) noexcept {
    const Seconds broke = context_.carpet.broke;
    if (broke < 0.0 || time - broke >= 0.6) {
        return;
    }
    // Strips of the actual fabric tumble away amid the gold threads.
    const ParticleEffect tear{.burst  = {.count       = 32,
                                         .speed       = 95,
                                         .drag        = 4,
                                         .lifetime    = 0.6f,
                                         .size        = 1.0f,
                                         .normal      = normalize(to_vec3(eye - base)),
                                         .gravity     = {0, -55, -140},
                                         .life_jitter = 0.35f,
                                         .start_out   = 8.0f,
                                         .spin        = 3,
                                         .variants    = 3},
                              .meshes = {.looks = {embroidered_, spark_, spark_}, .count = 3}};
    particles_.burst(tear, mix64(std::bit_cast<u64>(broke)), static_cast<f32>(time - broke),
                     [&](ModelRef mesh, const anim::Spark& spark) {
                         const bool gold = mesh.mesh == spark_.mesh;
                         add_unshadowed(mesh, relative_to(base, eye) + spark.offset, spark.spin,
                                        spark.size * (gold ? 1.35f : 0.53f), gold ? 2.1f : 1.0f);
                     });
}

void SceneView::add_carpet(const CarpetRide& ride, Vec3d base, Seconds time, Vec3d eye) noexcept {
    if (ride.size < 0.01f) {
        tassels_.clear();
        add_carpet_tear(base, time, eye);
        return;
    }
    // The flying wing covers the deck all the way to its exhausts. Leave
    // three metres of fabric behind aft-facing nozzles, without moving
    // the front edge past the nose wheel.
    f32 offset = 0.0f;
    for (const Vec3 nozzle : plane_shown_.nozzle_points()) {
        offset = std::fmin(offset, nozzle.z + kHalfLength - 3.0f);
    }
    base              = base + (ride.craft * Vec3{0, 0, std::fmax(offset, -5.0f)});
    const f32  t      = static_cast<f32>(time);
    const f32  fold   = lerp(-kHalfLength, kHalfLength + 4, ride.unfurled);
    const auto point  = [&](Vec3 local) { return base + (ride.cloth * (local * ride.size)); };
    const auto centre = [&](f32 z) { return spine(z, fold, t, ride.bend); };
    Vec3       back   = centre(-kHalfLength);
    for (int i = 0; i < 16; ++i) {
        const f32 z = -kHalfLength + static_cast<f32>(i) * 2.0f;
        if (z > fold + 10) {
            break; // only the outer wrap of the roll can be seen
        }
        const Vec3 front = centre(z + 2);
        const Vec3 along = front - back;
        const auto angle = std::atan2(along.y, along.z);
        const bool mark  = i == 2 || i == 4 || i == 10 || i == 12;
        add_unshadowed(mark ? embroidered_ : cloth_, relative_to(point((back + front) * 0.5f), eye),
                       ride.cloth * Quat::from_axis_angle(kRight, -angle), ride.size,
                       length(along) * 0.5f);
        back = front;
    }

    // Fringes and four knotted tassels. The trailing pair leave a fine
    // golden wake along their actual path, even through lane changes.
    const auto fringe = [&](f32 end) {
        std::array<Vec3d, 2> tips{};
        const Vec3           anchor = centre(end * kHalfLength);
        for (int i = -10; i <= 10; ++i) {
            const f32  x       = static_cast<f32>(i) * 0.83f;
            const bool knot    = std::abs(i) == 10;
            const f32  flutter = std::sin(14 * t + x * 0.68f);
            const Vec3 start   = anchor + Vec3{x, edge_height(x), 0};
            const Vec3 tip     = start + Vec3{x * 0.055f, -0.3f + 0.28f * flutter, end * 1.65f};
            add_streak(spark_, point(start), point(tip), ride.size * (knot ? 0.88f : 0.49f), eye);
            if (!knot) {
                continue;
            }
            add_particle(spark_, point(tip), ride.cloth, eye, ride.size * 1.35f);
            const Vec3 strand = tip + Vec3{x * 0.12f, -0.67f + 0.48f * flutter, -1.7f};
            add_streak(spark_, point(tip), point(strand), ride.size * 0.82f, eye);
            tips.at(i < 0 ? 0 : 1) = point(strand);
        }
        return tips;
    };
    const auto tips = fringe(-1.0f);
    if (fold >= kHalfLength) {
        fringe(1.0f);
    }
    tassels_.update(time, tips.front(), tips.back(), ride.size);
    tassels_.draw(time, tips.front(), tips.back(), [&](Vec3d from, Vec3d to, f32 thickness) {
        add_streak(spark_, from, to, thickness, eye);
    });
}

} // namespace g2t::view
