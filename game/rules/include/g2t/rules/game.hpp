#pragma once

#include <g2t/core/fixed_queue.hpp>
#include <g2t/core/types.hpp>
#include <g2t/rules/events.hpp>
#include <g2t/sim/collision.hpp>
#include <g2t/sim/command.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/world/world.hpp>

#include <array>
#include <optional>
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
    // Coins taken less than this apart are one row (C17: the sound climbs a
    // note at each, Event::rank). Coins of a row are 40 m apart, 0.15 to
    // 0.27 s at the plane's speeds (the afterburner's too); rows are further.
    Seconds row_gap = 0.45;
};

// How coins are taken at a moment of the game: the one place the
// power-ups of C25 change. The magnet widens the capture volume over the
// three lanes (`attract`: a coin taken by it alone flies to the plane);
// the x2 doubles the score, not the coins (decision 4).
struct CoinPickup {
    Box                capture;
    u32                value = 1;
    std::optional<Box> attract; // the magnet's, while it acts
};

// One permanent level per power-up (C43), in world::PowerUp order.
inline constexpr usize kPowerUpLevels = 6;
using PowerUpLevels                   = std::array<u32, world::kPowerUpCount>;

// The power-ups (C25): taken like the coins, by a volume around the plane
// (decision 6), each acting for its duration; taking one that acts again
// gives it its full duration back (decision 4), different ones act
// together. In data, like the coins'.
struct PowerUpRules {
    // Seconds each lasts, by level (1 to 6), in world::PowerUp's order:
    // afterburner, magnet, x2, super-jump, shield (the shield: at most,
    // unless it absorbs a shock first).
    std::array<std::array<Seconds, kPowerUpLevels>, world::kPowerUpCount> durations = {
        {
            {12, 14, 16, 18, 20, 22},
            {20, 22, 26, 32, 40, 50},
            {20, 22, 26, 32, 40, 50},
            {20, 22, 26, 32, 40, 50},
            {30, 32, 36, 42, 50, 60},
        },
    };
    PowerUpLevels levels{1, 1, 1, 1, 1};
    // Around the plane's centre, like the coins': a power-up is 10 m (the
    // coin 8 m).
    Box capture{.min = {-16.0f, -CoinRules::kCoinsBelowAny, -25.0f}, .max = {16.0f, 14.0f, 27.0f}};
    // The magnet's volume for the coins: the three lanes from any of them
    // (two lane spacings, 92 m, and the coins' reach), up to a roof's coins
    // over the floor (44 m), and further ahead, so that they fly in.
    Box magnet{.min = {-110.0f, -CoinRules::kCoinsBelowAny, -24.0f}, .max = {110.0f, 52.0f, 90.0f}};
    // The x2's multiplier of the score.
    f32 multiplier = 2.0f;
    // The super-jump (decision 4): a jump this much higher and longer. The
    // plain jump tops at 27 m over the surface, the plane's belly 6.5 m
    // under its centre short of a roof (44 m); 1.6 times higher it clears it
    // by about 10 m.
    sim::JumpBoost super_jump{.height = 1.6f, .time = 1.25f};
    // The shield (decision 8): a shock absorbed leaves the plane
    // untouchable this long (through what it ran into).
    Seconds shield_grace = 1.0;
    // The afterburner (decision 9): the plane soars over everything
    // (sim::FlightSettings::soar_height), untouchable, the jets falling
    // back; coins wait up there (world::SkyCoins), one every
    // `sky_coin_spacing` metres from when it is up to when it starts down;
    // back on the surface, it stays untouchable `landing_grace` seconds: it
    // never lands in anything.
    Seconds landing_grace = 1.0;
    // Up there, the plane flies this many times faster (the user's wish
    // of 2026-12-13: "2×, 3× plus vite, ou encore plus"), eased in along
    // the climb and back out along the descent (sim::Flight::soar_share):
    // it lands at its usual speed.
    f32 soar_speed = 3.0f;
    // At that speed, a coin every 120 m: 0.15 to 0.2 s apart, the time to
    // change lanes between two lines (the plane's centre takes 0.2 s).
    f32 sky_coin_spacing = 120.0f;
    // While the afterburner flies the plane (up, there, down: sim::Soar),
    // the capture volumes reach this far under its centre, no further: up
    // there, it takes the coins up there only, never the coins or the
    // power-ups of its lane on the ground, 250 m under it (the user's wish
    // of 2026-12-13, C25 T6); climbing and coming down, what it passes near
    // the surface. As deep as a jump over a line of coins is high.
    f32 soar_reach = 30.0f;
    // A debug tool (decision 11, `--bonus=`): every game starts with
    // these (world::power_up_bit), 0 for none.
    world::PowerUps start = 0;

    [[nodiscard]] Seconds duration(world::PowerUp power_up, u32 level) const noexcept;
    [[nodiscard]] Seconds duration(world::PowerUp power_up) const noexcept {
        return duration(power_up, levels.at(static_cast<usize>(power_up)));
    }
};

// Everything that shapes the rules, in data (to tune live: C19). Starting
// values, to tune at the pause (C06, decisions 4, 5 and the design's §8).
struct RulesSettings {
    // A front contact holds the plane this long before it is a crash: an
    // order given in that time that gets it clear is forgiven (§8), as a
    // light bump (C25, decision 22: slowed down, the jets, the shield takes
    // it), never as nothing.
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
    // The power-ups (C25).
    PowerUpRules power_ups{};
    // The emergency carpet (C46), in seconds of unassisted flight.
    Seconds carpet_duration = 15.0;

    // The score (C12, T5): points for each metre flown at x1. One per metre
    // ran far too fast (150 to 275 a second); 0.1 gives 15 to 28 (the
    // user's choice). The multiplier still applies on top.
    f64 points_per_metre = 0.1;
};

// The score (decision 7): each metre flown, times the points per metre
// (RulesSettings::points_per_metre, copied at each game), times the
// multiplier it was flown at, which missions (C15) and power-ups (C25: the
// x2) raise: the HUD shows "x1", "x2". The coins are counted apart
// (GameState::coins, C11 decision 5).
struct Score {
    f64 distance         = 0.0; // metres flown this game
    f64 points_per_metre = 1.0; // the rules' (RulesSettings), set by each game
    f32 multiplier       = 1.0f;
    // The multiplier without the power-ups: the app's (C31: the missions'
    // permanent one, which the x2 multiplies), set by each game.
    f32 base   = 1.0f;
    f64 earned = 0.0; // the points of the metres flown so far

    [[nodiscard]] f64 points() const noexcept { return earned; }
    // Flown on to `to` metres at the multiplier of now.
    constexpr void fly_to(f64 to) noexcept {
        earned += (to - distance) * points_per_metre * static_cast<f64>(multiplier);
        distance = to;
    }
};

// What the power-ups do in a game (C25): the seconds each has left (0: it
// does not act), in world::PowerUp's order.
using PowerUpTimes = std::array<Seconds, world::kPowerUpCount>;

// Only the active carpet belongs to the flight. Its stock survives a replay.
struct Carpet {
    Seconds left  = 0.0;  // positive while deployed, frozen while soaring
    Seconds broke = -1.0; // play time of a rescue, never set on expiry
};

// Supplied by the app. A request can still fail (no stock or credit).
class CarpetSupply {
public:
    virtual ~CarpetSupply()                  = default;
    [[nodiscard]] virtual bool take_carpet() = 0;

protected:
    CarpetSupply()                               = default;
    CarpetSupply(const CarpetSupply&)            = default;
    CarpetSupply(CarpetSupply&&)                 = default;
    CarpetSupply& operator=(const CarpetSupply&) = default;
    CarpetSupply& operator=(CarpetSupply&&)      = default;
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
    // (a crash at grace_time), front contacts forgiven this game (each
    // also a bump, C25 decision 22).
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
    // The row of coins being taken (C17): the last one's rank and play
    // time (-1: none yet this game).
    u16     coin_rank      = 0;
    Seconds last_coin_time = -1.0;

    // The power-ups (C25): the seconds each has left (on the play time),
    // those taken (the view pops them). Like the coins, none taken during a
    // crash or the capture.
    PowerUpTimes         power_ups{};
    world::TakenPowerUps taken_power_ups;
    // The shield's shock absorbed (decision 8): the plane goes through
    // anything until `untouchable_until` (play time); when it broke (the
    // view bursts its ring), -1 if it has not.
    Seconds untouchable_until = -1.0;
    Seconds shield_broke      = -1.0;
    Carpet  carpet{};
    // The super-jump boosts the flight's jumps (on the ground only: a jump
    // keeps the gravity it took off with).
    bool jump_boosted = false;
    // The afterburner's coins up there (the last afterburner's, until the
    // next one).
    world::SkyCoins sky_coins;

    // The obstacle types met this game (C14): those of the world's segments
    // the plane has reached (world::World::met_types); none without a world.
    world::ObstacleTypes met = 0;

    [[nodiscard]] bool acts(world::PowerUp power_up) const noexcept {
        return power_ups.at(static_cast<usize>(power_up)) > 0.0;
    }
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
    // outlive the game. The types a game met are known to the next ones
    // (C14, decision 5: world::World::set_known_types, never presented
    // again); those known before come from the world as it is given.
    Game(u64 seed, const sim::FlightSettings& flight, world::World& world,
         const sim::CollisionSettings& collision, const RulesSettings& settings,
         f64 start_distance = 0.0, Seconds start_time = 0.0);

    // Queues a command for the first step that ends at or after its time;
    // read in the light of the phase at that step. Returns false, dropping
    // it, when kMaxPendingGameCommands are already waiting.
    [[nodiscard]] bool push(sim::TimedCommand command) noexcept;

    // At most one carpet is requested per step, only after accepting the
    // command, before judging contacts. No supply means no deployment.
    void step(Seconds dt, CarpetSupply* supply = nullptr) noexcept;

    // A debug tool (C19, C10's `B` key and `--bump-at=`): a bump as if the
    // plane had knocked something, at the next step it flies (unpaused).
    // Counted like any bump, also when invincible (then a second close
    // bump only starts the window again). Ignored unless the game flies.
    void bump_now() noexcept;

    // A debug tool (C18's `--crash-at=`): a crash as if the plane had run
    // into something, at the next step it flies (unpaused), also when
    // invincible. Ignored unless the game flies.
    void crash_now() noexcept;

    // The score's multiplier without the power-ups (C31: the missions'
    // permanent one; the x2 multiplies it): from the next game on, at once
    // while this one has not flown yet (Ready, TakingOff). 1 at first.
    void set_score_base(f32 base) noexcept;

    // A paid activation at the end of this flight step, before listeners
    // read its events. Same effect as a pickup, no change to the world.
    void activate(world::PowerUp power_up) noexcept;

    // Before departure, including a replay and the daily challenge (C43).
    void set_power_up_levels(const PowerUpLevels& levels) noexcept {
        settings_.power_ups.levels = levels;
    }

    // The next game's world: `seed` instead of the usual one, once (C31: the
    // daily challenge's); at once while this game still waits (Ready: it
    // starts again on that seed, its index unchanged).
    void play_seed(u64 seed) noexcept;

    [[nodiscard]] const GameState& state() const noexcept { return current_; }
    // The game stands still, paused by the player or by a focus loss: the
    // simulation while flying, the rules during the crash.
    [[nodiscard]] bool paused() const noexcept {
        return current_.phase == Phase::Flying ? simulation_.current().paused : current_.paused;
    }
    [[nodiscard]] bool can_deploy_carpet() const noexcept {
        return current_.phase == Phase::Flying && !paused() && current_.carpet.left <= 0.0 &&
               simulation_.current().flight.soar == sim::Soar::None;
    }
    [[nodiscard]] const GameState& previous() const noexcept { return previous_; }
    // What happened during the last step (C17), in order; emptied by the
    // next step.
    [[nodiscard]] const Events&          events() const noexcept { return events_; }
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
    void fly(Seconds dt, CarpetSupply* request) noexcept;
    void judge(const sim::Contact& contact) noexcept;
    // `contact`: what was hit; null for a debug bump, or a forgiven front
    // contact (`forgiven`, C25 decision 22).
    void bump(const sim::Contact* contact, bool forgiven = false) noexcept;
    void follow_chase(Seconds now) noexcept;
    void after_end_chase(Seconds dt) noexcept;
    void end(Ending ending, const sim::Contact* contact) noexcept;
    void collect() noexcept;
    void collect_power_ups(Seconds time) noexcept;
    // Counts the power-ups down by `dt` played, and sets what they do for
    // the next step: the multiplier, the jumps.
    void run_power_ups(Seconds dt) noexcept;
    void apply_power_ups() noexcept;
    // The afterburner (decision 9): up, or more time up there.
    void soar(Seconds now) noexcept;
    void collect_sky_coins(const CoinPickup& pickup, Vec3d from, Vec3 motion,
                           Seconds time) noexcept;
    // A shield or a grace period takes even a light bump. Only a fatal
    // contact still pending after that can break the carpet.
    [[nodiscard]] bool absorbed(const sim::Contact* contact) noexcept;
    [[nodiscard]] bool rescued(const sim::Contact* contact) noexcept;
    void               pass_through(const sim::Contact* contact) noexcept;
    // An event where the plane is (`x` its own unless given).
    void emit(Event event) noexcept;
    void emit_moves(const sim::State& state) noexcept;
    void take_coin(f32 x, Seconds time, bool attracted) noexcept;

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
    f32                                                    score_base_ = 1.0f; // set_score_base()
    std::optional<u64>                                     next_seed_;         // play_seed()
    Events                                                 events_;
};

// The fighter jets are with the plane (C17: the music's chase layer follows
// it): coming, escorting, or closing in for the capture.
[[nodiscard]] constexpr bool jets_present(const GameState& state) noexcept {
    return state.chase == Chase::Arriving || state.chase == Chase::Present ||
           state.chase == Chase::Capture;
}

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

// How coins are taken in `state` (C11: C25's extension point), the plane
// flying `soar` (the afterburner's: a volume reaching PowerUpRules::
// soar_reach under the plane only).
[[nodiscard]] CoinPickup coin_pickup(const GameState& state, const RulesSettings& settings,
                                     sim::Soar soar = sim::Soar::None) noexcept;
// The volume power-ups are taken by, the plane flying `soar` (as the
// coins').
[[nodiscard]] Box power_up_capture(const RulesSettings& settings,
                                   sim::Soar            soar = sim::Soar::None) noexcept;

// English names, for logs.
[[nodiscard]] std::string_view name(Phase phase) noexcept;
[[nodiscard]] std::string_view name(Ending ending) noexcept;
[[nodiscard]] std::string_view name(Chase chase) noexcept;

} // namespace g2t::rules
