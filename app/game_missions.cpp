#include "game_missions.hpp"

#include <g2t/core/log.hpp>
#include <g2t/platform/calendar.hpp>
#include <g2t/progress/progress.hpp>
#include <g2t/view/menu_style.hpp>

#include <algorithm>
#include <cstring>
#include <format>
#include <string>
#include <string_view>

namespace g2t::app {
namespace {

// Written by hand (C31 T2), copied as it is with the other data.
constexpr std::string_view kMissionsPath = "progress/missions.json";

static_assert(view::kMissionSlots == progress::kSeriesSize);

// A mission as the screens show it, `value` where it is.
[[nodiscard]] view::MissionLine line_of(const progress::Mission& mission, std::string_view text,
                                        u64 value, bool done) noexcept {
    return {
        .text     = text,
        .value    = done ? mission.goal : std::min(value, mission.goal),
        .goal     = std::max<u64>(mission.goal, 1),
        .distance = mission.measure == progress::Measure::Distance,
        .done     = done,
    };
}

[[nodiscard]] view::MissionLine line_of(const progress::Task& task, u64 value) noexcept {
    return line_of(task.mission, task.text, value, task.done);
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

void GameMissions::profile_changed(rules::Game& game) {
    if (book_) {
        refresh(*book_);
        give_multiplier(game);
    }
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

void GameMissions::launch(std::optional<Launch> launch, rules::Game& game) {
    if (!launch || *launch == Launch::Start || !book_) {
        return;
    }
    const rules::GameState& state = game.state();
    if (*launch == Launch::Challenge) {
        read_day(*book_); // today's, read as it is played
        if (challenge_) {
            const progress::Challenge& today = *challenge_;
            playing_                         = today;
            challenge_line_ =
                std::format("{} : {}", view::kMenuStyle.missions.challenge.title, today.text);
        }
    } else if (challenge_game_ != state.game) {
        return; // « Rejouer » after an ordinary game
    }
    if (!playing_) {
        return;
    }
    const progress::Challenge& played = *playing_;
    // The game waiting starts again on the day's world; else (« Rejouer »)
    // the next one, which the abandon starts.
    const u32 index = state.phase == rules::Phase::Ready ? state.game : state.game + 1;
    game.play_seed(played.seed);
    challenge_game_ = index;
    log::info("missions: game {} is the challenge of {}", index + 1, format_day(played.day).view());
}

void GameMissions::give_multiplier(rules::Game& game) noexcept {
    const auto multiplier = static_cast<f32>(run_.missions().multiplier);
    if (multiplier != given_) {
        game.set_score_base(multiplier); // now if the game has not flown yet, else the next
        given_ = multiplier;
    }
}

void GameMissions::step(rules::Game& game) {
    if (!book_) {
        return;
    }
    const rules::GameState&                     state = game.state();
    const u32                                   ended = game.previous().game;
    const std::optional<progress::FinishedGame> finished =
        progress::finished(game.previous(), state);
    const bool counts = finished && left_game_ != ended;
    // An abandon is seen as the next game begins: the old game's tally is
    // recorded before the new game's step resets it; a crash, after its
    // last step is counted.
    if (counts && finished->abandoned) {
        record(*book_, *finished, ended);
    }
    const progress::MissionSlots done = run_.step(state, game.events());
    for (usize slot = 0; slot < progress::kSeriesSize; ++slot) {
        if ((done & (1U << slot)) != 0 && fresh_count_ < fresh_.size()) {
            fresh_.at(fresh_count_++) = {
                .text = view::MissionText::of(run_.missions().tasks.at(slot).text),
            };
        }
    }
    // The challenge's goal reached in flight (C37): shown once a game, if
    // it pays (not won yet that day).
    if (playing_ && challenge_game_ == state.game && met_game_ != state.game &&
        state.phase == rules::Phase::Flying && progress::meets(*playing_, run_.tally())) {
        met_game_ = state.game;
        if (!progress::challenge_won(saves_->profile(), playing_->day) &&
            fresh_count_ < fresh_.size()) {
            fresh_.at(fresh_count_++) = {
                .text      = view::MissionText::of(playing_->text),
                .challenge = true,
            };
        }
    }
    if (counts && !finished->abandoned) {
        record(*book_, *finished, ended);
    }
    game_ = state.game;
    give_multiplier(game);
}

void GameMissions::close(rules::Game& game) {
    const u32 index = game.state().game;
    if (!book_ || left_game_ == index) {
        return;
    }
    if (const std::optional<progress::FinishedGame> left = progress::left(game.state())) {
        record(*book_, *left, index);
        left_game_ = index;
    }
}

void GameMissions::record(const progress::MissionBook& book, const progress::FinishedGame& finished,
                          u32 game) {
    const progress::GameTally      tally    = progress::finished_tally(run_.tally(), finished);
    const progress::Missions&      missions = run_.missions();
    save::Profile&                 profile  = saves_->change_profile();
    const std::string_view         device   = saves_->device();
    const progress::MissionOutcome outcome =
        progress::record_missions(profile, device, missions, tally, book.settings());

    recorded_ = {};
    for (usize slot = 0; slot < progress::kSeriesSize; ++slot) {
        if ((outcome.done & (1U << slot)) != 0) {
            recorded_.done.at(recorded_.done_count++) = missions.tasks.at(slot).text;
        }
    }
    const progress::Challenge* played = playing_ && challenge_game_ == game ? &*playing_ : nullptr;
    if (played != nullptr && progress::record_challenge(profile, device, *played, tally)) {
        recorded_.challenge = played->reward;
    }
    std::string_view challenge;
    if (played != nullptr) {
        challenge = recorded_.challenge > 0 ? ", the challenge won" : ", the challenge not won";
    }
    if (outcome.series_done) {
        if (outcome.coins > 0) {
            recorded_.coins = outcome.coins;
        } else {
            recorded_.series = outcome.multiplier;
        }
    }
    log::info("missions: game {} {}: {} mission(s) done{}{}{}", game + 1,
              finished.abandoned ? "abandoned" : "over", recorded_.done_count,
              outcome.series_done ? std::format(", series {} done", outcome.series) : "", challenge,
              outcome.series_done ? std::format(" (x{} from the next game)", outcome.multiplier)
                                  : "");
    // The next series, if this one is over; the totals as now written.
    run_.begin(progress::current_missions(saves_->profile(), book));
}

bool GameMissions::challenge_game() const noexcept {
    return playing_.has_value() && challenge_game_ == game_;
}

std::optional<view::PauseMissions> GameMissions::pause() const noexcept {
    if (!book_) {
        return std::nullopt;
    }
    const progress::Missions& missions = run_.missions();
    view::PauseMissions       pause{.series = missions.series, .multiplier = missions.multiplier};
    for (usize slot = 0; slot < pause.missions.size(); ++slot) {
        const progress::Task& task = missions.tasks.at(slot);
        pause.missions.at(slot) =
            line_of(task.mission, task.text, run_.progress(slot), run_.done(slot));
    }
    if (playing_ && challenge_game_ == game_) {
        const progress::Challenge& played = *playing_;
        const progress::GameTally& tally  = run_.tally();
        pause.challenge = line_of(played.goal, challenge_line_, tally.of(played.goal),
                                  progress::meets(played, tally));
    }
    return pause;
}

view::OverMissions GameMissions::over() const noexcept {
    view::OverMissions over{
        .done_count = recorded_.done_count,
        .challenge  = recorded_.challenge,
        .series     = recorded_.series,
        .coins      = recorded_.coins,
    };
    for (usize i = 0; i < recorded_.done_count; ++i) {
        over.done.at(i) = recorded_.done.at(i);
    }
    return over;
}

} // namespace g2t::app
