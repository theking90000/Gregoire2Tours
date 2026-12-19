#include "game_missions.hpp"

#include <g2t/core/log.hpp>
#include <g2t/platform/calendar.hpp>

#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>

namespace g2t::app {
namespace {

// Written by hand (C31 T2), copied as it is with the other data.
constexpr std::string_view kMissionsPath = "progress/missions.json";

static_assert(view::kMissionSlots == progress::kSeriesSize);

// A mission as the screens show it, `value` where it is.
[[nodiscard]] view::MissionLine line_of(const progress::Task& task, u64 value) noexcept {
    return {
        .text     = task.text,
        .value    = task.done ? task.mission.goal : std::min(value, task.mission.goal),
        .goal     = std::max<u64>(task.mission.goal, 1),
        .distance = task.mission.measure == progress::Measure::Distance,
        .done     = task.done,
    };
}

} // namespace

void GameMissions::load(platform::FileLoader& files) {
    if (done_) {
        return;
    }
    if (!request_) {
        request_ = files.request(kMissionsPath);
        if (!request_) {
            return; // the loader is full: next frame
        }
    }
    if (files.status(*request_) == platform::FileStatus::Pending) {
        return;
    }
    done_     = true;
    auto data = files.take(*request_);
    if (!data) {
        log::warning("missions: none: {}", data.error().message());
        return;
    }
    std::string json(data->size(), '\0');
    std::memcpy(json.data(), data->data(), data->size());
    static_cast<void>(read(json));
}

bool GameMissions::read(std::string_view json) {
    auto book = progress::MissionBook::parse(json, kMissionsPath);
    if (!book) {
        log::warning("missions: none: {}", book.error());
        return false;
    }
    const progress::MissionBook& read = book_.emplace(std::move(*book));
    read_day(read);
    refresh(read);
    const progress::Missions& missions = run_.missions();
    log::info("missions: series {} (x{}), {} written", missions.series, missions.multiplier,
              read.written().size());
    return true;
}

void GameMissions::update(view::GameScreen screen) {
    if (screen == view::GameScreen::Missions && screen_ != view::GameScreen::Missions && book_) {
        read_day(*book_); // a new day since the last visit: its challenge
    }
    screen_ = screen;
}

void GameMissions::read_day(const progress::MissionBook& book) {
    const Day day = forced_day_.value_or(platform::today());
    if (challenge_ && challenge_->day == day) {
        return;
    }
    challenge_ = progress::challenge_of(book, day);
    log::info("missions: the challenge of {}: {} (world {:#x})", format_day(day).view(),
              challenge_->text, challenge_->seed);
}

void GameMissions::refresh(const progress::MissionBook& book) {
    run_.begin(progress::current_missions(saves_->profile(), book));
}

Day GameMissions::day() const noexcept {
    return challenge_ ? challenge_->day : forced_day_.value_or(Day{});
}

u32 GameMissions::multiplier() const noexcept {
    return book_ ? run_.missions().multiplier : 0;
}

view::MissionsFrame GameMissions::frame() const noexcept {
    view::MissionsFrame frame;
    if (!book_ || !challenge_) {
        return frame;
    }
    const progress::Missions&        missions = run_.missions();
    const progress::MissionSettings& settings = book_->settings();
    frame.ready                               = true;
    frame.series                              = missions.series;
    frame.multiplier                          = missions.multiplier;
    frame.cap                                 = settings.multiplier_cap;
    frame.coins_past_cap                      = settings.coins_past_cap;
    for (usize slot = 0; slot < frame.missions.size(); ++slot) {
        const progress::Task& task = missions.tasks.at(slot);
        // Between games « en une partie » starts from nothing.
        frame.missions.at(slot) =
            line_of(task, task.mission.scope == progress::Scope::Total ? task.counted : 0);
    }
    frame.challenge = {
        .day    = challenge_->day,
        .text   = challenge_->text,
        .reward = challenge_->reward,
        .won    = progress::challenge_won(saves_->profile(), challenge_->day),
    };
    return frame;
}

} // namespace g2t::app
