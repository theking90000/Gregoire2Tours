#pragma once

#include <g2t/core/fixed_queue.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/collision.hpp>
#include <g2t/sim/command.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/world/world.hpp>

#include <string_view>

namespace g2t::rules {

// The rules of a game (C06): what the simulation's contacts mean. The
// simulation is the physics (where the plane is, what it touched); the
// rules decide what counts: a crash, a bump, the end of the game, the
// score. Deterministic, no rendering: a game only depends on its seed and
// its timed commands.

// Where a game is.
//
//   Ready --first command--> TakingOff --takeoff_time--> Flying --crash / 2nd close bump-->
//     ^                                                    Crashing --1.5 s--> Over
//     |                                                                          |
//     +----------------- Action (tap, Space, Enter): a new game -----------------+
//
// Pause stands over TakingOff, Flying and Crashing; Resume (or, as before,
// a move while Flying or Crashing) ends it. Abandon, from any phase but
// Ready, paused or not, gives the game up: a new one is Ready at once
// (C13: the pause menu's « Rejouer » and « Menu »), deterministic like any
// timed command.
enum class Phase : u8 {
    Ready, // the plane waits on its runway, still; the first command starts the game
    // The take-off (C13, decisions 2, 3 and 15): a fixed time, orders
    // ignored, no obstacle, no chase. The simulation does not step: the
    // flight, its speed curve and the score start as it ends, the plane at
    // the world's start (the view animates the roll and the climb up to
    // there from the runway, world::Runway).
    TakingOff,
    Flying,   // playing
    Crashing, // the crash plays out (the view animates it)
    Over,     // the plane lies still; Action plays again
};

// Why a game ended.
enum class Ending : u8 {
    None,
    Crash, // ran into something, too late to be forgiven
    Bumps, // two bumps too close together: the fighter jets catch the plane (C10)
};

// The fighter jets' chase (C10, decision 1): the jets are there exactly
// while a second bump would end the game.
//
//   Absent --bump--> Arriving --chase_arrival--> Present --bump_window closes--> Leaving
//     ^                 |                           |                              |
//     |                 +------- 2nd close bump ----+--> Capture (Crashing, Over)  |
//     |                 +------- crash -------------+--> Leaving ------------------+
//     +-------------------------------- chase_leave -------------------------------+
//
// The window counts from the bump: arriving is part of it. A bump while
// they leave is a first bump again (the window has closed): they come back.
enum class Chase : u8 {
    Absent,
    Arriving, // from behind the camera into their places beside the plane
    Present,  // escorting the plane: one more bump and the game is over
    Leaving,  // a clean flight: they fall back and disappear
    Capture,  // the second bump: they close in, the game ends
};

// The coins (C11): taken by a capture volume around the plane, more
// generous than its collision box (decision 4), counted apart from the
// score (decision 5): the future currency (C14).
struct CoinRules {
    // Far deeper than anything the plane flies over: no limit in practice.
    static constexpr f32 kCoinsBelowAny = 10'000.0f; // m
    // Around the plane's centre (Flight::x, y, distance): wider than its
    // collision box (18 m) yet well short of the next lane's coins (46 m
    // away), as long as the plane. Below the plane, no limit (decision 4,
    // adjusted in T5): a coin passed under it is taken however high it
    // flies, a line jumped over as well as ridden over (as in the mobile
    // runners); above it, a coin and its bobbing: an arc ridden under is
    // missed.
    Box capture{.min = {-14.0f, -kCoinsBelowAny, -24.0f}, .max = {14.0f, 12.0f, 26.0f}};
    // What a coin adds to the game's count.
    u32 value = 1;
};

// How coins are taken at a moment of the game: the one place the
// power-ups of C25 will change (the magnet widens the capture volume over
// the three lanes, the x2 doubles the value); the rules' settings for now.
struct CoinPickup {
    Box capture;
    u32 value = 1;
};

// Everything that shapes the rules, in data (to tune live: C19). Starting
// values, to tune at the pause (C06, decisions 4, 5 and the design's §8).
struct RulesSettings {
    // A front contact holds the plane this long before it is a crash: an
    // order given in that time that gets it clear is forgiven (§8).
    Seconds grace_time = 0.15;
    // Two bumps closer than this end the game.
    Seconds bump_window = 8.0;
    // Bumps closer than this are one and the same (C06, decision 23): the
    // wall then the side of the obstacle the plane was held against.
    Seconds bump_merge = 0.6;
    // A bump slows the plane down by this share of its speed, regained over
    // slowdown_recovery.
    f32     bump_slowdown     = 0.15f;
    Seconds slowdown_recovery = 2.0;
    // The crash plays out this long, then the game is over.
    Seconds crash_time = 1.5;
    // Action only plays again this long after the game is over: a tap in a
    // panic at the crash never restarts at once.
    Seconds restart_guard = 0.5;
    // `--invincible`: contacts are counted and logged, the game never ends.
    bool invincible = false;

    // The take-off (C13, decision 15; short, the user's request of
    // 2026-12-13): this long from the first command to the flight,
    // whatever the player does meanwhile (a pause stops it).
    // 0: no take-off, the first command starts the flight at once (and a
    // move moves): the flight's own tests.
    Seconds takeoff_time = 1.2;

    // The chase (C10): the jets take this long to come into their places
    // after a bump (within bump_window), and this long to fall back once
    // the window closes.
    Seconds chase_arrival = 1.2;
    Seconds chase_leave   = 1.5;

    // The coins (C11).
    CoinRules coins{};

    // The score (C12, T5): points for each metre flown at x1. One per metre
    // ran far too fast (150 to 275 a second); 0.1 gives 15 to 28 (the
    // user's choice). The multiplier still applies on top.
    f64 points_per_metre = 0.1;
};

// The score (decision 7): the distance flown, times the points per metre
// (RulesSettings::points_per_metre, copied at each game), times a
// multiplier which missions (C15) and power-ups (C25) will raise. 1 for
// now: the HUD shows "x1". The coins are counted apart (GameState::coins,
// C11 decision 5).
struct Score {
    f64 distance         = 0.0; // metres flown this game
    f64 points_per_metre = 1.0; // the rules' (RulesSettings), set by each game
    f32 multiplier       = 1.0f;

    [[nodiscard]] f64 points() const noexcept {
        return distance * points_per_metre * static_cast<f64>(multiplier);
    }
};

// The rules' state. Trivially copyable: the game keeps the previous and the
// current ones for the view, like the simulation.
struct GameState {
    u64     tick = 0;   // steps since the game object began, all games together
    Seconds time = 0.0; // tick * step: the clock commands are timed on

    Phase   phase      = Phase::Ready;
    Ending  ending     = Ending::None;
    bool    paused     = false; // during TakingOff and Crashing (Flying pauses the simulation)
    Seconds phase_time = 0.0;   // played in this phase (not while paused)

    u32     game       = 0;   // 0 for the first game, then one more at each restart
    u64     seed       = 0;   // this game's
    Seconds start_time = 0.0; // when this game began (Ready, before its take-off), on `time`

    // Bumps (decision 4): how many in this game, when the last one was (on
    // the simulation's play time), and the slowdown they leave.
    u32     bumps          = 0;
    Seconds last_bump_time = 0.0;
    Seconds merge_until    = 0.0; // a bump before this is the last one again
    f32     speed_scale    = 1.0f;

    // The chase (C10): its phase, and how long it has been in it (not
    // while paused). Derived from the last bump and the play time while
    // flying; once the game has ended, Capture (two bumps) until the next
    // game, or, after a crash while the jets were there, Leaving then
    // Absent.
    Chase   chase      = Chase::Absent;
    Seconds chase_time = 0.0;

    // The late input (§8): steps the plane has been held against a front
    // (a crash at grace_time), front contacts forgiven this game.
    u32 held_steps = 0;
    u32 forgiven   = 0;
    // Contacts this game (all kinds, also when invincible).
    u32 contacts = 0;

    Score score;

    // The coins (C11): how many this game (by their value: CoinPickup),
    // and which ones of the world's placed blocks, when (the view pops
    // the last ones). Never during a crash or the jets'
    // capture (decision 8); when invincible, as usual.
    u32               coins = 0;
    world::TakenCoins taken;
};

inline constexpr usize kMaxPendingGameCommands = 64;

// A game, and the next ones: owns the simulation, reads its contacts,
// starts and ends games.
//
//     rules::Game game(seed, flight_settings, environment, collision, rules_settings);
//     game.push({command, time});  // time on game.state().time, like the simulation's
//     game.step(kStep);
//     draw(game.simulation(), game.previous(), game.state());
class Game {
public:
    // `environment` (the ground, the obstacles and their shapes) must
    // outlive the game. Each game starts `start_distance` metres along, and
    // `start_time` seconds into the game's progression (C09's
    // `--start-time=`: the speed curve and the world's tiers start there).
    Game(u64 seed, const sim::FlightSettings& flight, sim::Environment environment,
         const sim::CollisionSettings& collision, const RulesSettings& settings,
         f64 start_distance = 0.0, Seconds start_time = 0.0);
    // A game in the generated world (C07): each new game resets `world` with
    // its own seed, and the world advances with the plane before each step
    // (it provides the ground, the obstacles and their shapes). `world` must
    // outlive the game.
    Game(u64 seed, const sim::FlightSettings& flight, world::World& world,
         const sim::CollisionSettings& collision, const RulesSettings& settings,
         f64 start_distance = 0.0, Seconds start_time = 0.0);

    // Queues a command for the first step that ends at or after its time;
    // read in the light of the phase at that step. Returns false, dropping
    // it, when kMaxPendingGameCommands are already waiting.
    [[nodiscard]] bool push(sim::TimedCommand command) noexcept;

    // Advances by one fixed step.
    void step(Seconds dt) noexcept;

    // A debug tool (C19, C10's `B` key and `--bump-at=`): a bump as if the
    // plane had knocked something, at the next step it flies (unpaused).
    // Counted like any bump, also when invincible (then a second close
    // bump only starts the window again). Ignored unless the game flies.
    void bump_now() noexcept;

    // A debug tool (C18's `--crash-at=`): a crash as if the plane had run
    // into something, at the next step it flies (unpaused), also when
    // invincible. Ignored unless the game flies.
    void crash_now() noexcept;

    [[nodiscard]] const GameState& state() const noexcept { return current_; }
    // The game stands still, paused by the player or by a focus loss: the
    // simulation while flying, the rules during the crash.
    [[nodiscard]] bool paused() const noexcept {
        return current_.phase == Phase::Flying ? simulation_.current().paused : current_.paused;
    }
    [[nodiscard]] const GameState&       previous() const noexcept { return previous_; }
    [[nodiscard]] const sim::Simulation& simulation() const noexcept { return simulation_; }
    [[nodiscard]] const RulesSettings&   settings() const noexcept { return settings_; }
    // The generated world the game is played in, if any.
    [[nodiscard]] const world::World* world() const noexcept { return world_; }

    // The blend factor to draw the simulation's previous and current
    // states with, from the clock's `alpha`: once the game stops flying the
    // simulation no longer steps, its two states stay as they were, and
    // only the current one is drawn (blending them with a varying alpha
    // would move the plane back and forth, and the play time with it).
    [[nodiscard]] f32 blend_alpha(f32 alpha) const noexcept {
        return current_.phase == Phase::Flying ? alpha : 1.0f;
    }

private:
    void start_game(u32 game) noexcept;
    void start_flight(sim::Command command) noexcept;
    void apply(sim::Command command) noexcept;
    void forward(sim::Command command) noexcept;
    void fly(Seconds dt) noexcept;
    void judge(const sim::Contact& contact) noexcept;
    void bump(const sim::Contact* contact) noexcept;
    void follow_chase(Seconds now) noexcept;
    void after_end_chase(Seconds dt) noexcept;
    void end(Ending ending, const sim::Contact* contact) noexcept;
    void collect() noexcept;

    u64                    first_seed_;
    sim::FlightSettings    flight_;
    sim::Environment       environment_;
    world::World*          world_ = nullptr; // not owned
    sim::CollisionSettings collision_;
    RulesSettings          settings_;
    f64                    start_distance_;
    Seconds                start_time_;
    sim::Simulation        simulation_; // this game's, replaced at each new game
    GameState              previous_;
    GameState              current_;
    FixedQueue<sim::TimedCommand, kMaxPendingGameCommands> commands_;
    bool                                                   bump_pending_  = false; // bump_now()
    bool                                                   crash_pending_ = false; // crash_now()
};

// Where the chase is while flying, `now` on the simulation's play time:
// Absent before any bump, then from the last one (`last_bump_time`)
// Arriving, Present until bump_window, Leaving, Absent. `time`: how long it
// has been in that phase.
struct ChaseAt {
    Chase   chase = Chase::Absent;
    Seconds time  = 0.0;
};
[[nodiscard]] ChaseAt chase_at(u32 bumps, Seconds last_bump_time, Seconds now,
                               const RulesSettings& settings) noexcept;

// How coins are taken in `state` (C11: C25's extension point).
[[nodiscard]] CoinPickup coin_pickup(const GameState&     state,
                                     const RulesSettings& settings) noexcept;

// English names, for logs.
[[nodiscard]] std::string_view name(Phase phase) noexcept;
[[nodiscard]] std::string_view name(Ending ending) noexcept;
[[nodiscard]] std::string_view name(Chase chase) noexcept;

} // namespace g2t::rules
