#include "game_progress.hpp"

#include <g2t/core/log.hpp>

namespace g2t::app {

view::SoundSwitches GameProgress::switches() const noexcept {
    const progress::SoundSettings sound = progress::sound(saves_->settings());
    return {.music = sound.music, .effects = sound.effects};
}

void GameProgress::keep_switches(const view::SoundSwitches& switches) {
    if (switches == this->switches()) {
        return; // nothing flipped: nothing to write
    }
    const progress::SoundSettings sound{.music = switches.music, .effects = switches.effects};
    static_cast<void>(progress::set_sound(saves_->change_settings(), sound));
    log::info("progress: music {}, effects {}", switches.music ? "on" : "off",
              switches.effects ? "on" : "off");
}

void GameProgress::prepare(world::World& world) const noexcept {
    world.set_known_types(world.known_types() | progress::met_types(saves_->profile()));
}

void GameProgress::step(const rules::Game& game) {
    const std::optional<progress::FinishedGame> finished =
        progress::finished(game.previous(), game.state());
    if (finished && left_game_ != game.previous().game) {
        count(*finished, game.previous().game);
    }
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
