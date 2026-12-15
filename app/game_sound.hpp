#pragma once

#include <g2t/audio/clip.hpp>
#include <g2t/audio/live_mixer.hpp>
#include <g2t/audio/sound_catalog.hpp>
#include <g2t/core/random.hpp>
#include <g2t/core/types.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/view/flow.hpp>

#include <array>
#include <span>

namespace g2t::app {

// The interactive music (C17 decision 16, docs/chantiers/C17-musique-
// interactive.md): three tracks on the mixer's clock, two controls.
inline constexpr usize kMenuTrack  = 0; // music.menu
inline constexpr usize kRaceTrack  = 1; // music.race
inline constexpr usize kChaseTrack = 2; // music.jet-chase
// x: from the menus' music (0) to the race's (1); j: from the race (0) to
// the chase (1).
inline constexpr usize kRaceControl  = 0;
inline constexpr usize kChaseControl = 1;
// 144 bpm in 4/4 at 44.1 kHz: x moves over one bar, j over two beats.
inline constexpr u32     kBeatFrames = 18'375;
inline constexpr u32     kBarFrames  = 4 * kBeatFrames;
inline constexpr Seconds kRaceRamp   = static_cast<Seconds>(kBarFrames) / audio::kSampleRate;
inline constexpr Seconds kChaseRamp  = static_cast<Seconds>(2 * kBeatFrames) / audio::kSampleRate;
inline constexpr usize   kGameMusicTracks = 3;
inline constexpr usize   kMaxCoinSteps    = 16;

// The spec's gains, linear:
//     race    = sin(πx/2)
//     menu    = cos(πx/2)
//     backbeat = race (1 - 0.28 j)
//     chase   = race j
void music_law(std::span<const f32, audio::kMusicControls> controls,
               std::span<f32, audio::kMusicTracks>         gains) noexcept;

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
    // The settings' switches (C17 T7) at start, as the save kept them (C14).
    // Off, nothing of it is heard, not even at the first frame.
    bool music_on   = true;
    bool effects_on = true;
    // A switch flipped: its bus goes there over this, just long enough not
    // to click (« effet immédiat »).
    Seconds switch_fade = 0.03;
    u64     seed        = 0x6732'7453'6f75'6e64ull; // the pitches' randomness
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
};

[[nodiscard]] SoundScene sound_scene(const view::Flow& flow, const rules::Game& game,
                                     u32 presses) noexcept;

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
// - Music: the menus' track starts the clock as soon as it is decoded, the
//   race's and the chase's join on that clock when they are; from then on
//   only x and j move (ramps in the audio domain, from the value of the
//   instant, never restarted for the same target), and the music bus's
//   level (paused, crashing, switched off). Nothing ever restarts a track.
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

    // The settings' switches (C17 T7), at once (a micro-ramp on the bus,
    // `switch_fade`): the music's clock goes on, the chase layer goes with
    // the music, the afterburner's loop with the effects. The same value
    // again does nothing: call them every frame if need be.
    void               set_music_on(bool on) noexcept;
    void               set_effects_on(bool on) noexcept;
    [[nodiscard]] bool music_on() const noexcept { return music_on_; }
    [[nodiscard]] bool effects_on() const noexcept { return effects_on_; }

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
    };
    static constexpr usize kCueCount = static_cast<usize>(Cue::MusicChase) + 1;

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
    bool                           music_on_        = true;
    bool                           music_flipped_   = false; // since the last update
    bool                           effects_on_      = true;
    f32                            music_level_     = 1.0f;  // the music's planned volume
    f32                            music_target_    = 0.0f;  // the music bus's, last asked
    bool                           music_arrived_   = false; // its first level asked
    audio::VoiceId                 engine_voice_;
    audio::VoiceId                 soar_voice_;  // the afterburner's loop, while it plays
    u32                            counted_ = 0; // countdown steps heard
};

} // namespace g2t::app
