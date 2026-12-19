#pragma once

#include <g2t/core/calendar.hpp>
#include <g2t/core/types.hpp>
#include <g2t/progress/progress.hpp>
#include <g2t/rules/events.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/save/documents.hpp>
#include <g2t/world/power_ups.hpp>

#include <array>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace g2t::progress {

// The missions (C31): three goals at a time, a series; the three done, the
// score's permanent multiplier goes up a notch and the next series comes.
// And the daily challenge: the day's world and a goal, paid once a day.
// Counted from the rules' events and the games' ends: the rules never know
// the missions. No rendering, no storage: the app hands the profile in, as
// for progress.hpp and shop.hpp.

namespace keys {
// IdSet: the missions done, "<series>.<id>" ("4.coins-80"): the series'
// number keeps a drawn series' missions (decision 4) apart from the written
// ones they come from.
inline constexpr std::string_view kMissionsDone = "missions_done";
// IdSet: the series done, by number ("1", "2"…). The multiplier and the
// current series come from it (decision 8), so that a series done stays
// done if the list is rewritten later.
inline constexpr std::string_view kSeriesDone = "series_done";
// IdSet: the days whose challenge was won ("2026-12-19"), paid once each.
inline constexpr std::string_view kChallengeDays = "challenge_days";
// DeviceCounter "mission.<series>.<id>": what a mission « au total » has
// counted so far, over the games since it became current.
inline constexpr std::string_view kMissionCounter = "mission.";
} // namespace keys

// What a mission counts.
enum class Measure : u8 {
    Coins,    // coins taken (by value, as the HUD counts them)
    Distance, // metres flown
    PowerUps, // power-ups taken (Mission::power_up: only that one)
    Jumps,    // jumps
    Ducks,    // ducks (rules::EventKind::Duck)
    Escapes,  // the fighter jets shaken off (they leave and the game goes on)
    Games,    // games played (« au total » only), finished or abandoned
};
inline constexpr usize kMeasureCount = 7;

// Their names in missions.json: "coins", "distance", "power-ups", "jumps",
// "ducks", "escapes", "games".
[[nodiscard]] std::string_view       name(Measure measure) noexcept;
[[nodiscard]] std::optional<Measure> parse_measure(std::string_view text) noexcept;

// « en une partie » (counted from 0 in each game) or « au total » (added up
// from one game to the next, from the moment the mission is current).
enum class Scope : u8 { Game, Total };

// A mission as assets/progress/missions.json writes it.
struct Mission {
    std::string id;   // the save's, with its series: "coins-30"
    std::string text; // shown, with {n} for the goal and {s} for a plural's s
    Measure     measure = Measure::Coins;
    Scope       scope   = Scope::Game;
    u64         goal    = 1;
    // PowerUps only: counts this one alone (« Prenez un aimant »).
    std::optional<world::PowerUp> power_up;
    // Game only: counts only before the game's first bump (« sans heurt »).
    bool clean = false;

    friend bool operator==(const Mission&, const Mission&) = default;
};

inline constexpr usize kSeriesSize = 3;
using Series                       = std::array<Mission, kSeriesSize>;

// The file's settings (decisions 1, 4 and 5).
struct MissionSettings {
    // The multiplier: 1 + the series done, at most this (×30).
    u32 multiplier_cap = 30;
    // A series done past the cap pays this many coins instead.
    u64 coins_past_cap = 500;
    // Past the written series, series drawn from those from this one on
    // (1 for the first), their goals raised by `drawn_step` for each series
    // past the last written one, at most × `drawn_most`.
    u32 drawn_from = 1;
    f64 drawn_step = 0.0;
    f64 drawn_most = 1.0;
    // The daily challenge's coins.
    u64 challenge_reward = 250;
};

// The missions' file format (missions.json's "version").
inline constexpr u32 kMissionsVersion = 1;

// The missions' book: the written series, in order, the challenge's goals,
// the settings. Read once at start-up.
class MissionBook {
public:
    // Parses and checks the file; `source` names it in the error, which
    // points at the faulty mission: `missions.json: series[2][1] "jumps-10":
    // goal: expected a whole number above 0`.
    [[nodiscard]] static std::expected<MissionBook, std::string> parse(std::string_view json,
                                                                       std::string_view source);

    [[nodiscard]] std::span<const Series>  written() const noexcept { return written_; }
    [[nodiscard]] std::span<const Mission> challenges() const noexcept { return challenges_; }
    [[nodiscard]] const MissionSettings&   settings() const noexcept { return settings_; }

    // The series `number` (1 for the first): written, or past the last one
    // drawn from the hard ones (`drawn_from` on: three of different
    // measures, always the same for a number) with raised goals (two
    // significant digits). Allocates.
    [[nodiscard]] Series series(u32 number) const;

private:
    MissionBook() = default;

    std::vector<Series>  written_;    // never empty
    std::vector<Mission> challenges_; // never empty, « en une partie » only
    MissionSettings      settings_;
};

// The text shown for `mission`: {n} its goal (« 1 000 », distances in
// metres or kilometres: « 800 m », « 1,5 km », « 20 km »; « un » for a goal of
// 1 that is not a distance), {e} « e » after that « un » (« une fois »), {s} « s »
// when the goal is above 1. Allocates.
[[nodiscard]] std::string describe(const Mission& mission);

// The series done in a row from the first (decision 8: recomputed, never
// written). Never allocates.
[[nodiscard]] u32 series_done(const save::Profile& profile) noexcept;

// The score's permanent multiplier (decision 1): 1 + the series done, at
// most `settings.multiplier_cap`. It multiplies rules::Score::multiplier
// (×2 of the bonus included, decision 2) from the game after (decision 7):
// the app's (T5). Never allocates.
[[nodiscard]] u32 multiplier(const save::Profile&   profile,
                             const MissionSettings& settings) noexcept;

// One of the current series' missions, ready for a game: its ids and text
// made beforehand (nothing to allocate in flight).
struct Task {
    Mission     mission;
    std::string done_id;         // "4.coins-80"
    std::string counter;         // « au total »: "mission.4.coins-80"; else empty
    std::string text;            // describe(mission)
    u64         counted = 0;     // « au total »: the profile's count when it was read
    bool        done    = false; // in the profile when it was read
};

// The player's missions now: the current series (the first not done), its
// three missions and where they are, the multiplier.
struct Missions {
    u32                           series     = 1;
    u32                           multiplier = 1;
    std::array<Task, kSeriesSize> tasks;
};

// Reads them from the profile. Allocates: at start-up and after a game.
[[nodiscard]] Missions current_missions(const save::Profile& profile, const MissionBook& book);

// What a game did, counted for the missions: fixed counters, no allocation.
struct Tally {
    u64                                   coins     = 0;
    u64                                   distance  = 0; // metres, rounded
    u64                                   power_ups = 0;
    std::array<u64, world::kPowerUpCount> each{}; // power-ups, by kind
    u64                                   jumps   = 0;
    u64                                   ducks   = 0;
    u64                                   escapes = 0;
    u64                                   games   = 0; // 1 once the game is over

    [[nodiscard]] u64 of(Measure measure, std::optional<world::PowerUp> power_up) const noexcept;
};

// A game's tally: all of it, and the part before its first bump.
struct GameTally {
    u32   game = 0; // rules::GameState::game
    Tally all;
    Tally clean;

    // What `mission` counts in this game (« en une partie »), or adds to
    // its total.
    [[nodiscard]] u64 of(const Mission& mission) const noexcept {
        return (mission.clean ? clean : all).of(mission.measure, mission.power_up);
    }
};

// The missions while games are played: counts each step, says when a
// mission is done in flight (decision 7: the banner). The app, after each
// step of rules::Game:
//
//     const auto finished = progress::finished(game.previous(), game.state());
//     if (finished && finished->abandoned) { record the old game: below }
//     const MissionSlots done = run.step(game.state(), game.events());
//     if (finished && !finished->abandoned) { record this game: below }
//
//     // recording: tally = finished_tally(run.tally(), *finished);
//     //            record_missions(profile, device, run.missions(), tally, …);
//     //            run.begin(current_missions(profile, book));
//
// (an abandon is found the step the next game begins: the old game's tally
// is recorded before the new game's step resets it).
using MissionSlots = u8; // a bit per mission of the series (1 << slot)

class MissionRun {
public:
    // The missions to count (start-up, after a game recorded). A game that
    // has ended counts nothing more: the next one starts afresh.
    void begin(Missions missions);

    // After each step: `state` the rules' state after it, `events` its
    // events. A new game starts a new tally; missions are checked while
    // the game is under way (not once it has ended: its end is recorded).
    // Returns the missions done in this step, each once. Never allocates.
    MissionSlots step(const rules::GameState& state, const rules::Events& events) noexcept;

    [[nodiscard]] const Missions&  missions() const noexcept { return missions_; }
    [[nodiscard]] const GameTally& tally() const noexcept { return tally_; }
    // Where a mission is now: its count in this game, or its total so far
    // for « au total », at most its goal. Never allocates.
    [[nodiscard]] u64 progress(usize slot) const noexcept;
    // Done before this game, or in it so far.
    [[nodiscard]] bool done(usize slot) const noexcept;
    // Done in this game so far.
    [[nodiscard]] MissionSlots done_now() const noexcept { return done_now_; }

private:
    Missions     missions_;
    GameTally    tally_;
    bool         started_  = false;
    MissionSlots done_now_ = 0;
};

// The tally of a finished game, as recorded: `counted`'s (MissionRun::tally),
// with `game`'s coins and distance (the end screen's) and the game itself.
[[nodiscard]] GameTally finished_tally(const GameTally& counted, const FinishedGame& game) noexcept;

// What a finished game did to the missions (decision 7: the end screen).
struct MissionOutcome {
    MissionSlots done        = 0;     // missions done in this game (of `series`)
    u32          series      = 1;     // the series they belong to
    bool         series_done = false; // the three done: the series is over
    u32          multiplier  = 1;     // the next game's
    u64          coins       = 0;     // a series done past the cap
};

// Records a finished game's `tally` (finished_tally) for `missions` (the
// run's): the missions done, the totals counted, a series done (and its
// coins past the cap). `device`: the save's. Allocates (once a game).
MissionOutcome record_missions(save::Profile& profile, std::string_view device,
                               const Missions& missions, const GameTally& tally,
                               const MissionSettings& settings);

// The daily challenge (decision 5): the day's world (its seed) and a goal
// drawn from the book's with the same seed, its coins once a day.
struct Challenge {
    Day         day;
    u64         seed = 0; // the world's (rules::Game, world::World)
    Mission     goal;     // « en une partie »
    std::string text;     // describe(goal)
    u64         reward = 0;
};

// The day's world seed: the same for everyone on that day (no server yet:
// the local date, decision 5).
[[nodiscard]] u64 day_seed(const Day& day) noexcept;

// The challenge of `day`. Allocates.
[[nodiscard]] Challenge challenge_of(const MissionBook& book, const Day& day);

// Whether `day`'s challenge was won (paid). Never allocates.
[[nodiscard]] bool challenge_won(const save::Profile& profile, const Day& day) noexcept;

// Whether the game counted in `tally` meets the challenge's goal.
[[nodiscard]] bool meets(const Challenge& challenge, const GameTally& tally) noexcept;

// A challenge game finished (it started on `challenge.day`, also if the
// day has changed since): its goal met and the day not won yet, the day is
// won and its coins go to coins_earned on `device`. True when paid.
bool record_challenge(save::Profile& profile, std::string_view device, const Challenge& challenge,
                      const GameTally& tally);

} // namespace g2t::progress
