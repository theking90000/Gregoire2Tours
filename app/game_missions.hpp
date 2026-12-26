#pragma once

#include <g2t/core/calendar.hpp>
#include <g2t/core/types.hpp>
#include <g2t/platform/file.hpp>
#include <g2t/progress/missions.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/save/saves.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/mission_banner.hpp>
#include <g2t/view/missions_screen.hpp>
#include <g2t/view/over_screen.hpp>
#include <g2t/view/pause_screen.hpp>

#include "game_flow.hpp"

#include <array>
#include <optional>
#include <span>
#include <string>

namespace g2t::app {

// The missions' link to the app (C31): the book of missions (assets/
// progress/missions.json, read once), the player's series from the profile,
// the daily challenge of the day (the device's, or --day='s), and what the
// screens show of them.
//
//     missions.load(files);                     // each frame, until it is in
//     missions.update(flow.screen());           // each frame: the day read as the screen opens
//     missions.launch(flow.take_launch(), game); // the challenge's world, before the steps
//     game.step(kStep); missions.step(game);    // after each step (next to GameProgress)
//     records.missions = missions.frame();      // the screens: frame(), pause(), over(), fresh()
//     missions.clear_fresh();                   // once the frame is drawn
//
// The games count in the save's profile (C14: at their end, never in
// between); a profile that cannot be written (read-only, C30) counts in
// memory for the session. The score's permanent multiplier goes to the
// rules (rules::Game::set_score_base): a series ended counts from the next
// game (decision 7).
class GameMissions {
public:
    // `saves` (loaded) must outlive it. `day`: the challenge's day instead
    // of the device's (--day=, ?day=).
    explicit GameMissions(save::Saves& saves, std::optional<Day> day = std::nullopt) noexcept
        : saves_(&saves), forced_day_(day) {}

    // Reads the book (once; call each frame).
    void               load(platform::FileLoader& files);
    [[nodiscard]] bool ready() const noexcept { return book_.has_value(); }
    // The book from its text (load's, and the tests'): false, logged, when
    // it cannot be read.
    bool read(std::string_view json);

    // Once a frame: the day is read as the missions' screen opens (the
    // device's clock, not every frame).
    void update(view::GameScreen screen);

    // Called only between flights, never resetting an active run.
    void profile_changed(rules::Game& game);

    // What the missions' screen shows: the series now, its missions from
    // the profile (« en une partie »: from 0; « au total »: their count so
    // far), the day's challenge. Not ready before the book is read.
    [[nodiscard]] view::MissionsFrame frame() const noexcept;
    // The score's permanent multiplier now (0 before the book is read).
    [[nodiscard]] u32 multiplier() const noexcept;
    // The day of the challenge shown (today, or --day='s).
    [[nodiscard]] Day day() const noexcept;

    // The game the screens have just launched (GameFlow::take_launch),
    // before the steps: « Jouer le défi » plays the day's world
    // (rules::Game::play_seed), as does « Rejouer » after a challenge game;
    // an ordinary « Rejouer » changes nothing.
    void launch(std::optional<Launch> launch, rules::Game& game);
    // After each step: the missions counted (never allocates), those done
    // noted for the banner; a game ended (or abandoned) recorded with its
    // challenge (allocates then); the score's multiplier given to the rules.
    void step(rules::Game& game);
    // The player leaves (GameProgress::close's): the game under way counts
    // as abandoned, once.
    void close(rules::Game& game);

    // Whether the game under way is the daily challenge.
    [[nodiscard]] bool challenge_game() const noexcept;
    // What the pause shows: the missions with this game counted, the
    // challenge's goal in a challenge game (none before the book is read).
    [[nodiscard]] std::optional<view::PauseMissions> pause() const noexcept;
    // What the last game recorded did (the end screen's panel).
    [[nodiscard]] view::OverMissions over() const noexcept;
    // The missions done in flight since clear_fresh() (the banner), their
    // texts copied; and the daily challenge's goal reached in its game, if
    // it is not won yet that day (C37: `challenge`, once a game).
    [[nodiscard]] std::span<const view::BannerItem> fresh() const noexcept {
        return std::span(fresh_).first(fresh_count_);
    }
    void clear_fresh() noexcept { fresh_count_ = 0; }

private:
    // What the last game recorded did (over()).
    struct Recorded {
        std::array<std::string, progress::kSeriesSize> done;
        usize                                          done_count = 0;
        u64                                            challenge  = 0;
        u32                                            series     = 0;
        u64                                            coins      = 0;
    };

    void record(const progress::MissionBook& book, const progress::FinishedGame& finished,
                u32 game);
    void give_multiplier(rules::Game& game) noexcept;

    // The series and its missions from the profile; the day's challenge.
    void refresh(const progress::MissionBook& book);
    void read_day(const progress::MissionBook& book);

    save::Saves*                         saves_;
    std::optional<Day>                   forced_day_;
    std::optional<platform::FileRequest> request_;
    bool                                 done_ = false;
    std::optional<progress::MissionBook> book_;
    progress::MissionRun                 run_; // the current series' missions
    std::optional<progress::Challenge>   challenge_;
    view::GameScreen                     screen_ = view::GameScreen::Title;

    // The challenge played (its day's, also past midnight), in which game.
    std::optional<progress::Challenge> playing_;
    std::optional<u32>                 challenge_game_;
    std::string                        challenge_line_; // « Défi du jour : … », the pause's
    u32                                game_ = 0;       // the game under way (the last step's)
    std::optional<u32>                 left_game_;      // counted when the player left (close())
    f32                                given_ = 0.0f;   // the multiplier the rules have
    Recorded                           recorded_;
    std::optional<u32>                 met_game_; // the challenge's goal reached in it (C37)
    std::array<view::BannerItem, 4>    fresh_{};
    usize                              fresh_count_ = 0;
};

} // namespace g2t::app
