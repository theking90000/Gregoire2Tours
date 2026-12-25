#pragma once

#include <g2t/audio/clip.hpp>
#include <g2t/audio/mixer.hpp>
#include <g2t/core/types.hpp>

#include <array>
#include <span>
#include <vector>

namespace g2t::audio {

// Voices the game can address at once through LiveMixer (its own ids, mapped
// to the mixer's on the audio side): every voice playing, and the plays
// still on their way.
inline constexpr u16 kVoiceHandles = 128;

// One order from the game to the audio side (C20 T6): LiveMixer's calls,
// copied through a queue between threads (or posted to a browser's audio
// worklet). Plain data: what each kind reads is said beside each field.
struct Order {
    enum class Kind : u8 {
        Stamp,        // time: when the batch's first order was given (wait measured)
        SetClip,      // sound (the clip itself goes by another way)
        Play,         // sound, voice, value = volume, pan, pitch, seconds = fade in,
                      // index = priority, flag = loop, bus
        Stop,         // voice, seconds = fade
        StopAll,      // seconds = fade
        Volume,       // voice, value, seconds = ramp
        Pan,          // voice, pan
        Pitch,        // voice, pitch
        BusGain,      // index = bus, value, seconds = ramp
        MasterGain,   // value, seconds = ramp
        MusicTrack,   // index = track, sound
        MusicControl, // index = control, value = target, seconds = ramp
        MusicLaw,     // law (a function of this program: see LiveMixer::set_music_law)
        ResetClock,   //
        ClearClip,    // sound: retired music only
        Pause,        // flag = paused
    };

    Kind kind  = Kind::Stamp;
    u8   index = 0;
    bool flag  = false;
    Bus  bus   = Bus::Effects;
    // NOLINTNEXTLINE(readability-redundant-member-init): lets designated initializers leave it out
    SoundId sound{};
    // The game's handle (LiveMixer), not the mixer's.
    // NOLINTNEXTLINE(readability-redundant-member-init): lets designated initializers leave it out
    VoiceId  voice{};
    f32      value   = 0.0f;
    f32      pan     = 0.0f;
    f32      pitch   = 1.0f;
    f32      seconds = 0.0f;
    f64      time    = 0.0;
    MusicLaw law     = nullptr;
};

// The audio side of LiveMixer: the mixer, and the game's voice handles
// mapped to its voices. Applies orders, mixes, and says which handles ended
// (a sound played out, a voice stolen or refused) so that the game can know.
// Lives on the thread that renders; a host that renders elsewhere (the
// browser's audio worklet, C20 T6) has its own.
//
// Real-time: apply(), set_clip() (a move) and mix() never allocate, lock
// nor wait; memory is taken in the constructor.
class MixerBack {
public:
    explicit MixerBack(const MixerConfig& config);

    // Every order but SetClip, whose clip comes through set_clip().
    void apply(const Order& order) noexcept;
    // A clip given at a SetClip order (moved in: no allocation).
    void set_clip(SoundId sound, Clip&& clip) noexcept;

    Clip clear_clip(SoundId sound) noexcept { return mixer_.clear_clip(sound); }
    // Mixes, then notes the handles that ended during it.
    void mix(std::span<f32> out) noexcept;

    // The handles that ended since the last take_ended() (played out,
    // stolen, refused): each with the generation it was played under.
    // Clears the list; the span is good until the next apply() or mix().
    [[nodiscard]] std::span<const VoiceId> take_ended() noexcept;

    [[nodiscard]] const Mixer& mixer() const noexcept { return mixer_; }
    [[nodiscard]] Mixer&       mixer() noexcept { return mixer_; }

private:
    struct Bound {
        VoiceId voice;          // the mixer's
        u16     generation = 0; // the game's, for this handle
        bool    live       = false;
    };

    [[nodiscard]] Bound* bound(VoiceId handle) noexcept;
    void                 end(u16 index) noexcept;

    Mixer                              mixer_;
    std::array<Bound, kVoiceHandles>   bound_{};
    std::array<VoiceId, kVoiceHandles> ended_{};
    usize                              ended_count_ = 0;
};

} // namespace g2t::audio
