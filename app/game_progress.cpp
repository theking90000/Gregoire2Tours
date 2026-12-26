#include "game_progress.hpp"

#include <g2t/core/log.hpp>

#include "profile_sync.hpp"

#include <string>

namespace g2t::app {

progress::PlayerSettings GameProgress::settings() const noexcept {
    return progress::player_settings(saves_->settings());
}

void GameProgress::keep_settings(const progress::PlayerSettings& settings) {
    if (!progress::settings_differ(saves_->settings(), settings)) {
        return; // nothing changed: nothing to write
    }
    static_cast<void>(progress::set_player_settings(saves_->change_settings(), settings));
    log::info("progress: music {}, effects {}, quality {}", settings.music, settings.effects,
              progress::name(settings.quality));
}

void GameProgress::prepare(world::World& world) const noexcept {
    world.set_known_types(world.known_types() | progress::met_types(saves_->profile()));
}

bool GameProgress::first_departure() {
    const save::Profile& profile = saves_->profile();
    if (saves_->profile_read_only() || profile.total(progress::keys::kGames) != 0 ||
        profile.best_of(progress::keys::kDeparted) != 0) {
        return false;
    }
    saves_->change_profile().best[std::string(progress::keys::kDeparted)].offer(1);
    saves_->flush();
    return true;
}

std::optional<progress::FinishedGame> GameProgress::step(const rules::Game& game) {
    const std::optional<progress::FinishedGame> finished =
        progress::finished(game.previous(), game.state());
    if (finished && left_game_ != game.previous().game) {
        count(*finished, game.previous().game);
        if (!assisted_ && !finished->abandoned) {
            return finished;
        }
    }
    return {};
}

void GameProgress::close(const rules::Game& game) {
    const u32 index = game.state().game;
    if (left_game_ == index) {
        return; // left already
    }
    if (const std::optional<progress::FinishedGame> left = progress::left(game.state())) {
        count(*left, index);
        left_game_ = index;
    }
}

void GameProgress::count(const progress::FinishedGame& finished, u32 game) {
    const progress::Outcome outcome =
        progress::record(saves_->change_profile(), saves_->device(), finished);
    if (assisted_) {
        saves_->change_profile().best[std::string(kTrialProfile)].offer(1);
    }
    last_                             = outcome;
    const progress::Standing standing = progress::standing(saves_->profile());
    log::info("progress: game {} {}: score {}{} (record {}), {} m, {} coins (balance {}), "
              "{} games",
              game + 1, finished.abandoned ? "abandoned" : "over", outcome.score,
              outcome.new_best ? ", a new record" : "", standing.best_score, finished.distance,
              finished.coins, standing.coins, standing.games);
}

progress::Standing GameProgress::standing() const noexcept {
    return progress::standing(saves_->profile());
}

} // namespace g2t::app
