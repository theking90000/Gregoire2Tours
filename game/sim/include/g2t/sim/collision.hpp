#pragma once

#include <g2t/core/asset_id.hpp>
#include <g2t/core/math/box.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/lanes.hpp>

#include <array>
#include <compare>
#include <optional>
#include <span>
#include <string_view>

namespace g2t::sim {

// Collisions (C06): what the plane can run into, and what happens when it
// does. The design is in docs/chantiers/C06-collisions.md, « Conception ».
//
// The simulation keeps no obstacle: the world provides the ones near the
// plane at each step (Obstacles, like Ground for the surface), each made
// of boxes from the shape table (filled from the catalog at startup).

// ---------------------------------------------------------------- shapes

// A model's collision boxes in the shape table.
using ShapeId = u16;

inline constexpr usize kMaxShapes        = 144;
inline constexpr usize kMaxShapeBoxes    = 512;
inline constexpr usize kMaxBoxesPerShape = 8; // assets::kMaxCollisionBoxes

// The collision boxes of every model and variant that can be run into,
// in each model's own coordinates (base centred at the origin, front
// towards +z). Filled once at startup (by app, from the catalog: sim never
// sees assets); fixed capacity, lookups never allocate.
//
//     sim::ShapeTable shapes;
//     shapes.add(asset_id("obstacle.crane"), 0, crane_boxes);
//     const auto crane = shapes.find(asset_id("obstacle.crane"));
class ShapeTable {
public:
    // Adds `boxes` (1 to kMaxBoxesPerShape) as variant `variant` of
    // `model`; variants are added in order, 0 first. Nullopt when full.
    std::optional<ShapeId> add(AssetId model, u32 variant, std::span<const Box> boxes) noexcept;

    // The shape of a model's variant, wrapped to its variant count (as the
    // view wraps the models it draws). Nullopt for an unknown model.
    [[nodiscard]] std::optional<ShapeId> find(AssetId model, u32 variant = 0) const noexcept;

    [[nodiscard]] std::span<const Box> boxes(ShapeId shape) const noexcept;
    // All of a shape's boxes: the quick rejection test.
    [[nodiscard]] const Box& bounds(ShapeId shape) const noexcept;
    [[nodiscard]] usize      size() const noexcept { return shape_count_; }

private:
    struct Shape {
        AssetId model;
        u32     variant = 0;
        u16     first   = 0; // in boxes_
        u16     count   = 0;
        Box     bounds;
    };

    std::array<Shape, kMaxShapes>   shapes_{};
    std::array<Box, kMaxShapeBoxes> boxes_{};
    usize                           shape_count_ = 0;
    usize                           box_count_   = 0;
};

// ---------------------------------------------------------------- obstacles

// An obstacle's identity, stable while it exists: a contact follows it
// from step to step. Zero is "none".
struct ObstacleId {
    u32 value = 0;

    [[nodiscard]] constexpr bool is_valid() const noexcept { return value != 0; }

    friend constexpr auto operator<=>(const ObstacleId&, const ObstacleId&) noexcept = default;
};

// Quarter turns about +y (Box's quarter_turned): the only rotations an
// obstacle may have, so that its boxes stay axis-aligned.
enum class QuarterTurn : u8 { None, Quarter, Half, ThreeQuarters };

// The quarter turn nearest to `yaw` (radians about +y).
[[nodiscard]] QuarterTurn quarter_turn(f32 yaw) noexcept;

// An obstacle placed in the world.
struct Obstacle {
    ObstacleId  id;
    ShapeId     shape = 0;
    Vec3d       position; // its base in the world at `epoch` (f64: far from the origin)
    QuarterTurn turn = QuarterTurn::None;
    Vec3        velocity{};  // m/s; zero for a fixed obstacle (moving ones: C08)
    Seconds     epoch = 0.0; // when it is at `position`
    u8          lanes = 0;   // the lanes it covers, a bit per lane (lane_mask)

    // Where it is at `time`: computed, never accumulated step by step.
    [[nodiscard]] Vec3d position_at(Seconds time) const noexcept {
        return position + to_vec3d(velocity) * (time - epoch);
    }
};

// The lanes the x range [min_x, max_x] covers, bit `lane` for each.
[[nodiscard]] u8 lane_mask(f32 min_x, f32 max_x, const Lanes& lanes = kLanes) noexcept;

// The world's obstacles, as the simulation asks for them at each step: the
// ones near the plane only, the world knowing how to find them fast (it
// keeps them along z, by blocks). Must be deterministic.
//
//     class Street final : public sim::Obstacles {
//         usize gather(f64 from, f64 to, Seconds time,
//                      std::span<sim::Obstacle> out) const noexcept override { ... }
//     };
class Obstacles {
public:
    // Fills `out` with the obstacles whose boxes may reach z from `from` to
    // `to` (metres) at `time`, in increasing id order, and returns how
    // many (at most out.size()). Never allocates.
    [[nodiscard]] virtual usize gather(f64 from, f64 to, Seconds time,
                                       std::span<Obstacle> out) const noexcept = 0;

protected:
    Obstacles()                            = default;
    Obstacles(const Obstacles&)            = default;
    Obstacles(Obstacles&&)                 = default;
    Obstacles& operator=(const Obstacles&) = default;
    Obstacles& operator=(Obstacles&&)      = default;
    ~Obstacles()                           = default; // never owned through an Obstacles
};

// Nothing to run into.
class NoObstacles final : public Obstacles {
public:
    [[nodiscard]] usize gather(f64 /*from*/, f64 /*to*/, Seconds /*time*/,
                               std::span<Obstacle> /*out*/) const noexcept override {
        return 0;
    }
};

inline constexpr NoObstacles kNoObstacles{};

// Near the plane at once: a handful with one obstacle every 150 m.
inline constexpr usize kMaxNearObstacles = 32;
// The fastest an obstacle may move: how far the search looks ahead for it.
inline constexpr f32 kMaxObstacleSpeed = 300.0f; // m/s

// ---------------------------------------------------------------- contacts

// Everything that shapes the collisions, in data (to tune live: C19).
struct CollisionSettings {
    // The plane's box around its centre (Flight::x, y): forgiving (decision
    // 2), the fuselage and the engines, not the wing tips (~40 % of a
    // lane). The catalog's (plane.airliner in tools/assets/models.mjs),
    // centred, which app passes on; this copy is for the tests.
    Box plane_box{.min = {-9.0f, -6.55f, -20.0f}, .max = {9.0f, -0.65f, 23.0f}};
    // Two faces entered within this much of the motion: a corner, which
    // counts as the kinder face (side, then front, then top or bottom).
    f32 corner_margin = 0.5f; // metres
    // A roof (or ramp) in the next lane this little above the plane's
    // belly is landed on from the side; higher, its flank is hit.
    f32 step_tolerance = 1.0f; // metres
};

// What the plane touched.
enum class ContactSource : u8 {
    Obstacle, // an obstacle's box
    Roof,     // the flank or the front of a raised surface (Ground)
    Wall,     // the grid's wall (Flight::edge_bumps)
};

// Which face it touched, seen from the obstacle (decision 3).
enum class Face : u8 {
    Front,  // ran into it: a crash, after the grace time (rules)
    Side,   // from the side, changing lanes: a bump
    Top,    // fell onto it: lands on what stands on the ground, a bump otherwise
    Bottom, // jumped into it from below: a bump
    Back,   // caught up from behind by a faster obstacle: a bump
};

// A contact during a step.
struct Contact {
    ContactSource source = ContactSource::Obstacle;
    Face          face   = Face::Front;
    ObstacleId    obstacle;       // when source is Obstacle
    i32           lane = -1;      // when source is Roof: the raised lane
    Vec3          normal{};       // of the face, out of what was touched
    f64           distance = 0.0; // where the plane touched it, along z
    // A top the plane now rides on (C06, decision 21): no bump.
    bool landed = false;
};

inline constexpr usize kMaxContactsPerStep = 4;

// The contacts of one step, in the order they happened.
struct Contacts {
    std::array<Contact, kMaxContactsPerStep> items{};
    u8                                       count = 0;

    void add(const Contact& contact) noexcept {
        if (count < items.size()) {
            items.at(count++) = contact;
        }
    }
    [[nodiscard]] std::span<const Contact> view() const noexcept { return {items.data(), count}; }
    [[nodiscard]] bool                     empty() const noexcept { return count == 0; }
};

[[nodiscard]] std::string_view name(ContactSource source) noexcept;
[[nodiscard]] std::string_view name(Face face) noexcept;

} // namespace g2t::sim
