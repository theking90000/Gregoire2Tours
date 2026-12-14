#pragma once

#include <g2t/audio/clip.hpp>
#include <g2t/audio/mixer.hpp>
#include <g2t/audio/sound_catalog.hpp>
#include <g2t/core/random.hpp>
#include <g2t/core/types.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/view/flow.hpp>

#include <array>
#include <span>

namespace g2t::app {

inline constexpr usize kMaxCoinSteps = 16;

// A coin's pitch, `rank` in its row: a row climbs `steps` (semitones, the
// catalog's coinSteps: a major scale), then stays at its top (C17
// decisions 12 and 25). 1 without steps.
[[nodiscard]] f32 coin_pitch(std::span<const i32> steps, u16 rank) noexcept;

// The pan of a sound at `x` across the grid, the plane at `plane_x` (+x on
// the left, the pan's -1 too): `width` one lane away, at most 1 (C17
// decision 5).
[[nodiscard]] f32 event_pan(f32 x, f32 plane_x, f32 width) noexcept;

struct GameSoundSettings {
    // The engine's loop (loop.engine), × its planned volume: the user found
    // it far too present (C17 decision 17), so it stays well under the
    // effects and the music. 0: no engine at all (no voice is even taken).
    // `--engine=` / `?engine=` change it without a rebuild.
    f32 engine = 0.3f;
    // Its pitch follows the speed: 1 at the start speed, this at the top
    // speed (sim::FlightSettings); a take-off rises from `engine_idle`.
    f32     engine_top   = 1.3f;
    f32     engine_idle  = 0.75f;
    f32     start_speed  = sim::FlightSettings{}.start_speed;
    f32     top_speed    = sim::FlightSettings{}.top_speed;
    f32     pitch_spread = 0.03f; // each effect's pitch, ± at random (decision 7)
    f32     pan_width    = 0.6f;  // a sound one lane away leans this far (decision 5)
    Seconds effects_fade = 0.3;   // the effects' switch
    u64     seed         = 0x6732'7453'6f75'6e64ull; // the pitches' randomness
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
    u32              presses     = 0;     // menu actions this frame (GameFlow::take_presses)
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
//     output.pump(mixer, frame_time);
//
// - Effects: each event of each step plays its sound (several steps a
//   frame: all of them), at its planned volume (sounds.json), with a slight
//   random pitch (coins climb their row's scale instead), leaning to the
//   side of a lane it came from.
// - The engine: a quiet loop whose pitch follows the speed, heard in
//   flight only (`GameSoundSettings::engine`).
// - Menus: a click for each action, the countdown's 3, 2, 1 and « Go ! ».
//
// Never allocates after attach(); without a catalog (no sound card,
// --mute, a missing file) every call does nothing, and a sound that failed
// to load is silent.
class GameSound {
public:
    explicit GameSound(audio::Mixer& mixer, const GameSoundSettings& settings = {}) noexcept;

    // Finds the game's sounds in the catalog (once).
    void               attach(const audio::SoundCatalog& catalog) noexcept;
    [[nodiscard]] bool attached() const noexcept { return attached_; }

    // After each game step: its events.
    void step(const rules::Game& game) noexcept;
    // Once a frame, after the steps, before the output pumps.
    void update(const SoundScene& scene) noexcept;

    // The settings' effects switch (C17 T7): the bus fades. On by default.
    void set_effects_on(bool on) noexcept;

    // For tests and logs.
    [[nodiscard]] audio::VoiceId engine() const noexcept { return engine_voice_; }

private:
    // Every sound the game plays.
    enum class Cue : u8 {
        Lane,
        Jump,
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
    };
    static constexpr usize kCueCount = static_cast<usize>(Cue::Engine) + 1;

    struct Sound {
        audio::SoundId id;
        f32            volume = 1.0f;
    };

    [[nodiscard]] const Sound& sound(Cue cue) const noexcept {
        return sounds_[static_cast<usize>(cue)];
    }
    void              play(Cue cue, f32 pitch, f32 pan = 0.0f) noexcept;
    void              play_event(const rules::Event& event, f32 plane_x) noexcept;
    [[nodiscard]] f32 varied() noexcept; // a pitch around 1
    void              update_engine(const SoundScene& scene) noexcept;
    void              update_countdown(const SoundScene& scene) noexcept;

    audio::Mixer*                  mixer_; // never null
    GameSoundSettings              settings_;
    Random                         random_;
    std::array<Sound, kCueCount>   sounds_{};
    std::array<i32, kMaxCoinSteps> coin_steps_{}; // the catalog's, copied
    usize                          coin_step_count_ = 0;
    bool                           attached_        = false;
    bool                           effects_on_      = true;
    audio::VoiceId                 engine_voice_;
    u32                            counted_ = 0; // countdown steps heard
};

} // namespace g2t::app
