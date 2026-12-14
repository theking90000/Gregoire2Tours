#pragma once

#include <g2t/progress/progress.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/save/saves.hpp>
#include <g2t/view/settings_screen.hpp>
#include <g2t/world/world.hpp>

#include <optional>

namespace g2t::app {

// The progression's link to the app (C14 T2): the save's documents in,
// the games out. Writes only at the end of a game and when a switch is
// flipped (decision 4), never in a frame where nothing happens: the save
// (save::Saves) then writes at most every 3 s, at once in the background.
//
//     interface.set_switches(progress.switches());   // at start-up
//     progress.prepare(world);                        // before the first game
//     game.step(kStep); progress.step(game);          // after each step
//     progress.keep_switches(interface.switches());   // each frame
class GameProgress {
public:
    // `saves` (loaded) must outlive it.
    explicit GameProgress(save::Saves& saves) noexcept : saves_(&saves) {}

    // The switches as they were left (C17's « Pour C14 »): on when the
    // settings have none.
    [[nodiscard]] view::SoundSwitches switches() const noexcept;
    // The interface's switches, each frame: written when they differ from
    // the settings' (a switch was flipped). Allocates only then.
    void keep_switches(const view::SoundSwitches& switches);

    // Gives the world the obstacle types the player has met (decision 5):
    // never presented again. Before the first game; the games then pass
    // theirs on (rules::Game).
    void prepare(world::World& world) const noexcept;

    // After each step: a game that has just finished (or been abandoned) is
    // recorded in the profile (allocates then, never otherwise).
    void step(const rules::Game& game);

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
    std::optional<progress::Outcome> last_;
    std::optional<u32>               left_game_; // counted when the player left (close())
};

} // namespace g2t::app
