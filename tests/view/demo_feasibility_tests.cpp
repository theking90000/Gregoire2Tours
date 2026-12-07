#include <g2t/core/fixed_step.hpp>
#include <g2t/platform/file.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/sim/demo_scenery.hpp>
#include <g2t/sim/tempo.hpp>
#include <g2t/view/collision_shapes.hpp>

#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <cstring>
#include <optional>
#include <string>

// Every demo obstacle can be passed at every tempo (C06, decision 24), with
// the real collision boxes of the catalog: for each, the manoeuvre that
// passes it (a jump, a duck, a lane change) has a window of time in which
// it can be given, at the start speed and at the top speed.

using namespace g2t;
using sim::Command;

namespace {

[[nodiscard]] assets::Catalog game_catalog() {
    platform::FileLoader loader; // the game's asset root
    const auto           request = loader.request("catalog.json");
    REQUIRE(request.has_value());
    loader.update();
    auto bytes = loader.take(request.value_or(platform::FileRequest{}));
    REQUIRE(bytes.has_value());
    std::string text(bytes->size(), '\0');
    std::memcpy(text.data(), bytes->data(), bytes->size());
    auto catalog = assets::Catalog::parse(text, "catalog.json");
    REQUIRE(catalog.has_value());
    return std::move(*catalog); // NOLINT(bugprone-unchecked-optional-access): REQUIRE stops before
}

// One obstacle of the demo, alone.
class Single final : public sim::Obstacles {
public:
    Single(const sim::ShapeTable& shapes, sim::DemoKind kind, u32 variant, Vec3d position,
           const sim::Lanes& lanes) {
        const std::optional<sim::ShapeId> shape = shapes.find(sim::demo_model(kind), variant);
        REQUIRE(shape.has_value());
        const Box  bounds = shapes.bounds(shape.value_or(0));
        const auto x      = static_cast<f32>(position.x);
        obstacle_         = {
            .id       = sim::ObstacleId{1},
            .shape    = shape.value_or(0),
            .position = position,
            .turn     = sim::QuarterTurn::None,
            .velocity = {},
            .epoch    = 0.0,
            .lanes    = sim::lane_mask(x + bounds.min.x, x + bounds.max.x, lanes),
        };
        front_ = position.z + static_cast<f64>(bounds.min.z);
        back_  = position.z + static_cast<f64>(bounds.max.z);
    }

    [[nodiscard]] usize gather(f64 from, f64 to, Seconds /*time*/,
                               std::span<sim::Obstacle> out) const noexcept override {
        if (back_ < from || front_ > to || out.empty()) {
            return 0;
        }
        out[0] = obstacle_;
        return 1;
    }

    [[nodiscard]] f64 back() const noexcept { return back_; }

private:
    sim::Obstacle obstacle_{};
    f64           front_ = 0.0;
    f64           back_  = 0.0;
};

struct Case {
    const char*   name;
    sim::DemoKind kind;
    u32           variant;
    bool          floating_duck; // a balloon to duck under, else on the ground or riding height
    bool          riding;        // a balloon at the riding height
    Command       manoeuvre;
};

constexpr std::array kCases{
    Case{"low building a, jumped", sim::DemoKind::BuildingLow, 0, false, false, Command::Up},
    Case{"low building b, jumped", sim::DemoKind::BuildingLow, 1, false, false, Command::Up},
    Case{"low building, round", sim::DemoKind::BuildingLow, 0, false, false, Command::Left},
    Case{"office block, round", sim::DemoKind::BuildingMid, 0, false, false, Command::Left},
    Case{"antenna, round", sim::DemoKind::Antenna, 0, false, false, Command::Right},
    Case{"balloon a, ducked", sim::DemoKind::Balloon, 0, true, false, Command::Down},
    Case{"balloon b, ducked", sim::DemoKind::Balloon, 1, true, false, Command::Down},
    Case{"riding balloon, jumped", sim::DemoKind::Balloon, 0, false, true, Command::Up},
    Case{"riding balloon, round", sim::DemoKind::Balloon, 1, false, true, Command::Right},
};

// Whether the plane passes `obstacle` clean (no bump, no crash) with the
// manoeuvre given at `when`.
[[nodiscard]] bool passes(const sim::FlightSettings& flight, const view::CollisionShapes& shapes,
                          const Single& obstacle, Command manoeuvre, Seconds when) {
    rules::Game game(1, flight,
                     {.ground = &sim::kFlatGround, .obstacles = &obstacle, .shapes = &shapes.table},
                     {.plane_box = shapes.plane_box}, {});
    if (!game.push({.command = Command::Action, .time = 0.0}) ||
        !game.push({.command = manoeuvre, .time = when})) {
        return false;
    }
    const f64 past = obstacle.back() - static_cast<f64>(shapes.plane_box.min.z) + 20.0;
    for (int i = 0; i < 1200 && game.simulation().current().flight.distance < past; ++i) {
        game.step(kStep);
        if (game.state().phase != rules::Phase::Flying || game.state().bumps > 0) {
            return false;
        }
    }
    return game.simulation().current().flight.distance >= past;
}

} // namespace

namespace {

// Where the demo places the obstacle of case `c` (demo_scenery.cpp).
[[nodiscard]] f64 obstacle_y(const Case& c, const sim::Lanes& lanes) noexcept {
    if (c.floating_duck) {
        return static_cast<f64>(sim::kDemoDuckBalloonBase);
    }
    return c.riding ? static_cast<f64>(lanes.ground_height) - 8.0 : 0.0;
}

// How long the window is in which case `c`'s manoeuvre passes its obstacle,
// the obstacle's front 2 s ahead of the plane's nose: the manoeuvre tried
// at every step from 1.5 s before the arrival to 0.2 s after.
[[nodiscard]] Seconds window(const sim::FlightSettings& flight, const view::CollisionShapes& shapes,
                             const Case& c) {
    constexpr Seconds kArrival = 2.0;
    const sim::Lanes& lanes    = flight.lanes;
    const f64         z        = (static_cast<f64>(flight.start_speed) * kArrival) +
                                 static_cast<f64>(shapes.plane_box.max.z);
    const Single      obstacle(shapes.table, c.kind, c.variant,
                               {static_cast<f64>(sim::lane_x(1, lanes)), obstacle_y(c, lanes), z},
                               lanes);
    const auto        first = static_cast<i32>(std::lround((kArrival - 1.5) / kStep));
    const auto        last  = static_cast<i32>(std::lround((kArrival + 0.2) / kStep));
    u32               steps = 0;
    for (i32 step = first; step < last; ++step) {
        steps += passes(flight, shapes, obstacle, c.manoeuvre, static_cast<Seconds>(step) * kStep)
                     ? 1
                     : 0;
    }
    return static_cast<Seconds>(steps) * kStep;
}

} // namespace

TEST_CASE("demo feasibility: every obstacle has a window for its manoeuvre, at every tempo") {
    const assets::Catalog catalog = game_catalog();
    const auto            found   = view::collision_shapes(catalog, asset_id("plane.airliner"));
    REQUIRE(found.has_value());
    const view::CollisionShapes& shapes = *found; // NOLINT(bugprone-unchecked-optional-access)

    for (i32 tempo = sim::kMinTempo; tempo <= sim::kMaxTempo; ++tempo) {
        for (const bool top : {false, true}) {
            sim::FlightSettings flight = sim::tempo_settings(tempo);
            if (top) {
                flight.start_speed = flight.top_speed; // as fast as it gets
            }
            for (const Case& c : kCases) {
                const Seconds     seconds = window(flight, shapes, c);
                const std::string line    = "tempo " + std::to_string(tempo) +
                                            (top ? " top" : " start") + " speed, " + c.name + ": " +
                                            std::to_string(seconds) + " s";
                MESSAGE(line);
                CAPTURE(line);
                CHECK(seconds >= 0.1);
            }
        }
    }
}
