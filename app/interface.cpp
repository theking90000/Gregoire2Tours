#include "interface.hpp"

#include <g2t/core/log.hpp>
#include <g2t/view/ui_bricks.hpp>

#include <algorithm>
#include <array>
#include <cstring>
#include <string>
#include <string_view>
#include <utility>

namespace g2t::app {
namespace {

// The game's version, from the last git tag v0.N.P (cmake/Version.cmake):
// empty without git.
constexpr std::string_view kVersion = G2T_VERSION;

// The player's changelog, at the repository's root next to assets/ (read
// as it is, never copied by hand): the web shell serves it at
// <base>CHANGELOG.md and copies it into dist/ (web/vite.config.ts).
constexpr std::string_view kChangelogPath = "../CHANGELOG.md";

// The power-ups' seconds left and full durations, for the HUD's gauges (C25).
[[nodiscard]] std::array<f32, world::kPowerUpCount>
power_up_times(const rules::PowerUpTimes& times) noexcept {
    std::array<f32, world::kPowerUpCount> left{};
    for (usize i = 0; i < left.size(); ++i) {
        left.at(i) = static_cast<f32>(times.at(i));
    }
    return left;
}

[[nodiscard]] std::array<f32, world::kPowerUpCount>
power_up_durations(const rules::PowerUpRules& rules) noexcept {
    std::array<f32, world::kPowerUpCount> full{};
    for (usize i = 0; i < full.size(); ++i) {
        full.at(i) = static_cast<f32>(rules.duration(static_cast<world::PowerUp>(i)));
    }
    return full;
}

// The balance before the game that has just ended (C37: its coins join it
// on the end's screen): the profile's has them already (C14, C31).
[[nodiscard]] u64 balance_before(const Records& records, u64 coins) noexcept {
    const view::OverMissions& missions = records.over_missions;
    const u64                 earned   = coins + missions.challenge + missions.coins;
    return records.standing.coins > earned ? records.standing.coins - earned : 0;
}

} // namespace

Interface::Screens::Screens(const ui::Font& font)
    : hud{font}, title{font}, account{font}, pause{font}, over{font}, news{font, kVersion},
      settings{font}, credits{font, kVersion}, shop{font}, missions{font}, banner{font} {
}

void Interface::create(const ui::Font& font) {
    Screens& screens = screens_.emplace(font);
    screens.settings.set_values(settings_);
    if (changelog_) {
        screens.news.set_changelog(std::move(*changelog_));
        changelog_.reset();
    }
}

void Interface::load(platform::FileLoader& files) {
    if (changelog_done_) {
        return;
    }
    if (!changelog_request_) {
        changelog_request_ = files.request(kChangelogPath);
        if (!changelog_request_) {
            return; // the loader is full: next frame
        }
    }
    if (files.status(*changelog_request_) == platform::FileStatus::Pending) {
        return;
    }
    changelog_done_ = true;
    auto data       = files.take(*changelog_request_);
    if (!data) {
        log::warning("ui: no news: {}", data.error().message());
        return;
    }
    std::string markdown(data->size(), '\0');
    std::memcpy(markdown.data(), data->data(), data->size());
    view::Changelog changelog = view::Changelog::parse(markdown);
    log::info("ui: news: {} lines", changelog.lines().size());
    if (screens_) {
        screens_->news.set_changelog(std::move(changelog));
    } else {
        changelog_.emplace(std::move(changelog));
    }
}

void Interface::set_settings(const view::SettingsValues& values) noexcept {
    settings_ = values;
    if (screens_) {
        screens_->settings.set_values(values);
    }
}

InterfaceInput Interface::feed(const input::Event& event) noexcept {
    if (!screens_) {
        return {};
    }
    Screens&                  screens  = *screens_;
    const view::SettingsInput settings = screens.settings.feed(event);
    if (settings.claimed) {
        settings_ = screens.settings.values();
        trial_    = trial_ || settings.trial;
        return {
            .claimed = true,
            .intent  = settings.intent,
            .command = std::nullopt,
            .changed = settings.changed,
            .wear    = std::nullopt,
            .buy     = std::nullopt,
            .craft   = std::nullopt,
            .upgrade = std::nullopt,
        };
    }
    // The shop takes its keys first (Enter buys there, Escape cancels).
    const view::ShopInput shop = screens.shop.feed(event);
    if (shop.claimed) {
        return {
            .claimed    = true,
            .intent     = shop.intent,
            .command    = std::nullopt,
            .changed    = std::nullopt,
            .wear       = shop.wear,
            .buy        = shop.buy,
            .craft      = shop.craft,
            .upgrade    = shop.upgrade,
            .buy_carpet = shop.buy_carpet,
        };
    }
    // Only the screen that is up has buttons: the first that claims wins.
    const std::array touches{
        screens.account.feed(event),  screens.title.feed(event), screens.pause.feed(event),
        screens.over.feed(event),     screens.news.feed(event),  screens.credits.feed(event),
        screens.missions.feed(event),
    };
    for (const view::ScreenInput& touch : touches) {
        if (touch.claimed) {
            return {
                .claimed = true,
                .intent  = touch.intent,
                .command = std::nullopt,
                .changed = std::nullopt,
                .wear    = std::nullopt,
                .buy     = std::nullopt,
                .craft   = std::nullopt,
                .upgrade = std::nullopt,
            };
        }
    }
    const view::HudInput touch = screens.hud.feed(event);
    return {
        .claimed = touch.claimed,
        .intent  = std::nullopt,
        .command = touch.command,
        .changed = std::nullopt,
        .wear    = std::nullopt,
        .buy     = std::nullopt,
        .craft   = std::nullopt,
        .upgrade = std::nullopt,
        .offer   = touch.offer,
        .on_hud  = touch.on_hud,
    };
}

const ui::Batch& Interface::build(const view::Flow& flow, const rules::Game& game,
                                  const Takeoff& takeoff, f32 dt, const ui::Screen& screen,
                                  const Records& records, f32 flash) noexcept {
    batch_.clear();
    if (flash > 0.0f) {
        batch_.box({.min = {}, .max = screen.size}, view::flash_veil(flash));
    }
    if (!screens_) {
        return batch_;
    }
    Screens&                screens  = *screens_;
    const rules::GameState& state    = game.state();
    const view::GameScreen  now      = flow.screen();
    const view::GameScreen  previous = flow.previous();
    screens.hud.update(
        {
            .score      = state.score.points(),
            .multiplier = state.score.multiplier,
            .coins      = state.coins,
            .paused     = now == view::GameScreen::Pause,
            .presence   = view::hud_presence(now, flow.time(), takeoff.time, takeoff.lift_off),
            .power_ups  = power_up_times(state.power_ups),
            .durations  = power_up_durations(game.settings().power_ups),
            // C37: the record before this game (the save's: it changes as
            // the game ends, once passed).
            .record          = records.standing.best_score,
            .game            = state.game,
            .held            = now == view::GameScreen::Pause || now == view::GameScreen::Countdown,
            .hint            = now == view::GameScreen::Flying ? records.hint : view::FlightHint{},
            .offers          = records.offers,
            .carpet_left     = game.simulation().current().flight.soar == sim::Soar::None
                                   ? static_cast<f32>(state.carpet.left)
                                   : 0.0f,
            .carpet_duration = static_cast<f32>(game.settings().carpet_duration),
        },
        dt);
    screens.title.update(now, previous,
                         {
                             .best       = records.standing.best_score,
                             .coins      = records.standing.coins,
                             .multiplier = records.missions.ready ? records.missions.multiplier : 0,
                             .online     = records.account != nullptr,
                         },
                         dt);
    // The game was counted as it ended (the crash's start, C14): its outcome
    // is there before the end shows.
    const progress::Outcome outcome = records.last.value_or(progress::Outcome{});
    screens.pause.update(now, previous, records.pause_missions, dt);
    screens.over.update(now, previous,
                        {
                            .score         = state.score.points(),
                            .distance      = state.score.distance,
                            .coins         = state.coins,
                            .previous_best = outcome.previous_best,
                            .new_best      = outcome.new_best,
                            .first_game    = outcome.first_game,
                            .missions      = records.over_missions,
                            .balance       = balance_before(records, state.coins),
                        },
                        dt);
    screens.news.update(now, previous, dt);
    screens.settings.update(now, previous, dt);
    screens.credits.update(now, previous, dt);
    screens.shop.update(now, previous, records.shop, dt, flow.shop_entry());
    screens.missions.update(now, previous, records.missions, dt);
    for (const view::BannerItem& item : records.banners) {
        screens.banner.push(item.text.view(), item.challenge);
    }
    screens.banner.update(now, dt);

    screens.hud.build(screen);
    const auto& hud = screens.hud.layout();
    const bool  gauges =
        std::ranges::any_of(state.power_ups, [](Seconds left) { return left > 0.0; });
    screens.banner.build(screen,
                         {gauges ? hud.power_ups.front().max.x : 0.0f, hud.carpet_label.max.y});
    screens.title.build(screen);
    screens.pause.build(screen);
    screens.over.build(screen);
    screens.news.build(screen);
    screens.settings.build(screen, records.account != nullptr && records.account->can_manage);
    screens.credits.build(screen);
    screens.shop.build(screen);
    screens.missions.build(screen);
    batch_.append(screens.hud.batch());
    batch_.append(screens.banner.batch()); // with the HUD, under the menus
    batch_.append(screens.title.batch());
    batch_.append(screens.pause.batch());
    batch_.append(screens.over.batch());
    batch_.append(screens.news.batch());
    batch_.append(screens.settings.batch());
    batch_.append(screens.credits.batch());
    batch_.append(screens.shop.batch());
    batch_.append(screens.missions.batch());
    const bool ranking = now == view::GameScreen::Ranking;
    screens.account.build(batch_, screen,
                          now == view::GameScreen::Account || ranking ? records.account : nullptr,
                          ranking);

    // The celebrations' sounds (C37), for the next frame's sound.
    cues_.clear();
    cues_.append(screens.hud.cues());
    cues_.append(screens.banner.cues());
    cues_.append(screens.over.cues());
    cues_.append(screens.title.cues());
    return batch_;
}

} // namespace g2t::app
