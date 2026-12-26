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

// The music's fade in when it first arrives (it starts at its beginning).
constexpr Seconds kMusicArrival = 0.02;

// The countdown's steps (view::PauseScreen): the menu leaves, then 3, 2, 1
// and « Go ! », each kMenuStyle.countdown.step long.
constexpr u32 kCountSteps = 4;

// The race's music, x = 1: from the take-off to the crash, paused or not.
bool racing(const SoundScene& scene) noexcept {
    const bool screen =
        scene.screen == view::GameScreen::Departure || scene.screen == view::GameScreen::Flying ||
        scene.screen == view::GameScreen::Pause || scene.screen == view::GameScreen::Countdown;
    return screen && scene.phase != rules::Phase::Crashing && scene.phase != rules::Phase::Over;
}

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

f32 level_gain(std::span<const f32> gains, u8 level) noexcept {
    if (gains.empty()) {
        return 1.0f;
    }
    return gains[std::min<usize>(level, gains.size() - 1)];
}

SoundScene sound_scene(const view::Flow& flow, const rules::Game& game, u32 presses,
                       std::span<const view::Cue> cues) noexcept {
    const rules::GameState& state        = game.state();
    const Seconds           takeoff_time = game.settings().takeoff_time;
    const sim::Flight&      flight       = game.simulation().current().flight;
    return {
        .screen      = flow.screen(),
        .previous    = flow.previous(),
        .screen_time = flow.time(),
        .phase       = state.phase,
        .jets        = rules::jets_present(state),
        .speed       = flight.speed,
        .takeoff     = state.phase == rules::Phase::TakingOff && takeoff_time > 0.0
                           ? saturate(static_cast<f32>(state.phase_time / takeoff_time))
                           : 0.0f,
        .soar        = flight.soar,
        .soar_share  = flight.soar_share(game.simulation().settings()),
        .presses     = presses,
        .cues        = cues,
    };
}

GameSound::GameSound(audio::LiveMixer& mixer, const GameSoundSettings& settings) noexcept
    : mixer_{&mixer}, settings_{settings}, random_{settings.seed},
      music_level_{settings.music_level}, effects_level_{settings.effects_level} {
    // Silent until the music arrives: it then fades in (start_music), if on.
    mixer_->set_bus_gain(audio::Bus::Music, 0.0f, 0.0);
    mixer_->set_bus_gain(audio::Bus::Effects, level_gain(settings_.level_gains, effects_level_),
                         0.0);
}

void GameSound::attach(const audio::SoundCatalog& catalog) noexcept {
    if (attached_) {
        return;
    }
    constexpr std::array<AssetId, kCueCount> kIds{
        asset_id("sfx.lane"),         asset_id("sfx.jump"),        asset_id("sfx.super-jump"),
        asset_id("sfx.duck"),         asset_id("sfx.coin"),        asset_id("sfx.bump"),
        asset_id("sfx.crash"),        asset_id("sfx.powerup"),     asset_id("sfx.powerup-end"),
        asset_id("sfx.shield-break"), asset_id("sfx.afterburner"), asset_id("sfx.jets-arrive"),
        asset_id("sfx.jets-leave"),   asset_id("sfx.button"),      asset_id("sfx.count"),
        asset_id("sfx.go"),           asset_id("loop.engine"),     asset_id("loop.afterburner"),
        asset_id("music.menu"),       asset_id("music.race"),      asset_id("music.jet-chase"),
        asset_id("sfx.tally"),        asset_id("sfx.mission"),     asset_id("sfx.record"),
        asset_id("sfx.series"),       asset_id("sfx.reward"),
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
    // One level for the whole music, applied once (the bus): the three
    // tracks have the same planned volume (C17 T1), unless the settings
    // give another.
    music_volume_ = sound(Cue::MusicRace).id.is_valid() ? sound(Cue::MusicRace).volume : 1.0f;
    if (settings_.music >= 0.0f) {
        music_volume_ = settings_.music;
    }
    attached_ = true;
}

void GameSound::set_music_level(u8 level) noexcept {
    if (level != music_level_) {
        music_level_   = level;
        music_changed_ = true; // the bus moves at the next update, over level_fade
    }
}

void GameSound::set_effects_level(u8 level) noexcept {
    if (level == effects_level_) {
        return;
    }
    effects_level_ = level;
    mixer_->set_bus_gain(audio::Bus::Effects, level_gain(settings_.level_gains, level),
                         settings_.level_fade);
}

void GameSound::play_trial() noexcept {
    if (attached_) {
        play(Cue::Coin, 1.0f);
    }
}

// --- Effects -------------------------------------------------------------------------

void GameSound::play(Cue cue, f32 pitch, f32 pan) noexcept {
    const Sound& played = sound(cue);
    if (effects_level_ == 0 || !played.id.is_valid()) {
        return;
    }
    u8 priority = kActionPriority;
    switch (cue) {
    case Cue::Coin: priority = kCoinPriority; break;
    case Cue::Crash:
    case Cue::Button:
    case Cue::Count:
    case Cue::Go:
    case Cue::Mission:
    case Cue::Record:
    case Cue::Series:
    case Cue::Reward: priority = kMenuPriority; break;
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
    case rules::EventKind::Jump:
        // The super-jump's own sound, the plain one if it failed to load.
        play(event.boosted && loaded(Cue::SuperJump) ? Cue::SuperJump : Cue::Jump, varied(), pan);
        return;
    case rules::EventKind::Duck: play(Cue::Duck, varied(), pan); return;
    case rules::EventKind::Coin:
        play(Cue::Coin, coin_pitch({coin_steps_.data(), coin_step_count_}, event.rank), pan);
        return;
    case rules::EventKind::Bump: play(Cue::Bump, varied(), pan); return;
    case rules::EventKind::Crash: play(Cue::Crash, varied(), pan); return;
    case rules::EventKind::PowerUp: play(Cue::PowerUp, varied(), pan); return;
    case rules::EventKind::PowerUpEnd: play(Cue::PowerUpEnd, varied(), pan); return;
    case rules::EventKind::ShieldBroken: play(Cue::ShieldBreak, varied(), pan); return;
    case rules::EventKind::CarpetStarted:
    case rules::EventKind::CarpetBroken:
    case rules::EventKind::CarpetExpired: return;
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
    cheer(scene);
    update_engine(scene);
    update_afterburner(scene);
    update_music(scene);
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

void GameSound::cheer(const SoundScene& scene) noexcept {
    for (const view::Cue& cue : scene.cues) {
        switch (cue.cheer) {
        case view::Cheer::Tally: play(Cue::Tally, cue.pitch); break;
        case view::Cheer::Coin: play(Cue::Coin, cue.pitch); break;
        case view::Cheer::Mission: play(Cue::Mission, cue.pitch); break;
        case view::Cheer::Record: play(Cue::Record, cue.pitch); break;
        case view::Cheer::Series:
            play(Cue::Series, cue.pitch);
            dip_screen_ = scene.screen;
            dip_from_   = scene.screen_time;
            break;
        case view::Cheer::Reward: play(Cue::Reward, cue.pitch); break;
        }
    }
    // The dip ends with its time, or as the screen changes.
    if (dip_from_ >= 0.0f && (scene.screen != dip_screen_ || scene.screen_time < dip_from_ ||
                              scene.screen_time >= dip_from_ + settings_.series_dip)) {
        dip_from_ = -1.0f;
    }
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

void GameSound::update_afterburner(const SoundScene& scene) noexcept {
    const Sound& loop = sound(Cue::SoarLoop);
    // In flight only: paused, crashing or back in the menus, it fades out
    // (a pause brings it back with the game).
    const bool soaring = scene.soar != sim::Soar::None && scene.phase == rules::Phase::Flying &&
                         scene.screen == view::GameScreen::Flying;
    if (!soaring || effects_level_ == 0 || !loaded(Cue::SoarLoop)) {
        if (mixer_->is_playing(soar_voice_)) {
            mixer_->stop(soar_voice_,
                         scene.phase == rules::Phase::Crashing ? kEngineCrash : settings_.soar_out);
        }
        soar_voice_ = {};
        return;
    }
    const f32 share = saturate(scene.soar_share);
    const f32 level = loop.volume * lerp(settings_.soar_low_level, 1.0f, share);
    const f32 pitch = lerp(settings_.soar_low_pitch, settings_.soar_high_pitch, share);
    if (!mixer_->is_playing(soar_voice_)) {
        // Under the ignition's roar (sfx.afterburner), which plays at the
        // same step; never taken by another sound.
        soar_voice_ = mixer_->play(loop.id, {
                                                .volume   = level,
                                                .pitch    = pitch,
                                                .loop     = true,
                                                .fade_in  = settings_.soar_in,
                                                .priority = kEnginePriority,
                                            });
        return;
    }
    mixer_->set_volume(soar_voice_, level, kEngineFollow);
    mixer_->set_pitch(soar_voice_, pitch);
}

bool GameSound::loaded(Cue cue) const noexcept {
    return sound(cue).id.is_valid() && mixer_->has_clip(sound(cue).id);
}

void GameSound::select_race_music(const audio::SoundCatalog& catalog, AssetId music) noexcept {
    auto&      race = sounds_.at(static_cast<usize>(Cue::MusicRace));
    const auto id   = catalog.find(music);
    if (!mixer_->has_clip(race.id)) {
        race_on_ = false;
    }
    if (id == race.id || !id.is_valid() || catalog.entry(id).kind != audio::SoundKind::Music ||
        !mixer_->has_clip(id)) {
        return;
    }
    // The existing tracks share one clock. Never restart a shared clip.
    race.id  = id;
    race_on_ = false;
}

void GameSound::start_music() noexcept {
    // The menus' music first, as soon as it is decoded (it loads before the
    // others): from its start, the clock with it (the spec's common start).
    if (!loaded(Cue::MusicMenu)) {
        return; // not yet (failed: no music)
    }
    mixer_->reset_music_clock();
    mixer_->set_music_law(&music_law);
    mixer_->set_music_track(kMenuTrack, sound(Cue::MusicMenu).id);
    mixer_->set_music_control(kRaceControl, 0.0f, 0.0);
    mixer_->set_music_control(kChaseControl, 0.0f, 0.0);
    music_started_ = true;
}

void GameSound::update_music(const SoundScene& scene) noexcept {
    if (!music_started_) {
        start_music();
        if (!music_started_) {
            return;
        }
    }
    // The race and the chase join when decoded, on the common clock (read at
    // n mod their length: in phase, never from their start). They join
    // silent: x (j) never leaves 0 before the race's (the chase's) track is
    // on, so a game started before the race's music is in keeps the menus'
    // music, then crossfades over a bar once it arrives.
    if (!race_on_ && loaded(Cue::MusicRace)) {
        mixer_->set_music_track(kRaceTrack, sound(Cue::MusicRace).id);
        race_on_ = true;
    }
    if (!chase_on_ && loaded(Cue::MusicChase)) {
        mixer_->set_music_track(kChaseTrack, sound(Cue::MusicChase).id);
        chase_on_ = true;
    }
    // x: menus or race, over a bar; j: the jets, over two beats, back to 0
    // out of the race. Asked every frame: the same target never restarts a
    // ramp (audio::Ramp).
    const bool race = racing(scene) && race_on_;
    mixer_->set_music_control(kRaceControl, race ? 1.0f : 0.0f, kRaceRamp);
    mixer_->set_music_control(kChaseControl, race && chase_on_ && scene.jets ? 1.0f : 0.0f,
                              kChaseRamp);

    // The bus: down in the pause and during the crash, back up through the
    // countdown; at the settings' volume (none at 0).
    f32 duck = 1.0f;
    if (scene.screen == view::GameScreen::Pause) {
        duck = settings_.pause_music;
    } else if (scene.phase == rules::Phase::Crashing) {
        duck = settings_.crash_music;
    }
    if (dip_from_ >= 0.0f) {
        duck = std::min(duck, settings_.series_music); // under the series' fanfare (C37)
    }
    const f32 target = music_volume_ * level_gain(settings_.level_gains, music_level_) * duck;
    // Down quickly, back up slowly (from where the bus was going: the game
    // never reads the mixer, which runs on the audio thread); the music's
    // first arrival (the clock at its start) at once, but for a click.
    Seconds ramp = target < music_target_ ? settings_.music_down : settings_.music_up;
    if (!music_arrived_) {
        ramp           = kMusicArrival;
        music_arrived_ = true;
    }
    if (music_changed_) {
        ramp           = settings_.level_fade; // the settings: at once
        music_changed_ = false;
    }
    music_target_ = target;
    mixer_->set_bus_gain(audio::Bus::Music, target, ramp);
}

} // namespace g2t::app
