#pragma once

#include <g2t/audio/clip.hpp>
#include <g2t/audio/ramp.hpp>
#include <g2t/core/types.hpp>

#include <array>
#include <span>
#include <vector>

namespace g2t::audio {

// The two buses (C17 T7's settings switch each one): the music tracks always
// play on Music; a voice plays on Effects unless told otherwise.
enum class Bus : u8 { Music, Effects };
inline constexpr usize kBusCount = 2;

// A short fade that hides the click of a sound starting, stopping or
// changing level at once: the default length of every change of gain
// (stop, set_volume, buses, pause; a voice taken from its sound always
// fades over it). A length of 0 jumps: only for what nothing plays through
// yet (a bus set before the first sound).
inline constexpr Seconds kDeclick = 0.005;

// The music: tracks read on one clock, and the continuous controls their
// gains are drawn from (C17 decision 16: x from menu to race, j from race
// to chase).
inline constexpr usize kMusicTracks   = 4;
inline constexpr usize kMusicControls = 4;

// From the controls to each track's gain. Evaluated in the audio domain,
// every kLawBlock frames, the gains interpolated in between; must be cheap,
// never allocate nor block. The default gives each track its control's
// value (track i follows control i).
using MusicLaw                 = void (*)(std::span<const f32, kMusicControls> controls,
                                          std::span<f32, kMusicTracks>         gains) noexcept;
inline constexpr u32 kLawBlock = 64; // 1.5 ms at 44.1 kHz

// A playing sound effect. Generational: once the voice ends (or is stolen),
// its id is stale and every call with it does nothing.
struct VoiceId {
    static constexpr u16 kNone = 0xFFFF;

    u16 index      = kNone;
    u16 generation = 0;

    [[nodiscard]] constexpr bool is_valid() const noexcept { return index != kNone; }

    friend constexpr bool operator==(const VoiceId&, const VoiceId&) noexcept = default;
};

struct PlayParams {
    f32     volume  = 1.0f;  // linear gain, ≥ 0
    f32     pan     = 0.0f;  // -1 left … 1 right, constant power
    f32     pitch   = 1.0f;  // playback speed (2 = an octave higher), > 0
    bool    loop    = false; // until stop()
    Seconds fade_in = 0.0;   // the game's effects start in silence: none needed
    // Who gives way when every voice is taken: the lower priority first.
    u8  priority = 0;
    Bus bus      = Bus::Effects;
};

struct MixerConfig {
    u32 output_rate = kSampleRate; // the output's (Output::sample_rate())
    u16 sound_slots = 64;          // clips the mixer can hold (SoundId < this)
    u16 voices      = 32;          // effects playing at once
};

// What the mixer did, since the start.
struct MixStats {
    u64 frames  = 0; // output frames mixed
    u64 stolen  = 0; // voices taken from a sound to play another
    u64 refused = 0; // play() with no voice to take (all of a higher priority)
    // The lowest gain the master limiter applied since the last
    // take_limiter_low() (1: it never had to act).
    f32 limiter_low = 1.0f;
};

// Mixes the game's sounds into one stereo stream of floats.
//
// Real-time invariants (the mix path, mix()): no allocation, no lock, no
// file, no exception, no wait; its cost depends only on the voices playing
// and the frames asked for. Memory is taken once, in the constructor
// (voices, buffers) and in set_clip() (a clip, at load).
//
// Everything runs on the main thread (C17 decision 4: sokol_audio's push
// mode): the game changes voices and controls between two mix() calls, and
// those changes take effect at the next mixed frame.
//
// - Effects: a fixed pool of voices. When it is full, play() takes the voice
//   of the lowest priority (at most the new one's), the quietest among
//   them, then the oldest; the taken voice fades out over kDeclick on the
//   side (a few tail voices), it is never cut. A sound of a higher priority
//   than every playing one is never taken: play() then refuses the new one.
// - Music: kMusicTracks tracks on one clock, the music frame n, counted in
//   frames of kSampleRate whatever the output's rate. Track t reads its clip
//   at n mod its length, so tracks of 30 s and 10 s stay in phase forever;
//   n advances once per output frame, even when every track is silent,
//   never restarts (a screen change, a retry or a chase start change only
//   gains). The gains come from the music controls through the MusicLaw.
// - Gains: every gain change is a Ramp in the audio domain. The music bus
//   and the effects bus have their own gains; the master stage ends with a
//   limiter (instant attack, soft release) that keeps the sum under -1 dBFS
//   instead of clipping it.
// - Pause: set_paused(true) fades everything out over kDeclick, then holds
//   every track and voice where they are (the music clock included) and
//   mixes silence; set_paused(false) fades them back in from there.
// - Output rate: at kSampleRate, samples are read as they are; at another
//   rate (a browser at 48 kHz), every source is resampled (4-point Hermite)
//   with a fixed-point position (32-bit fraction), common to every music
//   track: no drift between them.
class Mixer {
public:
    explicit Mixer(const MixerConfig& config = {});

    Mixer(const Mixer&)            = delete;
    Mixer& operator=(const Mixer&) = delete;
    Mixer(Mixer&&)                 = delete;
    Mixer& operator=(Mixer&&)      = delete;
    ~Mixer()                       = default;

    // --- Clips (at load, never in a frame that must not allocate) --------

    // Hands a decoded clip to the mixer. A slot is written once: giving a
    // clip to a slot that has one is a bug (voices may be reading it).
    Clip clear_clip(SoundId sound) noexcept; // detach a music clip and return its storage
    void set_clip(SoundId sound, Clip clip);
    [[nodiscard]] bool has_clip(SoundId sound) const noexcept;
    // Frames of a clip, 0 without one.
    [[nodiscard]] u32 clip_frames(SoundId sound) const noexcept;

    // --- Effects ---------------------------------------------------------

    // Starts a sound; an invalid id if it has no clip yet, or no voice
    // could be had (see the class comment).
    VoiceId play(SoundId sound, const PlayParams& params = {}) noexcept;
    // Fades a voice out, then frees it.
    void stop(VoiceId id, Seconds fade = kDeclick) noexcept;
    // Every voice.
    void                stop_all(Seconds fade = kDeclick) noexcept;
    void                set_volume(VoiceId id, f32 volume, Seconds ramp = kDeclick) noexcept;
    void                set_pan(VoiceId id, f32 pan) noexcept;
    void                set_pitch(VoiceId id, f32 pitch) noexcept;
    [[nodiscard]] bool  is_playing(VoiceId id) const noexcept;
    [[nodiscard]] usize playing_count() const noexcept;

    // --- Buses and master --------------------------------------------------

    void              set_bus_gain(Bus bus, f32 gain, Seconds ramp = kDeclick) noexcept;
    [[nodiscard]] f32 bus_gain(Bus bus) const noexcept; // at this instant
    void              set_master_gain(f32 gain, Seconds ramp = kDeclick) noexcept;

    // --- Music ---------------------------------------------------------------

    // Puts a clip on a track (an invalid id empties it). The track reads it
    // from the clock's position, never from its start: put tracks on before
    // their gain rises.
    void set_music_track(usize track, SoundId sound) noexcept;
    // Moves a control to `target` over `ramp` (see Ramp: from the value of
    // this instant; the same target again changes nothing).
    void              set_music_control(usize control, f32 target, Seconds ramp) noexcept;
    [[nodiscard]] f32 music_control(usize control) const noexcept;        // at this instant
    [[nodiscard]] f32 music_control_target(usize control) const noexcept; // where it goes
    [[nodiscard]] f32 music_track_gain(usize track) const noexcept;       // from the law
    void              set_music_law(MusicLaw law) noexcept;               // null: the default
    // The music frame n: frames of kSampleRate since the clock started.
    [[nodiscard]] u64 music_frame() const noexcept { return clock_frames_; }
    // The same with its fraction (an output at another rate than the clips').
    [[nodiscard]] f64 music_position() const noexcept {
        return static_cast<f64>(clock_frames_) + static_cast<f64>(clock_fraction_) / 4294967296.0;
    }
    // Starts the clock again at 0 (before the first music, never while one
    // is heard: the spec forbids restarts).
    void reset_music_clock() noexcept;

    // --- Pause ---------------------------------------------------------------

    void set_paused(bool paused) noexcept;
    // True once the fade out is over: nothing moves until set_paused(false).
    [[nodiscard]] bool is_held() const noexcept;

    // --- Real time -----------------------------------------------------------

    // Mixes `out.size() / 2` frames of interleaved stereo (left, right),
    // overwriting `out`. The only call that advances time.
    void mix(std::span<f32> out) noexcept;

    [[nodiscard]] u32             output_rate() const noexcept { return output_rate_; }
    [[nodiscard]] const MixStats& stats() const noexcept { return stats_; }
    // The limiter's lowest gain since the last call, then reset to 1.
    f32 take_limiter_low() noexcept;

private:
    enum class VoiceState : u8 { Free, Playing, Stopping };

    struct Voice {
        SoundId    sound;
        u16        generation = 0;
        VoiceState state      = VoiceState::Free;
        bool       loop       = false;
        u8         priority   = 0;
        Bus        bus        = Bus::Effects;
        f64        position   = 0.0; // in source frames
        f64        step       = 1.0; // source frames per output frame
        Ramp       gain;             // the volume, with its fades: in, out, changes
        f32        pan       = 0.0f;
        f32        pan_left  = 1.0f; // the pan's gains at the end of the last block
        f32        pan_right = 1.0f;
        u64        started   = 0; // play() order, for the oldest
    };

    struct Track {
        SoundId sound;
        f32     gain_start = 0.0f; // the law's gains at the ends of the current block
        f32     gain_end   = 0.0f;
    };

    struct Slot {
        Clip clip;
        f32  scale = 0.0f; // 1 / 32768 once a clip is there
    };

    [[nodiscard]] Voice*       find(VoiceId id) noexcept;
    [[nodiscard]] const Voice* find(VoiceId id) const noexcept;
    [[nodiscard]] Voice*       take_voice(u8 priority) noexcept;
    void                       retire(Voice& voice) noexcept; // to a tail voice, fading out
    [[nodiscard]] u32          frames_of(Seconds seconds) const noexcept;
    void                       mix_block(std::span<f32> out, u32 frames) noexcept;
    void                       mix_tracks(u32 frames) noexcept;
    void                       mix_track(const Track& track, u32 frames) noexcept;
    void                       mix_track_resampled(const Track& track, u32 frames) noexcept;
    void                       mix_voice(Voice& voice, u32 frames) noexcept;
    void                       update_law(u32 frames) noexcept;

    u32 output_rate_;
    // Source frames per output frame, 32.32 fixed point (1.0 at 44.1 kHz).
    u64 clock_step_;

    std::vector<Slot>  slots_;
    std::vector<Voice> voices_;
    std::vector<Voice> tails_; // taken voices fading out
    u64                plays_ = 0;

    std::array<Track, kMusicTracks>  tracks_{};
    std::array<Ramp, kMusicControls> controls_{};
    MusicLaw                         law_            = nullptr;
    u64                              clock_frames_   = 0; // n
    u32                              clock_fraction_ = 0; // n's fraction, of 2^32

    std::array<Ramp, kBusCount> buses_{Ramp{1.0f}, Ramp{1.0f}};
    Ramp                        master_{1.0f};
    Ramp                        pause_{1.0f}; // 0 when paused
    bool                        held_         = false;
    f32                         limiter_gain_ = 1.0f;
    f32                         limiter_release_; // per frame, towards 1

    // One block of each bus, interleaved stereo.
    std::array<std::array<f32, 2 * usize{kLawBlock}>, kBusCount> bus_buffers_{};

    MixStats stats_;
};

} // namespace g2t::audio
