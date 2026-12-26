#pragma once

#include <g2t/progress/progress.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/save/saves.hpp>
#include <g2t/world/world.hpp>

#include <optional>

namespace g2t::app {

// The progression's link to the app (C14 T2): the save's documents in,
// the games out. Writes only at the end of a game and when a setting is
// changed (decision 4; and once to replace C17's switches, C32), plus the
// very first departure (C42), never in
// a frame where nothing happens: the save (save::Saves) then writes at most
// every 3 s, at once in the background.
//
//     interface.set_settings(progress.settings());   // at start-up
//     progress.prepare(world);                        // before the first game
//     game.step(kStep); progress.step(game);          // after each step
//     progress.keep_settings(interface.settings());   // each frame
class GameProgress {
public:
    // `saves` (loaded) must outlive it.
    explicit GameProgress(save::Saves& saves) noexcept : saves_(&saves) {}

    // An assisted game in an explicit test directory must remain local
    // even after a later restart with no debug options.
    void assisted() noexcept { assisted_ = true; }

    // The settings as they were left (C32: the volumes, the quality; the
    // top volumes and Auto when the save has none).
    [[nodiscard]] progress::PlayerSettings settings() const noexcept;
    // The interface's settings, each frame: written when they differ from
    // the save's (one was changed, or the old switches are still there).
    // Allocates only then.
    void keep_settings(const progress::PlayerSettings& settings);

    // Gives the world the obstacle types the player has met (decision 5):
    // never presented again. Before the first game; the games then pass
    // theirs on (rules::Game).
    void prepare(world::World& world) const noexcept;

    // True once per profile. Flush before take-off so quitting during the
    // tutorial never offers it again, even before a game was scored.
    [[nodiscard]] bool first_departure();

    // After each step: a game that has just finished (or been abandoned) is
    // recorded in the profile (allocates then, never otherwise).
    // Only an actual end, never an abandon or a debug run, can be ranked.
    std::optional<progress::FinishedGame> step(const rules::Game& game);

    // The player leaves the game (platform::Lifecycle::Closing: the tab or
    // the app closed): the game under way, if it has taken off, counts as
    // abandoned (C14, option B), once; flush the save right after. Should
    // the game go on after all (a page back from the browser's cache), its
    // later end is not counted again.
    void close(const rules::Game& game);

    // The last finished game's outcome, if any since the start: its score
    // against the record (T4).
    [[nodiscard]] const std::optional<progress::Outcome>& last() const noexcept { return last_; }
    // What the profile shows now (T3).
    [[nodiscard]] progress::Standing standing() const noexcept;

private:
    void count(const progress::FinishedGame& finished, u32 game);

    save::Saves*                     saves_;
    bool                             assisted_ = false;
    std::optional<progress::Outcome> last_;
    std::optional<u32>               left_game_; // counted when the player left (close())
};

} // namespace g2t::app
