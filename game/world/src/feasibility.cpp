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
#include <utility>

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
    u32         effort     = 0; // commands given so far: "duck right" is two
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
    std::array<f32, sim::kLaneCount> flank{};   // its highest side (Ground::flank)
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
    case PieceKind::Skybridge: return "skybridge";
    case PieceKind::LowScaffold: return "low scaffold";
    case PieceKind::HighScaffold: return "high scaffold";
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
        start.flight =
            sim::Flight::start(flight_, world_->start_distance(), *world_, world_->start_time());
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
        hits_            = {};
        const f64 before = frontier_.front().flight.distance;
        {
            // The distance after this step is every state's.
            sim::Flight probe = frontier_.front().flight;
            probe.advance(kStep, flight_, *world_);
            look_around(before, probe.distance);
        }
        if (settings_.notice && crossed_row_) {
            // A row passed: the next one is what the player now looks at,
            // and answers after a reaction time.
            for (State& state : frontier_) {
                state.ready = std::max(state.ready, step + cooldown_steps(before));
            }
        }
        for (const State& state : frontier_) {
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
            state.effort += given.count;
            state.ready = step + cooldown_steps(state.flight.distance);
        }
        const sim::Flight was = state.flight;
        // The simulation's rule: a duck lasts while something is over it.
        const sim::Environment environment = world_->environment();
        const sim::Overhead    overhead(environment, settings_.collision, 0.0);
        state.flight.advance(kStep, flight_, *world_, 1.0f, overhead);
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
            f32 flank   = 0.0f;
            for (const f64 z : {
                     before + static_cast<f64>(plane.min.z),
                     after,
                     after + static_cast<f64>(plane.max.z),
                 }) {
                highest = std::max(highest, world_->surface(lane, z));
                flank   = std::max(flank, world_->flank(lane, z));
            }
            near_.highest.at(static_cast<usize>(lane)) = highest;
            near_.flank.at(static_cast<usize>(lane))   = flank;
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
        const f32 tolerance = settings_.collision.step_tolerance;
        const f32 belly     = std::min(was.y, now.y) + plane.min.y + tolerance;
        const u8  lanes     = sim::lane_mask(swept.min.x, swept.max.x, flight_.lanes);
        // The simulation's rule: beside its lane, a ramp's or a stair's
        // sides are walls for a plane off a lower surface.
        const auto own = static_cast<usize>(was.lane_under(flight_));
        for (i32 l = 0; l < sim::kLaneCount; ++l) {
            const auto at  = static_cast<usize>(l);
            f32        top = near_.highest.at(at);
            if (at != own && top > near_.highest.at(own) + tolerance) {
                top = std::max(top, near_.flank.at(at));
            }
            if ((lanes & (1u << static_cast<u32>(l))) != 0 && top > belly) {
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
            if (x.ready != y.ready) {
                return x.ready < y.ready;
            }
            return x.effort != y.effort ? x.effort < y.effort : x.decisions < y.decisions;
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
        // The way with the fewest manoeuvres (a jump to the left is two),
        // then the fewest decisions: what a player would do.
        const State& best = *std::ranges::min_element(frontier_, {}, [](const State& state) {
            return std::pair{state.effort, state.decisions};
        });
        for (u32 node = best.node; node != kNone; node = log_.at(node).parent) {
            result.path.push_back(log_.at(node).decision);
        }
        std::ranges::reverse(result.path);
        for (const Decision& decision : result.path) {
            const Move m = decision.move;
            const u32  jumps =
                m == Move::Jump || m == Move::JumpLeft || m == Move::JumpRight ? 1 : 0;
            const u32 ducks =
                m == Move::Duck || m == Move::DuckLeft || m == Move::DuckRight ? 1 : 0;
            // Every command given that is not a jump or a duck is a lane.
            result.lane_changes += commands(m).count - jumps - ducks;
            result.jumps += jumps;
            result.ducks += ducks;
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
                               world.environment(), collision, world.start_time());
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

namespace {

// The world's settings with one pace all along (the checks').
[[nodiscard]] WorldSettings at_pace(const CheckSettings& check) {
    WorldSettings settings;
    settings.tiers         = {{.at           = 0.0,
                               .tempo        = check.tempo,
                               .breath_scale = check.breath_scale,
                               .spacing      = check.spacing}};
    settings.breath_jitter = check.jitter ? settings.breath_jitter : 0.0f;
    return settings;
}

} // namespace

SegmentCheck check_segments(const SegmentLibrary& library, const sim::ShapeTable& shapes,
                            std::span<const SegmentIndex> script, f32 speed,
                            const CheckSettings& settings) {
    sim::FlightSettings flight;
    flight.start_speed = speed;
    flight.top_speed   = speed;
    World world(library, shapes, flight, at_pace(settings));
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

namespace {

// Something stands in the cell: a lane to leave, not one to go to.
[[nodiscard]] bool closed(const Cell& cell) noexcept {
    return cell.thing != Thing::None || cell.surface == Surface::Tower;
}

// The plane in lane `from` at `distance`, its lane change settled.
[[nodiscard]] sim::Flight in_lane(i32 from, f64 distance,
                                  const sim::FlightSettings& flight) noexcept {
    sim::Flight plane = sim::Flight::start(flight, distance);
    const f32   x     = sim::lane_x(from, flight.lanes);
    plane.lane        = from;
    plane.from_lane   = from;
    plane.x           = x;
    plane.sideways    = {.from = x, .to = x};
    return plane;
}

// Two rows of a segment, as the world placed them at a constant speed: the
// obstacles' boxes, z relative to the first row; the plane's flight there.
struct RowPair {
    std::vector<Box>       boxes;
    f64                    z0 = 0.0; // the rows
    f64                    z1 = 0.0;
    sim::FlightSettings    flight;
    sim::CollisionSettings collision;
    f32                    speed = 0.0f;
};

void gather_boxes(RowPair& pair, const Block& block, const sim::ShapeTable& shapes) {
    pair.boxes.clear();
    for (usize i = 0; i < block.obstacle_count; ++i) {
        if (block.fronts.at(i) < pair.z0 - 0.5 || block.fronts.at(i) > pair.z1 + 0.5) {
            continue;
        }
        const sim::Obstacle& obstacle = block.obstacles.at(i);
        const Vec3           at{
            static_cast<f32>(obstacle.position.x),
            static_cast<f32>(obstacle.position.y),
            static_cast<f32>(obstacle.position.z - pair.z0),
        };
        for (const Box& shape : shapes.boxes(obstacle.shape)) {
            pair.boxes.push_back(
                translated(quarter_turned(shape, static_cast<u32>(obstacle.turn)), at));
        }
    }
}

// The plane's lane change from `from` to `to`, riding at `ride`, from
// `lead_in`, started at step `start`, touches none of the rows' boxes.
[[nodiscard]] bool clear_change(const RowPair& pair, const sim::Flight& lead_in, i32 to, u32 start,
                                f32 ride) noexcept {
    const i32   from  = lead_in.lane;
    const f64   until = pair.z1 + 100.0;
    sim::Flight plane = lead_in;
    for (u32 step = 0; plane.distance < until; ++step) {
        if (step == start) {
            for (i32 lane = from; lane != to; lane += to > from ? 1 : -1) {
                plane.apply(to > from ? sim::Command::Right : sim::Command::Left, pair.flight);
            }
        }
        plane.advance(kStep, pair.flight);
        const Box box = translated(pair.collision.plane_box,
                                   {plane.x, ride, static_cast<f32>(plane.distance - pair.z0)});
        if (std::ranges::any_of(pair.boxes, [&](const Box& b) { return overlaps(box, b); })) {
            return false;
        }
    }
    return true;
}

// The window of the change from `from` to `to`: the starts that touch
// nothing, from a second before the first row on.
[[nodiscard]] f32 window_of(const RowPair& pair, i32 from, i32 to, f32 ride) noexcept {
    const sim::Flight lead_in = in_lane(from, pair.z0 - static_cast<f64>(pair.speed), pair.flight);
    const auto        last_start = static_cast<u32>(
        std::ceil((pair.z1 - lead_in.distance) / (static_cast<f64>(pair.speed) * kStep)));
    std::optional<u32> first;
    u32                last = 0;
    for (u32 start = 0; start <= last_start; ++start) {
        if (clear_change(pair, lead_in, to, start, ride)) {
            first = first.value_or(start);
            last  = start;
        }
    }
    return first ? static_cast<f32>(static_cast<f64>(last - *first) * kStep) : 0.0f;
}

// The plane had to change lanes for row `r` too: a lane open in the row
// before is closed in it.
[[nodiscard]] bool follows_change(std::span<const Row> rows, usize r, i32 from) noexcept {
    if (r == 0) {
        return false;
    }
    for (i32 lane = 0; lane < sim::kLaneCount; ++lane) {
        const auto l = static_cast<usize>(lane);
        if (lane != from && !closed(rows[r - 1].cells.at(l)) && closed(rows[r].cells.at(l))) {
            return true;
        }
    }
    return false;
}

// The block of the script's only segment; the world is not advanced again
// while it is read.
[[nodiscard]] const Block* segment_block(World& world, SegmentIndex index) noexcept {
    const Block* found = nullptr;
    for (u32 k = 0; found == nullptr && k < 200; ++k) {
        world.advance(500.0 * k);
        world.for_each_block([&](const Block& placed) {
            if (std::cmp_equal(placed.segment, index) && found == nullptr) {
                found = &placed;
            }
        });
    }
    return found;
}

} // namespace

std::vector<LaneWindow> lane_windows(const SegmentLibrary& library, const sim::ShapeTable& shapes,
                                     SegmentIndex index, f32 speed,
                                     const sim::CollisionSettings& collision, f32 tempo) {
    RowPair pair;
    pair.flight.start_speed = speed;
    pair.flight.top_speed   = speed;
    pair.collision          = collision;
    pair.speed              = speed;
    CheckSettings pace;
    pace.tempo = tempo;
    World            world(library, shapes, pair.flight, at_pace(pace));
    const std::array script{index};
    world.reset_script(script, 0.0);
    const Block*            block = segment_block(world, index);
    std::vector<LaneWindow> windows;
    if (block == nullptr) {
        return windows;
    }
    const std::span<const Row> rows = library[index].rows;
    for (usize r = 0; r + 1 < rows.size(); ++r) {
        const Cells& pass = rows[r].cells;
        const Cells& next = rows[r + 1].cells;
        pair.z0           = block->z(block->junction_rows + r);
        pair.z1           = block->z(block->junction_rows + r + 1);
        gather_boxes(pair, *block, shapes);
        for (i32 from = 0; from < sim::kLaneCount; ++from) {
            const Cell& here  = pass.at(static_cast<usize>(from));
            const Cell& ahead = next.at(static_cast<usize>(from));
            if (closed(here) || !closed(ahead) || here.surface != ahead.surface) {
                continue;
            }
            const f32 ride = world.surface(from, pair.z0) + pair.flight.lanes.ground_height;
            for (i32 to = 0; to < sim::kLaneCount; ++to) {
                const Cell& target = next.at(static_cast<usize>(to));
                if (to == from || closed(target) || target.surface != ahead.surface) {
                    continue;
                }
                windows.push_back({
                    .row     = static_cast<i32>(r) + 1,
                    .from    = from,
                    .to      = to,
                    .time    = window_of(pair, from, to, ride),
                    .follows = follows_change(rows, r, from),
                });
            }
        }
    }
    return windows;
}

Reaction least_window(const LaneWindow& window) noexcept {
    return window.follows ? Reaction::Normal : Reaction::Tight;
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
