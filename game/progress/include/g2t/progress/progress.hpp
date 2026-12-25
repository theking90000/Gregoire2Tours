#pragma once

#include <g2t/core/types.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/save/documents.hpp>
#include <g2t/world/segment.hpp>

#include <array>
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
// A first departure also counts when interrupted before a game can be recorded.
inline constexpr std::string_view kDeparted     = "departed";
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

// The settings' keys (C32): the music's and the effects' levels (whole
// numbers, 0 to kTopVolume), the graphics' quality (a word: name()).
inline constexpr std::string_view kMusicLevel   = "music_level";
inline constexpr std::string_view kEffectsLevel = "effects_level";
inline constexpr std::string_view kQuality      = "quality";
// Before C32, this device's switches (C17): read when the levels are not
// there (on: kTopVolume, off: 0), erased when they are written.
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

// Makes the balance `coins` (C33 T5, the trial option --coins=): the
// coins earned, or spent, on `device` grow by the difference. A trial's
// only: the app keeps such a save off the device (unfair_option).
void set_balance(save::Profile& profile, std::string_view device, u64 coins);

// The obstacle types the profile has met (world::World::set_known_types);
// names it does not know (a newer game's) are left out.
[[nodiscard]] world::ObstacleTypes met_types(const save::Profile& profile) noexcept;

// The settings of this device (C32): the volumes of the music and of the
// effects, 0 (off) to kTopVolume (the game's own level), and the graphics'
// quality: Auto (chosen for the device, lowered when it struggles: C20) or
// the player's choice.
inline constexpr u8 kTopVolume = 5;

enum class QualityChoice : u8 { Auto, High, Medium, Low };
inline constexpr std::array kQualityChoices{
    QualityChoice::Auto,
    QualityChoice::High,
    QualityChoice::Medium,
    QualityChoice::Low,
};

// "auto", "high", "medium", "low": the setting's word.
[[nodiscard]] std::string_view             name(QualityChoice quality) noexcept;
[[nodiscard]] std::optional<QualityChoice> parse_quality_choice(std::string_view text) noexcept;

struct PlayerSettings {
    u8            music   = kTopVolume;
    u8            effects = kTopVolume;
    QualityChoice quality = QualityChoice::Auto;

    friend constexpr bool operator==(const PlayerSettings&,
                                     const PlayerSettings&) noexcept = default;
};

// The settings as the document holds them (decision 10): a level absent,
// not a whole number or out of 0 to kTopVolume is the old switch's (on:
// kTopVolume, off: 0), or kTopVolume without one; a quality that is not a
// known word is Auto. Never allocates.
[[nodiscard]] PlayerSettings player_settings(const save::Settings& settings) noexcept;

// Whether set_player_settings() would change the document: a value that
// differs from what it holds (an absent key holds the default), or an old
// switch still there. Never allocates.
[[nodiscard]] bool settings_differ(const save::Settings& settings,
                                   const PlayerSettings& wanted) noexcept;
// Writes what differs, and erases the old switches (the levels replace
// them). True when something changed.
bool set_player_settings(save::Settings& settings, const PlayerSettings& wanted);

} // namespace g2t::progress
