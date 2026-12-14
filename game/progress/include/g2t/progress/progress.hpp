#pragma once

#include <g2t/core/types.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/save/documents.hpp>
#include <g2t/world/segment.hpp>

#include <optional>
#include <string_view>

namespace g2t::progress {

// The player's progression (C14): what the save's documents hold (their
// keys), what a finished game changes in the profile, and what the profile
// shows. No rendering, no storage: the app hands the documents in
// (save::Saves::change_profile) and the values out to the screens.

// The profile's keys (C30's four kinds of fields, by merge rule).
namespace keys {
// Highest: the record is the score, in points (decision 2); the longest
// flight is kept too, not shown yet.
inline constexpr std::string_view kBestScore    = "best_score";
inline constexpr std::string_view kBestDistance = "best_distance"; // metres
// DeviceCounter: coins earned (each game's, decision 3) and spent (C15);
// the balance is earned minus spent.
inline constexpr std::string_view kCoinsEarned = "coins_earned";
inline constexpr std::string_view kCoinsSpent  = "coins_spent";
// DeviceCounter: the statistics (decision 9), shown nowhere yet.
inline constexpr std::string_view kGames      = "games";       // finished or abandoned
inline constexpr std::string_view kDistance   = "distance";    // metres flown, all games
inline constexpr std::string_view kCoinsTaken = "coins_taken"; // coins taken, all games
inline constexpr std::string_view kCrashes    = "crashes";     // games ended by a crash or the jets
// IdSet: the obstacle types the player has met (world::name: "crane"…),
// never presented again (decision 5).
inline constexpr std::string_view kMetObstacles = "met_obstacles";

// The settings' keys: this device's switches (C17), on when absent.
inline constexpr std::string_view kMusic   = "music";
inline constexpr std::string_view kEffects = "effects";
} // namespace keys

// A game as the progression counts it, once it is over.
struct FinishedGame {
    u64                  score     = 0; // points, rounded as the screens show them
    u64                  distance  = 0; // metres, rounded
    u32                  coins     = 0;
    bool                 abandoned = false; // given up (the pause menu): counted all the same
    world::ObstacleTypes met       = 0;
};

// The game that has just finished between two states of a rules::Game
// (`before`: previous(), `after`: state(), after each step), if one has:
//
// - it ended (a crash, the jets' capture): the step it stopped flying,
//   with what `after` holds (nothing is gained while the crash plays out);
// - it was abandoned while it flew or its crash played out (decision 4:
//   it counts, its coins are kept), with what `before` holds (the step
//   started the next game). Given up before it flew (on the runway, during
//   the take-off) it is no game: nothing was flown.
//
// A game is counted once: an abandon after its end (the pause during the
// crash, « Rejouer » on the end screen) is not counted again. Never
// allocates.
[[nodiscard]] std::optional<FinishedGame> finished(const rules::GameState& before,
                                                   const rules::GameState& after) noexcept;

// The game under way when the player leaves the game (C14, the user's
// option B: the tab or the app closed, platform::Lifecycle::Closing), if
// it counts: like an abandon from the pause, only once the plane has taken
// off and before the game has ended (an ended game was counted then).
// `state`: the game's state(). Never allocates. Going to the background
// counts nothing: the player may come back and fly on.
[[nodiscard]] std::optional<FinishedGame> left(const rules::GameState& state) noexcept;

// What a finished game did to the profile: for the end screen (T4).
struct Outcome {
    u64  score         = 0;
    u64  previous_best = 0;     // the record before this game (0: none yet)
    bool new_best      = false; // the score beats it (never with 0 points)
    bool first_game    = false; // no game was counted before it (on any device)
};

// Records `game` in `profile` (decision 4): the records, the coins earned,
// the statistics, the types met; `device` is the save's (counters are kept
// per device). Allocates: once a game, never in a frame of play.
Outcome record(save::Profile& profile, std::string_view device, const FinishedGame& game);

// What the profile shows (T3, the title's top bar): 0 when nothing has
// been played.
struct Standing {
    u64 best_score    = 0;
    u64 best_distance = 0;
    u64 coins         = 0; // the balance: earned minus spent, never below 0
    u64 games         = 0;
};

[[nodiscard]] Standing standing(const save::Profile& profile) noexcept;

// The obstacle types the profile has met (world::World::set_known_types);
// names it does not know (a newer game's) are left out.
[[nodiscard]] world::ObstacleTypes met_types(const save::Profile& profile) noexcept;

// The sound switches of the settings (C17's music and effects; on when
// absent), and their change: only what differs is set (nothing to write
// otherwise). True when something changed.
struct SoundSettings {
    bool music   = true;
    bool effects = true;

    friend constexpr bool operator==(const SoundSettings&, const SoundSettings&) noexcept = default;
};

[[nodiscard]] SoundSettings sound(const save::Settings& settings) noexcept;
bool                        set_sound(save::Settings& settings, const SoundSettings& sound);

} // namespace g2t::progress
