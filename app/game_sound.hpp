#pragma once

#include <g2t/audio/clip.hpp>
#include <g2t/audio/live_mixer.hpp>
#include <g2t/audio/sound_catalog.hpp>
#include <g2t/core/random.hpp>
#include <g2t/core/types.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/view/celebration.hpp>
#include <g2t/view/flow.hpp>

#include "music_law.hpp"

#include <array>
#include <span>

namespace g2t::app {

inline constexpr usize kMaxCoinSteps = 16;

// The settings' volume levels (C32): 0 (off) to 5.
inline constexpr u8 kVolumeLevels = 6;

// A level's gain in `gains` (GameSoundSettings::level_gains); past the
// last, the last.
[[nodiscard]] f32 level_gain(std::span<const f32> gains, u8 level) noexcept;

// Use the last semitone offset for all later pickups in a row.
// The current catalog keeps every pickup at its original pitch.
[[nodiscard]] f32 coin_pitch(std::span<const i32> steps, u16 rank) noexcept;

// The pan of a sound at `x` across the grid, the plane at `plane_x` (+x on
// the left, the pan's -1 too): `width` one lane away, at most 1 (C17
// decision 5).
[[nodiscard]] f32 event_pan(f32 x, f32 plane_x, f32 width) noexcept;

struct GameSoundSettings {
    // The engine's loop (loop.engine), × its planned volume: removed by
    // the user on 2026-12-14 (C17 decision 27), so 0: no engine, no voice
    // taken, the file not even loaded. `--engine=` / `?engine=` bring it back
    // for a try (keep it very low: 0.1 to 0.3).
    f32 engine = 0.0f;
    // Its pitch follows the speed: 1 at the start speed, this at the top
    // speed (sim::FlightSettings); a take-off rises from `engine_idle`.
    f32 engine_top  = 1.3f;
    f32 engine_idle = 0.75f;
    f32 start_speed = sim::FlightSettings{}.start_speed;
    f32 top_speed   = sim::FlightSettings{}.top_speed;
    // The afterburner's loop (loop.afterburner, decision 39), while the
    // plane soars: its level (× its planned volume) and pitch from the
    // ground (`soar_low`) to up there (1, `soar_high`): rising as the plane
    // climbs, falling as it comes down.
    f32     soar_low_level  = 0.6f;
    f32     soar_low_pitch  = 0.88f;
    f32     soar_high_pitch = 1.06f;
    Seconds soar_in         = 0.15;  // fade in at the ignition, and after a pause
    Seconds soar_out        = 0.35;  // fade out on landing, at a pause, back to the menus
    f32     pitch_spread    = 0.03f; // each effect's pitch, ± at random (decision 7)
    f32     pan_width       = 0.6f;  // a sound one lane away leans this far (decision 5)
    // The music bus's level: < 0 for the music's planned volume in the
    // catalog (MUSIC_VOLUME of tools/audio/sounds.mjs, 0.65: decision 36);
    // `--music=` / `?music=` try another.
    f32 music = -1.0f;
    // The music's level (× the bus), paused and while the crash plays out
    // (« elle baisse en pause »): its clock never stops (decision 16).
    f32     pause_music = 0.3f;
    f32     crash_music = 0.35f;
    Seconds music_down  = 0.3; // fades of the music's bus, down and back up
    Seconds music_up    = 1.0;
    // Under a series' fanfare (C37 decision 5, sfx.series: 1.07 s) the
    // music dips to this (× the bus) for this long, then comes back up.
    f32 series_music = 0.35f;
    f32 series_dip   = 1.1f;
    // The settings' volumes (C32) at start, as the save kept them (C14):
    // levels 0 (off: nothing of it is heard, not even at the first frame,
    // as C17's switch off) to 5 (the game's own volume).
    u8 music_level   = kVolumeLevels - 1;
    u8 effects_level = kVolumeLevels - 1;
    // Each level's gain on its bus (C32 decision 7): steps the ear hears
    // as even (about -20, -14, -9, -4.5 and 0 dB), to be tuned by ear.
    std::array<f32, kVolumeLevels> level_gains{0.0f, 0.10f, 0.20f, 0.35f, 0.60f, 1.0f};
    // A level changed: its bus goes there over this, just long enough not
    // to click (« effet immédiat »).
    Seconds level_fade = 0.03;
    u64     seed       = 0x6732'7453'6f75'6e64ull; // the pitches' randomness
};

// What the sound follows of the screens and the game, read once a frame
// (sound_scene()).
struct SoundScene {
    view::GameScreen screen      = view::GameScreen::Title;
    view::GameScreen previous    = view::GameScreen::Title;
    f32              screen_time = 0.0f; // s on this screen (view::Flow::time)
    rules::Phase     phase       = rules::Phase::Ready;
    bool             jets        = false; // rules::jets_present
    f32              speed       = 0.0f;  // the plane's, m/s
    f32              takeoff     = 0.0f;  // into the take-off, 0 to 1
    // The afterburner (sim::Flight::soar, soar_share): climbing, up there,
    // coming down; how high, 0 (the surface) to 1 (up there).
    sim::Soar soar       = sim::Soar::None;
    f32       soar_share = 0.0f;
    u32       presses    = 0; // menu actions this frame (GameFlow::take_presses)
    // The celebrations' sounds the screens asked for (C37,
    // app::Interface::take_cues): the view says what, this says which sound.
    // NOLINTNEXTLINE(readability-redundant-member-init): lets designated initializers leave it out
    std::span<const view::Cue> cues{};
};

[[nodiscard]] SoundScene sound_scene(const view::Flow& flow, const rules::Game& game, u32 presses,
                                     std::span<const view::Cue> cues = {}) noexcept;

// From the game to the mixer (C17 T4, T5): the one place that knows which
// sound goes with what. The rules and the screens never know about sound;
// the app hands this the events of each step and the scene of each frame,
// and it gives the mixer its orders.
//
//     sound.attach(catalog);                  // once the catalog is read
//     for each step: game.step(dt); sound.step(game);
//     sound.update(sound_scene(flow, game, flow.take_presses()));
//     mixer.send();                          // the frame's orders, to the audio thread
//
// - Effects: each event of each step plays its sound (several steps a
//   frame: all of them), at its planned volume (sounds.json), with a slight
//   random pitch (coins use the catalog's offsets instead), leaning to the
//   side of a lane it came from; a super-jump has its own sound.
// - The afterburner: a loop from its ignition to its landing, rising
//   with the plane, out at a pause, a crash or back to the menus.
// - The engine (off by default): a quiet loop whose pitch follows the
//   speed, heard in flight only (`GameSoundSettings::engine`).
// - Menus: a click for each action, the countdown's 3, 2, 1 and « Go ! ».
// - Celebrations (C37): the screens' cues (view::Cheer) — the score's
//   rising « tic », a coin, a mission, the record, the series' fanfare
//   (the music dips under it), the challenge's coins.
// - Music: the menus' track starts the clock as soon as it is decoded, the
//   race's and the chase's join on that clock when they are; from then on
//   only x and j move (ramps in the audio domain, from the value of the
//   instant, never restarted for the same target), and the music bus's
//   level (paused, crashing, the settings' volume). Nothing ever restarts
//   a track.
// - The settings' volumes: the gain of each bus (level_gains); at 0 the
//   effects are not even played, the music's clock runs unheard.
//
// Never allocates after attach(); without a catalog (no sound card,
// --mute, a missing file) every call does nothing, and a sound that failed
// to load is silent.
class GameSound {
public:
    explicit GameSound(audio::LiveMixer& mixer, const GameSoundSettings& settings = {}) noexcept;

    // Finds the game's sounds in the catalog (once).
    void               attach(const audio::SoundCatalog& catalog) noexcept;
    [[nodiscard]] bool attached() const noexcept { return attached_; }

    // After each game step: its events.
    void step(const rules::Game& game) noexcept;
    // Once a frame, after the steps, before the output pumps.
    void update(const SoundScene& scene) noexcept;
    void select_race_music(const audio::SoundCatalog& catalog, AssetId music) noexcept;

    // The settings' volumes (C32), levels 0 to 5, at once (a micro-ramp on
    // the bus, `level_fade`): the music's clock goes on, the chase layer
    // goes with the music, the afterburner's loop with the effects. The
    // same value again does nothing: call them every frame if need be.
    void             set_music_level(u8 level) noexcept;
    void             set_effects_level(u8 level) noexcept;
    [[nodiscard]] u8 music_level() const noexcept { return music_level_; }
    [[nodiscard]] u8 effects_level() const noexcept { return effects_level_; }
    // The effects' level just chosen, heard (C32 decision 9): a short
    // effect of the game (a coin), through the effects' bus at its new
    // level; nothing at 0.
    void play_trial() noexcept;

    // For tests and logs.
    [[nodiscard]] bool           music_started() const noexcept { return music_started_; }
    [[nodiscard]] audio::VoiceId engine() const noexcept { return engine_voice_; }
    [[nodiscard]] audio::VoiceId afterburner() const noexcept { return soar_voice_; }

private:
    // Every sound the game plays.
    enum class Cue : u8 {
        Lane,
        Jump,
        SuperJump,
        Duck,
        Coin,
        Bump,
        Crash,
        PowerUp,
        PowerUpEnd,
        ShieldBreak,
        Afterburner,
        JetsArrive,
        JetsLeave,
        Button,
        Count,
        Go,
        Engine,
        SoarLoop,
        MusicMenu,
        MusicRace,
        MusicChase,
        Tally, // C37
        Mission,
        Record,
        Series,
        Reward,
    };
    static constexpr usize kCueCount = static_cast<usize>(Cue::Reward) + 1;

    struct Sound {
        audio::SoundId id;
        f32            volume = 1.0f;
    };

    [[nodiscard]] const Sound& sound(Cue cue) const noexcept {
        return sounds_[static_cast<usize>(cue)];
    }
    void               play(Cue cue, f32 pitch, f32 pan = 0.0f) noexcept;
    void               play_event(const rules::Event& event, f32 plane_x) noexcept;
    [[nodiscard]] f32  varied() noexcept;              // a pitch around 1
    [[nodiscard]] bool loaded(Cue cue) const noexcept; // its clip is in the mixer
    void               start_music() noexcept;
    void               update_music(const SoundScene& scene) noexcept;
    void               update_engine(const SoundScene& scene) noexcept;
    void               update_afterburner(const SoundScene& scene) noexcept;
    void               update_countdown(const SoundScene& scene) noexcept;
    void               cheer(const SoundScene& scene) noexcept;

    audio::LiveMixer*              mixer_; // never null
    GameSoundSettings              settings_;
    Random                         random_;
    std::array<Sound, kCueCount>   sounds_{};
    std::array<i32, kMaxCoinSteps> coin_steps_{}; // the catalog's, copied
    usize                          coin_step_count_ = 0;
    bool                           attached_        = false;
    bool                           music_started_   = false;
    bool                           race_on_         = false; // the race's track is put on
    bool                           chase_on_        = false; // the chase's
    u8                             music_level_     = kVolumeLevels - 1;
    bool                           music_changed_   = false; // since the last update
    u8                             effects_level_   = kVolumeLevels - 1;
    f32                            music_volume_    = 1.0f;  // the music's planned volume
    f32                            music_target_    = 0.0f;  // the music bus's, last asked
    bool                           music_arrived_   = false; // its first level asked
    audio::VoiceId                 engine_voice_;
    audio::VoiceId                 soar_voice_;  // the afterburner's loop, while it plays
    u32                            counted_ = 0; // countdown steps heard
    // The series' fanfare (C37): on which screen, from when (its time);
    // the music dips until series_dip later.
    view::GameScreen dip_screen_ = view::GameScreen::Title;
    f32              dip_from_   = -1.0f; // < 0: no dip
};

} // namespace g2t::app
