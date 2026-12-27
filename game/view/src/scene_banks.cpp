#include <g2t/view/scene_view.hpp>

#include <cmath>
#include <limits>
#include <span>

namespace g2t::view {

namespace {

constexpr AssetId kSea      = asset_id("coast.water");
constexpr AssetId kQuay     = asset_id("port.quay");
constexpr AssetId kMeadow   = asset_id("farm.meadow");
constexpr AssetId kWash     = asset_id("canyon.wash");
constexpr AssetId kMons     = asset_id("mons.street");
constexpr AssetId kBrussels = asset_id("bruxelles.street");

[[nodiscard]] AssetId ground(const world::BiomeScene& scene) noexcept {
    return scene.layers.empty() ? AssetId{} : scene.layers.front().model;
}

// End each straight on one of its own tile edges. A wide tile stays
// rigid, even when the two streets have different headings.
[[nodiscard]] f64 shore(const world::BiomeScene& scene, f64 start, f64 z) noexcept {
    if (scene.layers.empty()) {
        return z;
    }
    const auto& layer  = scene.layers.front();
    const f64   origin = start + layer.phase - 0.5 * layer.spacing;
    return origin + layer.spacing * std::round((z - origin) / layer.spacing);
}

// A skyline already in sight needs no second copy of its landmark.
template <typename Visit>
void city_edge(const world::BiomeScene& scene, f64 start, f64 edge, f64 side, bool entering,
               const Visit& emit) {
    const auto marker =
        ground(scene) == kMons ? asset_id("mons.belfry") : asset_id("bruxelles.atomium");
    for (const auto& layer : scene.layers) {
        if (layer.model != marker) {
            continue;
        }
        const f64 delta = (start + layer.phase - edge) * (entering ? 1 : -1);
        if (delta - layer.spacing * std::floor(delta / layer.spacing) > 970.0) {
            if (entering) {
                emit({.model    = marker,
                      .position = {-side * 205, 0, edge + 111},
                      .turn     = sim::QuarterTurn::ThreeQuarters});
            } else if (ground(scene) == kMons) {
                emit({.model    = marker,
                      .position = {-144, 0, edge - 63},
                      .turn     = sim::QuarterTurn::Quarter});
            }
        }
    }
    // Step down in front of the upper road. Only the roofs are seen
    // under the aircraft; the street well below runs across the flight.
    for (int i = -7; i <= 7; ++i) {
        const f64 height = -11.0 - 11.0 * std::abs((i * 3 + 1) % 5);
        emit({.model    = asset_id("city.block"),
              .variant  = static_cast<u32>(std::abs(i) % 3),
              .position = {i * 62.0, height,
                           edge + (entering ? -1 : 1) * (32 + 11 * std::abs(i % 3))},
              .scale    = 1.36f});
    }
}

template <typename Visit>
void dress_edge(const world::BiomeScene& scene, f64 start, f64 edge, f64 side, bool entering,
                const Visit& emit) {
    for (auto piece : scene.crossing) {
        piece.position.z = edge + (entering ? 1 : -1) * piece.position.z;
        emit(piece);
    }
    const AssetId tile = ground(scene);
    if (tile == kMeadow) {
        // Turn the field terraces downhill towards the bay. Their high
        // ends tuck under the runway and the low ends enter the water.
        for (int i = -4; i <= 4; ++i) {
            emit({.model    = asset_id("farm.hills"),
                  .variant  = std::abs(i) > 1 ? 3u : 0u,
                  .position = {240.0 * i, -88.2, edge + (entering ? -216 : 216)},
                  .turn = entering ? sim::QuarterTurn::ThreeQuarters : sim::QuarterTurn::Quarter});
        }
    }
    if (scene.edge && tile != kSea) {
        const auto& wall = *scene.edge;
        for (u32 i = 0; i < wall.count; ++i) {
            emit({.model    = wall.model,
                  .position = {wall.x + static_cast<f64>(i) * wall.spacing, wall.y, edge},
                  .turn     = entering ? sim::QuarterTurn::None : sim::QuarterTurn::Half});
        }
    }
    if (tile == kMons || tile == kBrussels) {
        city_edge(scene, start, edge, side, entering, emit);
    }
}

// One shared crossing space. Its floor is below both playable banks and
// its ornaments stand outside all three lanes. Positions are local to
// the middle of the bend, with positive x on the inside of the turn.
struct Channel {
    AssetId from;
    AssetId to;

    [[nodiscard]] bool has(AssetId id) const noexcept { return from == id || to == id; }

    // The foamy band follows the normal of the land bank. In the
    // harbour the water meets the field below the top of its slope.
    [[nodiscard]] gfx::SurfaceBand beach(const CrossingPath& path, f64 a, f64 b, Vec3d eye,
                                         std::span<const bool> meshes) const {
        if (!has(kSea) && !has(kQuay)) {
            return {};
        }
        const bool entering = from == kSea || from == kQuay;
        const auto land     = entering ? to : from;
        if (land != kMeadow && land != kWash) {
            return {};
        }
        const auto& frame  = entering ? path.arrival() : path.departure();
        const f64   offset = land == kMeadow && has(kQuay) ? 83 : 0;
        const f64   edge   = entering ? b - offset : a + offset;
        return {.meshes = meshes,
                .centre = relative_to(frame.place({0, 0, edge}), eye),
                .reach  = 60.0f,
                .color  = gfx::srgb(0xE2C18D),
                .fringe = entering ? -0.67f : 0.67f,
                .normal = {std::sin(frame.yaw), std::cos(frame.yaw)}};
    }

    template <typename Put>
    void bay(const Put& put) const {
        const auto water = has(kSea) ? kSea : asset_id("port.sea");
        for (int i = -1; i <= 1; ++i) {
            for (int j = -1; j <= 1; ++j) {
                put(water, {i * 1152.0, has(kQuay) ? -13.1 : -3.75, j * 720.0}, 2.4f, 2.5f);
            }
        }
        if (has(kQuay) && to != kMeadow) {
            put(asset_id("port.cargo"), {278, -11.8, 24}, 1.0f, 1.0f, 0, -0.46f);
            put(asset_id("port.crane"), {-314, -12, 8}, 1.14f, 1, 0, -.32f);
            put(asset_id("port.cargo"), {-234, -11.8, 8}, 0.81f, 1.0f, 1, 0.5f * kPi);
        }
        if (has(kSea)) {
            put(asset_id("coast.cliff"), {454, -28, 72}, 1.26f, 1.4f);
            put(asset_id("coast.cliff"), {-442, -26, -56}, 1.6f, 1.25f);
            put(asset_id("coast.village"), {406, -7, 120}, 0.9f);
        }
    }

    template <typename Put>
    void town(const Put& put) const {
        for (int i = -2; i <= 2; ++i) {
            for (const int j : {-1, 1}) {
                put(asset_id("city.district"), {i * 480.0, -141, j * 480.0}, 1.0f, 2.0f, 0,
                    j > 0 ? 0.0f : kPi);
            }
        }
        for (int i = -4; i <= 4; ++i) {
            put(has(kMons) ? kMons : kBrussels, {i * 240.0, -139, 0}, 1.0f, 1.0f, 0, 0.5f * kPi);
        }
        if (has(kMons) && has(kBrussels)) {
            return;
        }
        for (int i = -1; i <= 1; ++i) {
            for (const int j : {-1, 1}) {
                put(asset_id("city.block"),
                    {j * (252.0 + 27.0 * i), 54.0 + 25.0 * (i * j), i * 94.0},
                    1.18f + 0.12f * static_cast<f32>(i * j), 1.3f);
            }
        }
    }

    template <typename Put>
    void compose(const Put& put) const {
        if (has(kSea) || has(kQuay)) {
            bay(put);
        } else if (has(kMons) || has(kBrussels)) {
            town(put);
        } else if (has(kMeadow)) {
            // Mirror the slopes at the valley floor. At the outer seam
            // the ridge starts at exactly the height of the last field.
            for (const int s : {-1, 1}) {
                const f32 yaw = s == 1 ? 0.f : kPi;
                for (int row = -1; row <= 1; ++row) {
                    put(asset_id("farm.hills"), {s * 240.0, -98, row * 480.0}, 1, 2,
                        static_cast<u32>(row + 1), yaw);
                    put(asset_id("farm.ridge"), {s * 720.0, -98, row * 480.0}, 1, 2, 0, yaw);
                }
            }
        } else {
            for (int i = -2; i <= 2; ++i) {
                put(asset_id("canyon.apron"), {i * 480.0, -164, 0}, 1.f, 6.f);
            }
        }
        if (has(kMeadow) && from != kQuay) {
            put(asset_id("farm.balloon"), {271, 105, 4}, 1.2f);
            put(asset_id("farm.balloon"), {-321, 76, 45}, 0.86f, 1.0f, 1);
        }
        if (has(kWash) && to != kSea) {
            // The mesa bases sit below the water or valley. Keep extra
            // room inside the curve where the two straights converge.
            constexpr AssetId kMesa = asset_id("canyon.wall");
            put(kMesa, {-314, -151, -136}, 1.82f, 1.06f, 1, .34f);
            put(kMesa, {-330, -133, 24}, 1.62f, 1.24f, 4, -.31f);
            put(kMesa, {-218, -76, 8}, .89f, 1.13f, 0);
            put(kMesa, {438, -138, 56}, 1.65f, 1.28f, 1, 2.78f);
            put(kMesa, {310, -81, 24}, .98f, 1.5f, 3, 2.45f);
        }
    }
};

} // namespace

void SceneView::add_banks(const world::World& world, f64 from, f64 to, Vec3d eye) noexcept {
    const auto& block  = *path_.passage();
    const auto& biomes = world.settings().biomes;
    const auto& before = biomes.at(block.biome).scene;
    const auto& after  = biomes.at(block.next_biome).scene;
    const f64   span   = block.end - block.start;
    // Keep the banks near the straight ends. At high speed the
    // crossing is longer and the centre of the bend is farther inland.
    const f64     a    = shore(before, world.start_distance(), block.start + 0.15 * span);
    const f64     b    = shore(after, world.start_distance(), block.start + 0.72 * span);
    const f64     side = path_.side();
    const Channel channel{ground(before), ground(after)};
    const auto draw_bank = [&](const world::BiomeScene& scene, const CourseFrame& frame, f64 edge,
                               bool entering) {
        constexpr f64 kFar = std::numeric_limits<f64>::infinity();
        auto          emit = [&](world::DecorPiece piece) {
            if (piece.model == asset_id("farm.turbine") &&
                std::abs(piece.position.z - edge) < 215) {
                piece.position.x += std::copysign(86.0, piece.position.x);
            }
            add_scenery(piece, scene, frame, eye);
        };
        // At the apex the old shore is still to the side of the camera.
        world::for_each_landscape(
            world, scene, decor_, entering ? edge : -kFar, entering ? kFar : edge, from - 560.0, to,
            [&](const world::DecorPiece& piece, const world::BiomeScene&) { emit(piece); });
        dress_edge(scene, world.start_distance(), edge, side, entering, emit);
    };
    draw_bank(before, path_.departure(), a, false);
    draw_bank(after, path_.arrival(), b, true);
    frame_.surface = channel.beach(path_, a, b, eye, ground_);
    add_interlude(biomes.at(block.biome).segments, biomes.at(block.next_biome).segments, b, eye);

    const f64  middle = block.start + .42 * span;
    const auto mid    = path_.at(middle);
    channel.compose(
        [&](AssetId id, Vec3d point, f32 size = 1, f32 stretch = 1, u32 variant = 0, f32 yaw = 0) {
            const ModelRef model = models_.find(id, variant);
            if (model.mesh == gfx::kNoMesh) {
                return;
            }
            if (id == asset_id("city.block")) {
                point.y -= meshes_.info(model.mesh).bounds.max.y * size;
            }
            if (id == kSea || id == asset_id("port.sea")) {
                ground_.at(model.mesh) = true;
            }
            if (id != asset_id("farm.hills") && id != asset_id("farm.ridge")) {
                point.x *= side;
            }
            point.z += middle;
            add(model, mid.place(point),
                mid.turn() * Quat::from_axis_angle(kUp, static_cast<f32>(side) * yaw), eye, stretch,
                false, size);
        });
}

} // namespace g2t::view
