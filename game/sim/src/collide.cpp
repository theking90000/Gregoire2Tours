#include "collide.hpp"

#include <g2t/core/assert.hpp>
#include <g2t/core/math/sweep.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace g2t::sim {

namespace {

// Boxes tested in one step: the near obstacles' (8 at most each) and the
// raised surfaces of the lanes the plane crosses.
constexpr usize kMaxColliders = 96;
// A raised surface becomes a box reaching this far ahead and down.
constexpr f32 kRoofReach = 2000.0f;
// How far ahead a held plane feels for what holds it.
constexpr f32 kProbe = 0.05f;
// A plane stopped by a face stops this short of it: touching, not inside.
constexpr f64 kSkin = 0.001;
// Halving the gap to a roof's front edge this many times: to a few
// millimetres over a step.
constexpr u32 kEdgeSearch = 12;

// A box the plane may run into during the step.
struct Collider {
    Box           box{};    // at the step's start, relative to the plane's centre then
    Vec3          motion{}; // its own during the step
    ContactSource source = ContactSource::Obstacle;
    ObstacleId    id;
    i32           lane = -1;
};

struct Colliders {
    std::array<Collider, kMaxColliders> items{};
    usize                               count = 0;

    void add(const Collider& collider) noexcept {
        if (count < items.size()) {
            items.at(count++) = collider;
        }
    }
    [[nodiscard]] std::span<const Collider> view() const noexcept { return {items.data(), count}; }
};

[[nodiscard]] bool same_thing(const Collider& collider, const Contact& contact) noexcept {
    if (collider.source != contact.source) {
        return false;
    }
    return collider.source == ContactSource::Obstacle ? collider.id == contact.obstacle
                                                      : collider.lane == contact.lane;
}

[[nodiscard]] bool contains(std::span<const ObstacleId> ids, ObstacleId id) noexcept {
    return id.is_valid() && std::ranges::find(ids, id) != ids.end();
}

void insert(std::array<ObstacleId, 4>& ids, ObstacleId id) noexcept {
    if (contains(ids, id)) {
        return;
    }
    for (ObstacleId& slot : ids) {
        if (!slot.is_valid()) {
            slot = id;
            return;
        }
    }
}

[[nodiscard]] Face face_of(Vec3 normal) noexcept {
    if (normal.x != 0.0f) {
        return Face::Side;
    }
    if (normal.z != 0.0f) {
        return normal.z < 0.0f ? Face::Front : Face::Back;
    }
    return normal.y > 0.0f ? Face::Top : Face::Bottom;
}

// A corner (two faces entered within corner_margin of the motion) counts as
// the kinder face: the side (a bump), then the front (a crash with a grace
// time, which a jump still going up can clear), then top or bottom.
[[nodiscard]] Vec3 kinder_normal(const SweepHit& hit, Vec3 motion, f32 corner_margin) noexcept {
    if (hit.started_inside) {
        return hit.normal;
    }
    const f32 length = std::sqrt(dot(motion, motion));
    if (length <= 0.0f) {
        return hit.normal;
    }
    const f32 window = corner_margin / length;
    for (const usize a : {usize{0}, usize{2}, usize{1}}) { // side, front, top or bottom
        const f32 entry = component(hit.entry, a);
        if (std::isfinite(entry) && entry >= hit.time - window && component(motion, a) != 0.0f) {
            return along_axis(a, component(motion, a) > 0.0f ? -1.0f : 1.0f);
        }
    }
    return hit.normal;
}

// The raised surfaces (Ground) of the lanes the plane's move crosses, as
// boxes: a roof or a ramp higher than the plane's belly (give or take
// step_tolerance) is solid, its flank a bump, its front a crash. Lower,
// the plane rides onto it (C05).
void add_raised_surfaces(Colliders& colliders, const Flight& before, const Flight& after,
                         Vec3d origin, u8 crossed, const Ground& ground,
                         const CollisionSettings& settings, const Lanes& lanes) noexcept {
    const Box& plane = settings.plane_box;
    const f32  belly = std::min(before.y, after.y) + plane.min.y + settings.step_tolerance;
    const f64  back  = before.distance + static_cast<f64>(plane.min.z);
    const f64  front = after.distance + static_cast<f64>(plane.max.z);
    const f32  half  = 0.5f * lanes.lane_spacing;
    for (i32 lane = 0; lane < kLaneCount; ++lane) {
        if ((crossed & (1u << static_cast<u32>(lane))) == 0) {
            continue;
        }
        const auto raised = [&](f64 z) { return ground.surface(lane, z) > belly; };
        f64        edge   = back - 1.0;
        if (!raised(back)) {
            if (!raised(front)) {
                continue;
            }
            // Its front edge is in reach: found by halving.
            f64 low  = back;
            f64 high = front;
            for (u32 i = 0; i < kEdgeSearch; ++i) {
                const f64 middle              = 0.5 * (low + high);
                (raised(middle) ? high : low) = middle;
            }
            edge = high;
        }
        const f32 height =
            std::max(ground.surface(lane, std::max(edge, back)), ground.surface(lane, front));
        const auto x = static_cast<f32>(static_cast<f64>(lane_x(lane, lanes)) - origin.x);
        const Vec3 low{x - half, -kRoofReach, static_cast<f32>(edge - origin.z)};
        const auto top = static_cast<f32>(static_cast<f64>(height) - origin.y);
        const auto far = static_cast<f32>(front - origin.z) + kRoofReach;
        const Vec3 high{x + half, top, far};
        colliders.add({
            .box    = {.min = low, .max = high},
            .motion = {},
            .source = ContactSource::Roof,
            .id     = {},
            .lane   = lane,
        });
    }
}

// How far the plane moved from `before` to `after`.
[[nodiscard]] Vec3 moved(const Flight& before, const Flight& after) noexcept {
    const auto along = static_cast<f32>(after.distance - before.distance);
    return {after.x - before.x, after.y - before.y, along};
}

// The step's move, seen from where the plane was at its start.
struct Move {
    Vec3d   origin; // the plane's centre at the step's start
    Vec3    delta;  // its move during the step
    Seconds start = 0.0;
    Seconds dt    = 0.0;
};

// Broad phase (§1): the world's obstacles near the plane, as boxes.
usize add_obstacles(Colliders& colliders, std::span<Obstacle> near, const State& state,
                    const Move& move, u8 crossed, const Environment& environment,
                    const CollisionSettings& settings, f64 end_distance) noexcept {
    const Box&  plane = settings.plane_box;
    const f64   reach = (static_cast<f64>(kMaxObstacleSpeed) * move.dt) + 1.0;
    const usize count = environment.obstacles->gather(
        move.origin.z + static_cast<f64>(plane.min.z) - reach,
        end_distance + static_cast<f64>(plane.max.z) + reach, move.start, near);
    for (const Obstacle& obstacle : near.first(count)) {
        const bool moving = obstacle.velocity != Vec3{};
        if (contains(state.ghosts, obstacle.id) || (!moving && (obstacle.lanes & crossed) == 0)) {
            continue;
        }
        G2T_ASSERT(environment.shapes != nullptr, "obstacles need their shape table");
        const Vec3 at     = relative_to(obstacle.position_at(move.start), move.origin);
        const Vec3 motion = obstacle.velocity * static_cast<f32>(move.dt);
        const auto turns  = static_cast<u32>(obstacle.turn);
        for (const Box& box : environment.shapes->boxes(obstacle.shape)) {
            colliders.add({
                .box    = translated(quarter_turned(box, turns), at),
                .motion = motion,
                .source = ContactSource::Obstacle,
                .id     = obstacle.id,
                .lane   = -1,
            });
        }
    }
    return count;
}

// The first contact of the step, and the box it was with.
struct FirstHit {
    const Collider* collider = nullptr;
    SweepHit        hit{.time = std::numeric_limits<f32>::infinity()};
    Vec3            normal{}; // the face that counts (corners: the kinder one)
};

// Narrow phase (§3): the earliest contact of the step.
[[nodiscard]] FirstHit first_hit(const Colliders& colliders, const State& state, bool held,
                                 Vec3 move, const CollisionSettings& settings) noexcept {
    FirstHit first;
    for (const Collider& collider : colliders.view()) {
        if (held && same_thing(collider, state.blocker)) {
            continue; // what holds the plane is felt apart (let_go)
        }
        const Vec3 relative = move - collider.motion;
        const auto hit      = sweep(settings.plane_box, relative, collider.box);
        if (!hit || !(hit->time < first.hit.time)) {
            continue;
        }
        if (hit->started_inside &&
            (collider.source != ContactSource::Obstacle || contains(state.touching, collider.id))) {
            continue; // already reported, or riding up a surface (C05)
        }
        const Vec3 normal = kinder_normal(*hit, relative, settings.corner_margin);
        const Face face   = face_of(normal);
        if (collider.source == ContactSource::Roof && face != Face::Side && face != Face::Front) {
            continue; // landing on a roof is the ground's business
        }
        first = {.collider = &collider, .hit = *hit, .normal = normal};
    }
    return first;
}

// The physical answer to a contact (§4): a bump, or held against the face.
void answer(State& state, const FirstHit& first, const Flight& before, Vec3 move,
            const FlightSettings& flight_settings) noexcept {
    Flight&       flight = state.flight;
    const f32     t      = first.hit.started_inside ? 0.0f : first.hit.time;
    const Contact contact{
        .source   = first.collider->source,
        .face     = face_of(first.normal),
        .obstacle = first.collider->id,
        .lane     = first.collider->lane,
        .normal   = first.normal,
        .distance = before.distance + static_cast<f64>(move.z * t),
    };
    state.contacts.add(contact);
    switch (contact.face) {
    case Face::Side:
    case Face::Back: {
        f32 away = first.normal.x;
        if (away == 0.0f) { // from behind: away from its centre
            const Box& box = first.collider->box;
            away           = box.min.x + box.max.x > 0.0f ? -1.0f : 1.0f;
        }
        flight.bump_side(before.x + (move.x * t), away, flight_settings);
        break;
    }
    case Face::Front:
    case Face::Top:
    case Face::Bottom:
        flight.held      = true;
        flight.distance  = std::max(before.distance, contact.distance - kSkin);
        state.blocker    = contact;
        state.held_since = state.tick;
        break;
    }
}

// A held plane is let go once it is clear of what held it (§4, §8).
void let_go_if_clear(State& state, const Colliders& colliders, Vec3 move,
                     const CollisionSettings& settings) noexcept {
    const Box probe = translated(settings.plane_box, {move.x, move.y, kProbe});
    for (const Collider& collider : colliders.view()) {
        if (same_thing(collider, state.blocker) &&
            overlaps(probe, translated(collider.box, collider.motion))) {
            return;
        }
    }
    state.flight.held = false;
    state.blocker     = {};
}

// What the plane overlaps now is not reported again; ghosts left behind
// are forgotten.
void remember(State& state, const Colliders& colliders, std::span<const Obstacle> gathered,
              Vec3 moved, const CollisionSettings& settings) noexcept {
    const Box plane = translated(settings.plane_box, moved);
    state.touching  = {};
    for (const Collider& collider : colliders.view()) {
        if (collider.source == ContactSource::Obstacle &&
            overlaps(plane, translated(collider.box, collider.motion))) {
            insert(state.touching, collider.id);
        }
    }
    for (ObstacleId& ghost : state.ghosts) {
        if (ghost.is_valid() &&
            std::ranges::none_of(gathered, [&](const Obstacle& o) { return o.id == ghost; })) {
            ghost = {};
        }
    }
}

} // namespace

void collide(State& state, const Flight& before, Seconds start_time, Seconds dt,
             const Environment& environment, const CollisionSettings& settings,
             const FlightSettings& flight_settings) noexcept {
    const Flight& flight = state.flight;
    const Box&    plane  = settings.plane_box;

    // Everything relative to the plane's centre at the step's start: small
    // numbers, f32-precise however far the plane has flown (§6).
    const Move move{
        .origin = before.position(),
        .delta  = moved(before, flight),
        .start  = start_time,
        .dt     = dt,
    };
    const u8 crossed =
        lane_mask(before.x + std::min(0.0f, move.delta.x) + plane.min.x,
                  before.x + std::max(0.0f, move.delta.x) + plane.max.x, flight_settings.lanes);

    Colliders                               colliders;
    std::array<Obstacle, kMaxNearObstacles> near{};
    const usize gathered = add_obstacles(colliders, near, state, move, crossed, environment,
                                         settings, flight.distance);
    add_raised_surfaces(colliders, before, flight, move.origin, crossed, *environment.ground,
                        settings, flight_settings.lanes);

    const bool     was_held = flight.held;
    const FirstHit first    = first_hit(colliders, state, was_held, move.delta, settings);
    if (first.collider != nullptr) {
        answer(state, first, before, move.delta, flight_settings);
    }
    if (was_held && flight.held) {
        let_go_if_clear(state, colliders, move.delta, settings);
    }
    remember(state, colliders, std::span<const Obstacle>{near}.first(gathered),
             moved(before, flight), settings);
}

} // namespace g2t::sim
