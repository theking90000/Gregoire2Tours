#pragma once

#include <g2t/core/calendar.hpp>
#include <g2t/core/types.hpp>
#include <g2t/platform/file.hpp>
#include <g2t/progress/missions.hpp>
#include <g2t/save/saves.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/missions_screen.hpp>

#include <optional>

namespace g2t::app {

// The missions' link to the app (C31): the book of missions (assets/
// progress/missions.json, read once), the player's series from the profile,
// the daily challenge of the day (the device's, or --day='s), and what the
// screens show of them.
//
//     missions.load(files);                     // each frame, until it is in
//     missions.update(flow.screen());           // each frame: the day read as the screen opens
//     records.missions = missions.frame();      // the missions' screen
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

    // What the missions' screen shows: the series now, its missions from
    // the profile (« en une partie »: from 0; « au total »: their count so
    // far), the day's challenge. Not ready before the book is read.
    [[nodiscard]] view::MissionsFrame frame() const noexcept;
    // The score's permanent multiplier now (0 before the book is read).
    [[nodiscard]] u32 multiplier() const noexcept;
    // The day of the challenge shown (today, or --day='s).
    [[nodiscard]] Day day() const noexcept;

private:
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
};

} // namespace g2t::app
