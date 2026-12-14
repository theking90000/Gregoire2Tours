#include "game_sound.hpp"

#include <g2t/core/asset_id.hpp>
#include <g2t/core/log.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/sim/lanes.hpp>
#include <g2t/view/menu_style.hpp>

#include <algorithm>
#include <cmath>

namespace g2t::app {
namespace {

// Who gives way when every voice is taken (audio::Mixer): the engine never,
// the coins first.
constexpr u8 kCoinPriority   = 0;
constexpr u8 kActionPriority = 1;
constexpr u8 kEventPriority  = 2; // bumps, power-ups, the jets
constexpr u8 kMenuPriority   = 3; // clicks, the countdown, the crash
constexpr u8 kEnginePriority = 4;

// The buttons' clicks of one frame: more would only be louder.
constexpr u32 kMaxClicks = 2;

// The engine's fades: in over a moment, out quickly at a crash.
constexpr Seconds kEngineFollow = 0.05;
constexpr Seconds kEngineOut    = 0.25;
constexpr Seconds kEngineCrash  = 0.08;

// The countdown's steps (view::PauseScreen): the menu leaves, then 3, 2, 1
// and « Go ! », each kMenuStyle.countdown.step long.
constexpr u32 kCountSteps = 4;

} // namespace

f32 coin_pitch(std::span<const i32> steps, u16 rank) noexcept {
    if (steps.empty()) {
        return 1.0f;
    }
    return std::exp2(static_cast<f32>(steps[std::min<usize>(rank, steps.size() - 1)]) / 12.0f);
}

f32 event_pan(f32 x, f32 plane_x, f32 width) noexcept {
    return clamp(-width * (x - plane_x) / sim::kLanes.lane_spacing, -1.0f, 1.0f);
}

SoundScene sound_scene(const view::Flow& flow, const rules::Game& game, u32 presses) noexcept {
    const rules::GameState& state        = game.state();
    const Seconds           takeoff_time = game.settings().takeoff_time;
    return {
        .screen      = flow.screen(),
        .previous    = flow.previous(),
        .screen_time = flow.time(),
        .phase       = state.phase,
        .jets        = rules::jets_present(state),
        .speed       = game.simulation().current().flight.speed,
        .takeoff     = state.phase == rules::Phase::TakingOff && takeoff_time > 0.0
                           ? saturate(static_cast<f32>(state.phase_time / takeoff_time))
                           : 0.0f,
        .presses     = presses,
    };
}

GameSound::GameSound(audio::Mixer& mixer, const GameSoundSettings& settings) noexcept
    : mixer_{&mixer}, settings_{settings}, random_{settings.seed} {
}

void GameSound::attach(const audio::SoundCatalog& catalog) noexcept {
    if (attached_) {
        return;
    }
    constexpr std::array<AssetId, kCueCount> kIds{
        asset_id("sfx.lane"),        asset_id("sfx.jump"),        asset_id("sfx.duck"),
        asset_id("sfx.coin"),        asset_id("sfx.bump"),        asset_id("sfx.crash"),
        asset_id("sfx.powerup"),     asset_id("sfx.powerup-end"), asset_id("sfx.shield-break"),
        asset_id("sfx.afterburner"), asset_id("sfx.jets-arrive"), asset_id("sfx.jets-leave"),
        asset_id("sfx.button"),      asset_id("sfx.count"),       asset_id("sfx.go"),
        asset_id("loop.engine"),
    };
    usize missing = 0;
    for (usize i = 0; i < kCueCount; ++i) {
        const audio::SoundId id = catalog.find(kIds.at(i));
        if (id.is_valid()) {
            sounds_.at(i) = {.id = id, .volume = catalog.entry(id).volume};
        } else {
            ++missing;
        }
    }
    if (missing > 0) {
        log::warning("sound: {} of the game's sounds are not in the catalog, they stay silent",
                     missing);
    }
    const std::span<const i32> steps = catalog.coin_steps();
    coin_step_count_                 = std::min(steps.size(), kMaxCoinSteps);
    std::ranges::copy(steps.first(coin_step_count_), coin_steps_.begin());
    attached_ = true;
}

void GameSound::set_effects_on(bool on) noexcept {
    if (on == effects_on_) {
        return;
    }
    effects_on_ = on;
    mixer_->set_bus_gain(audio::Bus::Effects, on ? 1.0f : 0.0f, settings_.effects_fade);
}

// --- Effects -------------------------------------------------------------------------

void GameSound::play(Cue cue, f32 pitch, f32 pan) noexcept {
    const Sound& played = sound(cue);
    if (!effects_on_ || !played.id.is_valid()) {
        return;
    }
    u8 priority = kActionPriority;
    switch (cue) {
    case Cue::Coin: priority = kCoinPriority; break;
    case Cue::Crash:
    case Cue::Button:
    case Cue::Count:
    case Cue::Go: priority = kMenuPriority; break;
    case Cue::Bump:
    case Cue::PowerUp:
    case Cue::PowerUpEnd:
    case Cue::ShieldBreak:
    case Cue::Afterburner:
    case Cue::JetsArrive:
    case Cue::JetsLeave: priority = kEventPriority; break;
    default: break;
    }
    static_cast<void>(mixer_->play(played.id, {
                                                  .volume   = played.volume,
                                                  .pan      = pan,
                                                  .pitch    = pitch,
                                                  .priority = priority,
                                              }));
}

f32 GameSound::varied() noexcept {
    return 1.0f + (settings_.pitch_spread * ((2.0f * random_.unit()) - 1.0f));
}

void GameSound::step(const rules::Game& game) noexcept {
    if (!attached_) {
        return;
    }
    const f32 plane_x = game.simulation().current().flight.x;
    for (const rules::Event& event : game.events().view()) {
        play_event(event, plane_x);
    }
}

void GameSound::play_event(const rules::Event& event, f32 plane_x) noexcept {
    const f32 pan = event_pan(event.x, plane_x, settings_.pan_width);
    switch (event.kind) {
    case rules::EventKind::Lane: play(Cue::Lane, varied(), pan); return;
    case rules::EventKind::Jump: play(Cue::Jump, varied(), pan); return;
    case rules::EventKind::Duck: play(Cue::Duck, varied(), pan); return;
    case rules::EventKind::Coin:
        play(Cue::Coin, coin_pitch({coin_steps_.data(), coin_step_count_}, event.rank), pan);
        return;
    case rules::EventKind::Bump: play(Cue::Bump, varied(), pan); return;
    case rules::EventKind::Crash: play(Cue::Crash, varied(), pan); return;
    case rules::EventKind::PowerUp: play(Cue::PowerUp, varied(), pan); return;
    case rules::EventKind::PowerUpEnd: play(Cue::PowerUpEnd, varied(), pan); return;
    case rules::EventKind::ShieldBroken: play(Cue::ShieldBreak, varied(), pan); return;
    // With its PowerUp's pick-up chime, at the same step: the roar on top.
    case rules::EventKind::Afterburner: play(Cue::Afterburner, varied(), pan); return;
    case rules::EventKind::JetsArrive: play(Cue::JetsArrive, varied(), pan); return;
    case rules::EventKind::JetsLeave: play(Cue::JetsLeave, varied(), pan); return;
    }
}

// --- Each frame ----------------------------------------------------------------------

void GameSound::update(const SoundScene& scene) noexcept {
    if (!attached_) {
        return;
    }
    for (u32 i = 0; i < std::min(scene.presses, kMaxClicks); ++i) {
        play(Cue::Button, 1.0f);
    }
    update_countdown(scene);
    update_engine(scene);
}

void GameSound::update_countdown(const SoundScene& scene) noexcept {
    // Only after the pause menu, as view::PauseScreen draws it.
    if (scene.screen != view::GameScreen::Countdown || scene.previous != view::GameScreen::Pause) {
        counted_ = 0;
        return;
    }
    const f32 time = scene.screen_time - view::kMenuStyle.transition.leave.duration;
    if (time < 0.0f) {
        return;
    }
    const u32 now = std::min(static_cast<u32>(std::floor(time / view::kMenuStyle.countdown.step)),
                             kCountSteps - 1);
    if (now + 1 <= counted_) {
        return;
    }
    // A step struck since the last frame (only the last one, if a slow frame
    // went over several).
    play(now + 1 == kCountSteps ? Cue::Go : Cue::Count, 1.0f);
    counted_ = now + 1;
}

void GameSound::update_engine(const SoundScene& scene) noexcept {
    const Sound& engine = sound(Cue::Engine);
    if (settings_.engine <= 0.0f || !engine.id.is_valid() || !mixer_->has_clip(engine.id)) {
        return;
    }
    if (!mixer_->is_playing(engine_voice_)) {
        // Started once, silent, then only its volume and pitch move.
        engine_voice_ = mixer_->play(engine.id, {
                                                    .volume   = 0.0f,
                                                    .loop     = true,
                                                    .priority = kEnginePriority,
                                                });
    }
    const f32  level = engine.volume * settings_.engine;
    const bool flying =
        scene.phase == rules::Phase::Flying && scene.screen == view::GameScreen::Flying;
    const bool taking_off =
        scene.phase == rules::Phase::TakingOff && scene.screen == view::GameScreen::Departure;
    if (flying) {
        const f32 pace =
            saturate(inverse_lerp(settings_.start_speed, settings_.top_speed, scene.speed));
        mixer_->set_pitch(engine_voice_, lerp(1.0f, settings_.engine_top, pace));
        mixer_->set_volume(engine_voice_, level, kEngineFollow);
    } else if (taking_off) {
        mixer_->set_pitch(engine_voice_, lerp(settings_.engine_idle, 1.0f, scene.takeoff));
        mixer_->set_volume(engine_voice_, level * scene.takeoff, kEngineFollow);
    } else {
        mixer_->set_volume(engine_voice_, 0.0f,
                           scene.phase == rules::Phase::Crashing ? kEngineCrash : kEngineOut);
    }
}

} // namespace g2t::app
