#include <g2t/core/fixed_step.hpp>
#include <g2t/core/math/box.hpp>
#include <g2t/core/random.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/world/feasibility.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <limits>

namespace g2t::world {

namespace {

constexpr u32 kNone = std::numeric_limits<u32>::max();

// The commands of a move, given at once.
struct Commands {
    std::array<sim::Command, 2> list{};
    u8                          count = 0;
};

[[nodiscard]] constexpr Commands commands(Move move) noexcept {
    using sim::Command;
    switch (move) {
    case Move::Left: return {{Command::Left}, 1};
    case Move::Right: return {{Command::Right}, 1};
    case Move::TwoLeft: return {{Command::Left, Command::Left}, 2};
    case Move::TwoRight: return {{Command::Right, Command::Right}, 2};
    case Move::Jump: return {{Command::Up}, 1};
    case Move::Duck: return {{Command::Down}, 1};
    case Move::JumpLeft: return {{Command::Up, Command::Left}, 2};
    case Move::JumpRight: return {{Command::Up, Command::Right}, 2};
    case Move::DuckLeft: return {{Command::Down, Command::Left}, 2};
    case Move::DuckRight: return {{Command::Down, Command::Right}, 2};
    }
    return {};
}

// A decision in the search's log: its move, and the one before it.
struct Node {
    u32      parent = kNone;
    Decision decision;
};

// A plane the search keeps: where it is, the last decision that led there,
// when it may decide again.
struct State {
    sim::Flight flight;
    u32         node       = kNone;
    u32         ready      = 0; // the first step it may decide on
    u64         key        = 0; // alike states share it
    u64         route      = 0; // the lanes it went through each row in
    u32         roof_steps = 0;
    u32         decisions  = 0; // taken so far
    // A decision taken this step, logged if the state is kept.
    bool     decided = false;
    Decision decision;
};

// What a dropped state ran into, by the lane it was in.
struct Hit {
    bool            any = false;
    sim::ObstacleId obstacle; // or a roof's front or flank
    bool            roof = false;
};

// The world near the plane at one step (the same distance for every state:
// none is ever held or slowed down).
struct Near {
    std::array<Box, sim::kMaxNearObstacles * sim::kMaxBoxesPerShape>             boxes{};
    std::array<sim::ObstacleId, sim::kMaxNearObstacles * sim::kMaxBoxesPerShape> ids{};
    usize                                                                        count = 0;
    std::array<f32, sim::kLaneCount> highest{}; // the highest surface along the plane
};

// Alike: the same lane, phase and motion, to a metre or so. The
// state kept is a true one; merging only drops near copies.
[[nodiscard]] u64 key_of(const sim::Flight& f) noexcept {
    const auto q = [](f32 value, f32 unit) {
        return static_cast<u64>(static_cast<i64>(std::lround(value / unit)));
    };
    u64 key =
        mix64(static_cast<u64>(f.lane) | (static_cast<u64>(f.hop) << 4u) |
              (static_cast<u64>(f.air_phase) << 8u) | (static_cast<u64>(f.duck_on_landing) << 12u) |
              (static_cast<u64>(f.perch.active) << 13u));
    key = mix64(key, q(f.x, 1.0f));
    key = mix64(key, q(f.y, 1.0f));
    key = mix64(key, q(f.vertical_speed, 5.0f));
    key = mix64(key, q(f.duck.value(), 1.0f));
    key = mix64(key, q(static_cast<f32>(f.duck_left), 0.05f));
    key = mix64(key, q(f.step_up.value(), 1.0f));
    key = mix64(key, q(f.sideways.to - f.sideways.value(), 2.0f));
    return key;
}

[[nodiscard]] std::string_view what(PieceKind kind) noexcept {
    switch (kind) {
    case PieceKind::Tower: return "tower";
    case PieceKind::Ramp: return "ramp";
    case PieceKind::Roof: return "roof";
    case PieceKind::Step: return "step";
    case PieceKind::Mast: return "mast";
    case PieceKind::RoofMast: return "mast on a roof";
    case PieceKind::WaterTank: return "water tank";
    case PieceKind::Helicopter: return "helicopter";
    case PieceKind::LoadedHelicopter: return "helicopter's load";
    case PieceKind::Crane: return "crane's jib";
    }
    return "?";
}

class Search {
public:
    Search(World& world, f64 until, const CheckSettings& settings)
        : world_(&world), until_(until), settings_(settings), flight_(world.flight()) {
        frontier_.reserve(settings.max_states * (kMoveCount + 1));
        next_.reserve(settings.max_states * (kMoveCount + 1));
        order_.reserve(settings.max_states * (kMoveCount + 1));
    }

    Feasibility run() {
        world_->restart();
        State start;
        start.flight = sim::Flight::start(flight_, world_->start_distance(), *world_);
        frontier_.push_back(start);
        Feasibility result;
        u32         step = 0;
        while (frontier_.front().flight.distance < until_) {
            const f64 before = frontier_.front().flight.distance;
            world_->advance(before);
            expand(step);
            if (next_.empty()) {
                result.blocked     = blocked(before);
                result.steps       = step;
                result.most_states = most_;
                result.capped      = capped_;
                return result;
            }
            keep();
            most_ = std::max(most_, frontier_.size());
            ++step;
        }
        return success(step);
    }

private:
    // Every way on from each state over one step.
    void expand(u32 step) {
        next_.clear();
        hits_                = {};
        const f64 before     = frontier_.front().flight.distance;
        bool      near_ready = false;
        for (const State& state : frontier_) {
            if (!near_ready) {
                // The distance after this step is every state's.
                sim::Flight probe = state.flight;
                probe.advance(kStep, flight_, *world_);
                look_around(before, probe.distance);
                near_ready = true;
            }
            try_move(state, step, std::nullopt);
            if (step >= state.ready && step % settings_.decision_steps == 0) {
                for (usize m = 0; m < kMoveCount; ++m) {
                    try_move(state, step, static_cast<Move>(m));
                }
            }
        }
    }

    void try_move(const State& from, u32 step, std::optional<Move> move) {
        State state   = from;
        state.decided = false;
        if (move) {
            const Commands given = commands(*move);
            for (u8 i = 0; i < given.count; ++i) {
                if (!state.flight.apply(given.list.at(i), flight_) || state.flight.edge_bumps > 0) {
                    return; // refused (up in the air), or into the grid's wall
                }
            }
            state.decided  = true;
            state.decision = {.step = step, .move = *move};
            state.decisions += 1;
            state.ready = step + cooldown_steps(state.flight.distance);
        }
        const sim::Flight was = state.flight;
        state.flight.advance(kStep, flight_, *world_);
        if (touches(was, state.flight)) {
            return;
        }
        if (state.flight.floor_y >= flight_.lanes.upper_height - 1.0f) {
            state.roof_steps += 1;
        }
        state.route = crossed_row_
                          ? mix64(state.route, static_cast<u64>(state.flight.lane_under(flight_)))
                          : state.route;
        state.key   = key_of(state.flight);
        next_.push_back(state);
    }

    // Steps between two decisions: the reaction time of the segment the
    // plane is in (or the one forced).
    [[nodiscard]] u32 cooldown_steps(f64 distance) const noexcept {
        Reaction reaction = Reaction::Normal;
        if (settings_.reaction) {
            reaction = *settings_.reaction;
        } else if (const Block* block = world_->block_at(distance)) {
            reaction = block->reaction;
        }
        const f32 seconds = world_->settings().reaction_time(reaction);
        return static_cast<u32>(std::ceil((static_cast<f64>(seconds) / kStep) - 1e-6));
    }

    // The obstacles' boxes near the plane, grown by the margin, z relative
    // to the plane after the step; the highest surface along it, by lane.
    void look_around(f64 before, f64 after) {
        const Box& plane = settings_.collision.plane_box;
        const f64  from  = before + static_cast<f64>(plane.min.z) - 1.0;
        const f64  to    = after + static_cast<f64>(plane.max.z) + 1.0;
        std::array<sim::Obstacle, sim::kMaxNearObstacles> obstacles{};
        const usize count             = world_->gather(from, to, 0.0, obstacles);
        near_.count                   = 0;
        const sim::ShapeTable& shapes = world_->shapes();
        for (const sim::Obstacle& obstacle : std::span(obstacles).first(count)) {
            const Vec3 at{
                static_cast<f32>(obstacle.position.x),
                static_cast<f32>(obstacle.position.y),
                static_cast<f32>(obstacle.position.z - after),
            };
            for (const Box& shape : shapes.boxes(obstacle.shape)) {
                const Box box = quarter_turned(shape, static_cast<u32>(obstacle.turn));
                near_.boxes.at(near_.count) = whole_cells(
                    inflated(translated(box, at), Vec3{1.0f, 1.0f, 1.0f} * settings_.margin));
                near_.ids.at(near_.count) = obstacle.id;
                near_.count += 1;
            }
        }
        for (i32 lane = 0; lane < sim::kLaneCount; ++lane) {
            f32 highest = 0.0f;
            for (const f64 z : {
                     before + static_cast<f64>(plane.min.z),
                     after,
                     after + static_cast<f64>(plane.max.z),
                 }) {
                highest = std::max(highest, world_->surface(lane, z));
            }
            near_.highest.at(static_cast<usize>(lane)) = highest;
        }
        // A row crossed by the plane's centre this step: routes are told
        // apart by the lane they took there.
        crossed_row_       = false;
        const Block* block = world_->block_at(after);
        if (block != nullptr) {
            const usize row = block->row_at(after);
            crossed_row_    = block->z(row) > before;
        }
    }

    // An obstacle blocks the whole width of each lane it would hit a plane
    // flying in (its cell, A3): a way through never threads between two
    // obstacles in the middle of a lane change.
    [[nodiscard]] Box whole_cells(Box box) const noexcept {
        const Box& plane = settings_.collision.plane_box;
        const f32  half  = 0.5f * flight_.lanes.lane_spacing;
        Box        wide  = box;
        for (i32 lane = 0; lane < sim::kLaneCount; ++lane) {
            const f32 centre = sim::lane_x(lane, flight_.lanes);
            if (box.max.x > centre + plane.min.x && box.min.x < centre + plane.max.x) {
                wide.min.x = std::min(wide.min.x, centre - half);
                wide.max.x = std::max(wide.max.x, centre + half);
            }
        }
        return wide;
    }

    // Whether the plane, moving from `was` to `now`, touches an obstacle
    // or a raised surface's front or flank (the simulation's rule).
    bool touches(const sim::Flight& was, const sim::Flight& now) {
        const Box& plane = settings_.collision.plane_box;
        const auto back  = static_cast<f32>(was.distance - now.distance);
        const Box  swept = enclose(translated(plane, {was.x, was.y, back}),
                                   translated(plane, {now.x, now.y, 0.0f}));
        const auto lane  = static_cast<usize>(now.lane_under(flight_));
        for (usize i = 0; i < near_.count; ++i) {
            if (overlaps(swept, near_.boxes.at(i))) {
                hits_.at(lane) = {.any = true, .obstacle = near_.ids.at(i), .roof = false};
                return true;
            }
        }
        const f32 belly = std::min(was.y, now.y) + plane.min.y + settings_.collision.step_tolerance;
        const u8  lanes = sim::lane_mask(swept.min.x, swept.max.x, flight_.lanes);
        for (i32 l = 0; l < sim::kLaneCount; ++l) {
            if ((lanes & (1u << static_cast<u32>(l))) != 0 &&
                near_.highest.at(static_cast<usize>(l)) > belly) {
                hits_.at(lane) = {.any = true, .obstacle = {}, .roof = true};
                return true;
            }
        }
        return false;
    }

    // Merges alike states (the one free to decide first stays), keeps the
    // most promising if there are too many, logs their decisions.
    void keep() {
        order_.resize(next_.size());
        for (u32 i = 0; i < order_.size(); ++i) {
            order_[i] = i;
        }
        std::ranges::sort(order_, [&](u32 a, u32 b) {
            const State& x = next_[a];
            const State& y = next_[b];
            if (x.key != y.key) {
                return x.key < y.key;
            }
            return x.ready != y.ready ? x.ready < y.ready : x.decisions < y.decisions;
        });
        frontier_.clear();
        for (usize i = 0; i < order_.size(); ++i) {
            if (i == 0 || next_[order_[i]].key != next_[order_[i - 1]].key) {
                frontier_.push_back(next_[order_[i]]);
            }
        }
        if (frontier_.size() > settings_.max_states) {
            capped_ = true;
            thin_out();
        }
        for (State& state : frontier_) {
            if (state.decided) {
                log_.push_back({.parent = state.node, .decision = state.decision});
                state.node    = static_cast<u32>(log_.size() - 1);
                state.decided = false;
            }
        }
    }

    // Keeps max_states, spread over the kinds of states (lane, floor, in
    // the air or not, ducking or not): the ones free to decide first of
    // each kind, then the next ones of each kind, and so on.
    void thin_out() {
        const auto kind = [&](const State& state) {
            const sim::Flight& f = state.flight;
            return (static_cast<u32>(f.lane) << 8u) |
                   (static_cast<u32>(std::lround(f.floor_y / 12.0f)) << 3u) |
                   (static_cast<u32>(f.hop) << 1u) | (f.duck.value() > 0.5f ? 1u : 0u);
        };
        std::ranges::stable_sort(frontier_, [&](const State& a, const State& b) {
            const u32 x = kind(a);
            const u32 y = kind(b);
            return x != y ? x < y : a.key < b.key;
        });
        // Rank within its kind: 0 for the first of each.
        ranks_.resize(frontier_.size());
        for (usize i = 0; i < frontier_.size(); ++i) {
            const bool same = i > 0 && kind(frontier_[i]) == kind(frontier_[i - 1]);
            ranks_[i]       = same ? ranks_[i - 1] + 1 : 0;
        }
        order_.resize(frontier_.size());
        for (u32 i = 0; i < order_.size(); ++i) {
            order_[i] = i;
        }
        std::ranges::stable_sort(order_, {}, [&](u32 i) { return ranks_[i]; });
        order_.resize(settings_.max_states);
        next_.clear();
        for (const u32 i : order_) {
            next_.push_back(frontier_[i]);
        }
        std::swap(frontier_, next_);
    }

    [[nodiscard]] Blocked blocked(f64 at) const {
        const Box&   plane = settings_.collision.plane_box;
        const f64    front = at + static_cast<f64>(plane.max.z);
        const Block* block = world_->block_at(front);
        Blocked      result{.segment = kNoSegment, .row = 0, .z = at, .reason = {}};
        std::string  where = "the start";
        if (block != nullptr) {
            const usize row = block->row_at(front);
            result.segment  = block->segment;
            result.row =
                row < block->junction_rows ? 0 : static_cast<i32>(row - block->junction_rows) + 1;
            if (block->segment == kNoSegment) {
                where = "a rest";
            } else {
                const Segment& segment =
                    world_->library()[static_cast<SegmentIndex>(block->segment)];
                where = result.row == 0 ? std::format("the junction before \"{}\"", segment.id)
                                        : std::format("\"{}\": row {}", segment.id, result.row);
            }
        }
        std::string lanes;
        for (i32 lane = 0; lane < sim::kLaneCount; ++lane) {
            const Hit& hit = hits_.at(static_cast<usize>(lane));
            if (!hit.any) {
                continue;
            }
            std::string thing = "a roof's front or flank";
            if (!hit.roof) {
                const Piece* piece = world_->piece_of(hit.obstacle);
                thing = piece != nullptr ? std::string(what(piece->kind)) : "an obstacle";
            }
            lanes +=
                std::format("{}lane {}: {}", lanes.empty() ? "" : ", ", lane_letter(lane), thing);
        }
        result.reason = std::format("{}: no way through at {:.0f} m/s ({}){}", where,
                                    flight_.speed_at(frontier_.front().flight.flying_time), lanes,
                                    capped_ ? " (search capped)" : "");
        return result;
    }

    [[nodiscard]] Feasibility success(u32 steps) const {
        Feasibility result;
        result.feasible    = true;
        result.steps       = steps;
        result.most_states = most_;
        result.capped      = capped_;
        // The way with the fewest decisions: what a player would do.
        const State& best = *std::ranges::min_element(frontier_, {}, &State::decisions);
        for (u32 node = best.node; node != kNone; node = log_.at(node).parent) {
            result.path.push_back(log_.at(node).decision);
        }
        std::ranges::reverse(result.path);
        for (const Decision& decision : result.path) {
            const Move m = decision.move;
            result.lane_changes += m == Move::Jump || m == Move::Duck ? 0 : 1;
            result.jumps += m == Move::Jump || m == Move::JumpLeft || m == Move::JumpRight ? 1 : 0;
            result.ducks += m == Move::Duck || m == Move::DuckLeft || m == Move::DuckRight ? 1 : 0;
        }
        result.roof_time = static_cast<f32>(static_cast<f64>(best.roof_steps) * kStep);
        std::vector<u64> routes;
        routes.reserve(frontier_.size());
        for (const State& state : frontier_) {
            routes.push_back(state.route);
        }
        std::ranges::sort(routes);
        result.routes = static_cast<u32>(std::ranges::unique(routes).begin() - routes.begin());
        return result;
    }

    World*                           world_;
    f64                              until_;
    CheckSettings                    settings_;
    sim::FlightSettings              flight_;
    std::vector<State>               frontier_;
    std::vector<State>               next_;
    std::vector<u32>                 order_;
    std::vector<u32>                 ranks_;
    std::vector<Node>                log_;
    Near                             near_;
    bool                             crossed_row_ = false;
    std::array<Hit, sim::kLaneCount> hits_{};
    usize                            most_   = 1;
    bool                             capped_ = false;
};

} // namespace

Feasibility check(World& world, f64 until, const CheckSettings& settings) {
    return Search(world, until, settings).run();
}

std::optional<std::string> replay(World& world, std::span<const Decision> path, f64 until,
                                  const sim::CollisionSettings& collision,
                                  std::vector<Vec3d>*           trail) {
    world.restart();
    sim::Simulation simulation(world.seed(), world.flight(), world.start_distance(),
                               world.environment(), collision);
    usize           next = 0;
    for (u32 step = 0; simulation.current().flight.distance < until; ++step) {
        // A decision of step `step` is given during it, as the search did.
        for (; next < path.size() && path[next].step == step; ++next) {
            const Commands given = commands(path[next].move);
            for (u8 i = 0; i < given.count; ++i) {
                const Seconds time = (static_cast<Seconds>(step) + 0.5) * kStep;
                if (!simulation.push({.command = given.list.at(i), .time = time})) {
                    return "too many commands";
                }
            }
        }
        world.advance(simulation.current().flight.distance);
        simulation.step(kStep);
        if (trail != nullptr) {
            const sim::Flight& f = simulation.current().flight;
            trail->push_back({static_cast<f64>(f.x), static_cast<f64>(f.y), f.distance});
        }
        for (const sim::Contact& contact : simulation.current().contacts.view()) {
            if (contact.landed) {
                continue;
            }
            std::string thing(sim::name(contact.source));
            if (contact.source == sim::ContactSource::Obstacle) {
                const Piece* piece = world.piece_of(contact.obstacle);
                thing              = piece != nullptr ? std::string(what(piece->kind)) : thing;
            }
            return std::format("the replay touched the {} of a {} at {:.1f} m (step {})",
                               sim::name(contact.face), thing,
                               contact.distance - world.start_distance(), step);
        }
    }
    return std::nullopt;
}

SegmentCheck check_segments(const SegmentLibrary& library, const sim::ShapeTable& shapes,
                            std::span<const SegmentIndex> script, f32 speed,
                            const CheckSettings& settings) {
    sim::FlightSettings flight;
    flight.start_speed = speed;
    flight.top_speed   = speed;
    World world(library, shapes, flight);
    world.reset_script(script, 0.0);
    // Up to the end of the last segment's block, and its obstacles.
    f64 until = 0.0;
    for (f64 d = 0.0; until == 0.0; d += 500.0) {
        world.advance(d);
        world.for_each_block([&](const Block& block) {
            if (block.rank == script.size()) {
                until = block.end + (0.5 * static_cast<f64>(speed));
            }
        });
    }
    SegmentCheck check{
        .result         = world::check(world, until, settings),
        .replay_problem = {},
        .trail          = {},
        .until          = until,
    };
    if (check.result.feasible) {
        check.replay_problem =
            replay(world, check.result.path, until, settings.collision, &check.trail);
    }
    return check;
}

std::string_view name(Move move) noexcept {
    switch (move) {
    case Move::Left: return "left";
    case Move::Right: return "right";
    case Move::TwoLeft: return "two left";
    case Move::TwoRight: return "two right";
    case Move::Jump: return "jump";
    case Move::Duck: return "duck";
    case Move::JumpLeft: return "jump left";
    case Move::JumpRight: return "jump right";
    case Move::DuckLeft: return "duck left";
    case Move::DuckRight: return "duck right";
    }
    return "?";
}

} // namespace g2t::world
