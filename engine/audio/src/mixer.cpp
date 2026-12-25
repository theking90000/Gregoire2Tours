#include <g2t/audio/mixer.hpp>
#include <g2t/core/assert.hpp>
#include <g2t/core/math/scalar.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace g2t::audio {

namespace {

// -1 dBFS: the limiter's ceiling (the synthesised sounds peak there too).
constexpr f32 kLimiterCeiling = 0.891251f;
// How fast the limiter lets go once the peak is gone.
constexpr f64 kLimiterRelease = 0.08;
// Voices taken from a sound fade out on the side, in these.
constexpr usize kTailVoices  = 8;
constexpr f32   kSampleScale = 1.0f / 32768.0f;
// The music clock's position: 32.32 fixed point.
constexpr u32 kFractionBits = 32u;
constexpr u64 kUnitStep     = u64{1} << kFractionBits;
constexpr u64 kFractionMask = kUnitStep - 1u;
constexpr f64 kFractionUnit = 4294967296.0; // 2^32

// A sample of a clip as a float in the clip's 16-bit scale.
[[nodiscard]] f32 sample(const Clip& clip, usize frame, u32 channel) noexcept {
    return static_cast<f32>(clip.samples[(frame * clip.channels) + channel]);
}

void default_law(std::span<const f32, kMusicControls> controls,
                 std::span<f32, kMusicTracks>         gains) noexcept {
    for (usize i = 0; i < kMusicTracks; ++i) {
        gains[i] = i < kMusicControls ? controls[i] : 0.0f;
    }
}

// 4-point, 3rd-order Hermite interpolation between x0 and x1 (t in [0, 1)):
// smoother than linear for a pitched or resampled sound, cheap enough for a
// phone (a handful of multiplications per sample).
[[nodiscard]] f32 hermite(f32 xm1, f32 x0, f32 x1, f32 x2, f32 t) noexcept {
    const f32 c = (x1 - xm1) * 0.5f;
    const f32 v = x0 - x1;
    const f32 w = c + v;
    const f32 a = w + v + (x2 - x0) * 0.5f;
    const f32 b = w + a;
    return (((a * t) - b) * t + c) * t + x0;
}

// A sample of a clip, 0 outside it unless it loops.
[[nodiscard]] f32 sample_at(const Clip& clip, i64 frame, u32 channel, bool loop) noexcept {
    const auto frames = static_cast<i64>(clip.frames);
    if (loop) {
        frame %= frames;
        if (frame < 0) {
            frame += frames;
        }
    } else if (frame < 0 || frame >= frames) {
        return 0.0f;
    }
    return sample(clip, static_cast<usize>(frame), channel);
}

// The interpolated sample between `at` and `at + 1`; reads the four
// neighbours directly away from the clip's ends (the common case).
[[nodiscard]] f32 interpolate(const Clip& clip, i64 at, f32 t, u32 channel, bool loop) noexcept {
    if (at >= 1 && at + 2 < static_cast<i64>(clip.frames)) {
        const auto frame = static_cast<usize>(at);
        return hermite(sample(clip, frame - 1, channel), sample(clip, frame, channel),
                       sample(clip, frame + 1, channel), sample(clip, frame + 2, channel), t);
    }
    return hermite(sample_at(clip, at - 1, channel, loop), sample_at(clip, at, channel, loop),
                   sample_at(clip, at + 1, channel, loop), sample_at(clip, at + 2, channel, loop),
                   t);
}

// Constant-power pan for a mono source: unity on both sides in the middle,
// +3 dB on the near side and silence on the far one at an end (the power
// stays the same); a stereo source keeps its own image and only loses the
// far side.
void pan_gains(f32 pan, u32 channels, f32& left, f32& right) noexcept {
    if (channels == 1) {
        const f32 angle = (pan + 1.0f) * (kPi / 4.0f);
        left            = std::numbers::sqrt2_v<f32> * std::cos(angle);
        right           = std::numbers::sqrt2_v<f32> * std::sin(angle);
    } else {
        left  = std::min(1.0f, 1.0f - pan);
        right = std::min(1.0f, 1.0f + pan);
    }
}

} // namespace

bool is_playable(const Clip& clip) noexcept {
    return (clip.channels == 1 || clip.channels == 2) && clip.frames > 0 &&
           clip.samples.size() == static_cast<usize>(clip.frames) * clip.channels;
}

Mixer::Mixer(const MixerConfig& config)
    : output_rate_(config.output_rate),
      // Rounded to the nearest: off by less than 2^-33 frame per output frame.
      clock_step_(((static_cast<u64>(kSampleRate) << kFractionBits) + config.output_rate / 2) /
                  std::max<u64>(config.output_rate, 1)),
      slots_(config.sound_slots), voices_(config.voices), tails_(kTailVoices),
      limiter_release_(static_cast<f32>(
          1.0 - std::exp(-1.0 / (kLimiterRelease * std::max<u32>(config.output_rate, 1))))) {
    G2T_ASSERT(config.output_rate >= 8'000 && config.output_rate <= 192'000,
               "an output rate of a sound card");
    G2T_ASSERT(config.voices > 0 && config.voices < VoiceId::kNone);
    G2T_ASSERT(config.sound_slots < SoundId::kNone);
    update_law(0);
    update_law(0); // both ends of the first block
}

// --- Clips ---------------------------------------------------------------------

void Mixer::set_clip(SoundId sound, Clip clip) {
    G2T_ASSERT(sound.index < slots_.size(), "a sound slot of the mixer");
    G2T_ASSERT(is_playable(clip), "a decoded clip");
    if (sound.index >= slots_.size() || !is_playable(clip)) {
        return;
    }
    Slot& slot = slots_[sound.index];
    G2T_ASSERT(slot.clip.empty(), "a slot is written once");
    slot.clip  = std::move(clip);
    slot.scale = kSampleScale;
}

Clip Mixer::clear_clip(SoundId sound) noexcept {
    if (!has_clip(sound)) {
        return {};
    }
    for (auto& track : tracks_) {
        if (track.sound == sound) {
            track.sound = {};
        }
    }
    Clip retired;
    std::swap(retired, slots_[sound.index].clip);
    return retired;
}

bool Mixer::has_clip(SoundId sound) const noexcept {
    return sound.index < slots_.size() && !slots_[sound.index].clip.empty();
}

u32 Mixer::clip_frames(SoundId sound) const noexcept {
    return has_clip(sound) ? slots_[sound.index].clip.frames : 0;
}

// --- Effects -------------------------------------------------------------------

u32 Mixer::frames_of(Seconds seconds) const noexcept {
    if (!(seconds > 0.0)) {
        return 0;
    }
    return static_cast<u32>(std::min(std::lround(seconds * output_rate_), long{1'073'741'824}));
}

Mixer::Voice* Mixer::find(VoiceId id) noexcept {
    if (id.index >= voices_.size()) {
        return nullptr;
    }
    Voice& voice = voices_[id.index];
    return voice.state != VoiceState::Free && voice.generation == id.generation ? &voice : nullptr;
}

const Mixer::Voice* Mixer::find(VoiceId id) const noexcept {
    return const_cast<Mixer*>(this)->find(id); // NOLINT(cppcoreguidelines-pro-type-const-cast)
}

Mixer::Voice* Mixer::take_voice(u8 priority) noexcept {
    Voice* best = nullptr;
    for (Voice& voice : voices_) {
        if (voice.state == VoiceState::Free) {
            return &voice;
        }
        if (voice.priority > priority) {
            continue;
        }
        // The lowest priority, then the quietest, then the oldest.
        const auto rank = [](const Voice& v) {
            return std::tuple{v.priority, v.gain.value(), v.started};
        };
        if (best == nullptr || rank(voice) < rank(*best)) {
            best = &voice;
        }
    }
    if (best != nullptr) {
        retire(*best);
        ++stats_.stolen;
    }
    return best;
}

void Mixer::retire(Voice& voice) noexcept {
    // A free tail voice, else the one closest to silence.
    Voice* tail = &tails_.front();
    for (Voice& candidate : tails_) {
        if (candidate.state == VoiceState::Free) {
            tail = &candidate;
            break;
        }
        if (candidate.gain.value() < tail->gain.value()) {
            tail = &candidate;
        }
    }
    *tail       = voice;
    tail->state = VoiceState::Stopping;
    tail->gain.set(0.0f, std::max<u32>(frames_of(kDeclick), 1));
    voice.state = VoiceState::Free;
    ++voice.generation;
}

VoiceId Mixer::play(SoundId sound, const PlayParams& params) noexcept {
    G2T_ASSERT(params.volume >= 0.0f && params.pitch > 0.0f, "a volume and a pitch");
    G2T_ASSERT(params.pan >= -1.0f && params.pan <= 1.0f, "a pan in [-1, 1]");
    if (!has_clip(sound)) {
        return {};
    }
    Voice* voice = take_voice(params.priority);
    if (voice == nullptr) {
        ++stats_.refused;
        return {};
    }
    const u16 generation = voice->generation;
    *voice               = Voice{
        .sound      = sound,
        .generation = generation,
        .state      = VoiceState::Playing,
        .loop       = params.loop,
        .priority   = params.priority,
        .bus        = params.bus,
        .position   = 0.0,
        .step       = static_cast<f64>(std::max(params.pitch, 1e-3f)) * kSampleRate / output_rate_,
        .gain       = Ramp{},
        .pan        = clamp(params.pan, -1.0f, 1.0f),
        .pan_left   = 1.0f,
        .pan_right  = 1.0f,
        .started    = plays_++,
    };
    const f32 volume = std::max(params.volume, 0.0f);
    voice->gain.jump(params.fade_in > 0.0 ? 0.0f : volume);
    voice->gain.set(volume, frames_of(params.fade_in));
    pan_gains(voice->pan, slots_[sound.index].clip.channels, voice->pan_left, voice->pan_right);
    return {static_cast<u16>(voice - voices_.data()), generation};
}

void Mixer::stop(VoiceId id, Seconds fade) noexcept {
    if (Voice* voice = find(id)) {
        voice->state = VoiceState::Stopping;
        voice->gain.set(0.0f, frames_of(fade));
    }
}

void Mixer::stop_all(Seconds fade) noexcept {
    for (const Voice& voice : voices_) {
        if (voice.state != VoiceState::Free) {
            stop({static_cast<u16>(&voice - voices_.data()), voice.generation}, fade);
        }
    }
}

void Mixer::set_volume(VoiceId id, f32 volume, Seconds ramp) noexcept {
    G2T_ASSERT(volume >= 0.0f);
    Voice* voice = find(id);
    if (voice != nullptr && voice->state == VoiceState::Playing) {
        voice->gain.set(std::max(volume, 0.0f), frames_of(ramp));
    }
}

void Mixer::set_pan(VoiceId id, f32 pan) noexcept {
    G2T_ASSERT(pan >= -1.0f && pan <= 1.0f);
    if (Voice* voice = find(id)) {
        voice->pan = clamp(pan, -1.0f, 1.0f); // reached over the next block
    }
}

void Mixer::set_pitch(VoiceId id, f32 pitch) noexcept {
    G2T_ASSERT(pitch > 0.0f);
    if (Voice* voice = find(id)) {
        voice->step = static_cast<f64>(std::max(pitch, 1e-3f)) * kSampleRate / output_rate_;
    }
}

bool Mixer::is_playing(VoiceId id) const noexcept {
    return find(id) != nullptr;
}

usize Mixer::playing_count() const noexcept {
    return static_cast<usize>(std::ranges::count_if(
        voices_, [](const Voice& voice) { return voice.state != VoiceState::Free; }));
}

// --- Buses -----------------------------------------------------------------------

void Mixer::set_bus_gain(Bus bus, f32 gain, Seconds ramp) noexcept {
    G2T_ASSERT(gain >= 0.0f);
    buses_[static_cast<usize>(bus)].set(std::max(gain, 0.0f), frames_of(ramp));
}

f32 Mixer::bus_gain(Bus bus) const noexcept {
    return buses_[static_cast<usize>(bus)].value();
}

void Mixer::set_master_gain(f32 gain, Seconds ramp) noexcept {
    G2T_ASSERT(gain >= 0.0f);
    master_.set(std::max(gain, 0.0f), frames_of(ramp));
}

// --- Music -------------------------------------------------------------------------

void Mixer::set_music_track(usize track, SoundId sound) noexcept {
    G2T_ASSERT(track < kMusicTracks);
    G2T_ASSERT(!sound.is_valid() || has_clip(sound), "a track plays a loaded clip");
    if (track < kMusicTracks) {
        tracks_[track].sound = has_clip(sound) ? sound : SoundId{};
    }
}

void Mixer::set_music_control(usize control, f32 target, Seconds ramp) noexcept {
    G2T_ASSERT(control < kMusicControls);
    if (control < kMusicControls) {
        controls_[control].set(target, frames_of(ramp));
    }
}

f32 Mixer::music_control(usize control) const noexcept {
    G2T_ASSERT(control < kMusicControls);
    return control < kMusicControls ? controls_[control].value() : 0.0f;
}

f32 Mixer::music_control_target(usize control) const noexcept {
    G2T_ASSERT(control < kMusicControls);
    return control < kMusicControls ? controls_[control].target() : 0.0f;
}

f32 Mixer::music_track_gain(usize track) const noexcept {
    G2T_ASSERT(track < kMusicTracks);
    return track < kMusicTracks ? tracks_[track].gain_end : 0.0f;
}

void Mixer::set_music_law(MusicLaw law) noexcept {
    law_ = law;
}

void Mixer::reset_music_clock() noexcept {
    clock_frames_   = 0;
    clock_fraction_ = 0;
}

void Mixer::update_law(u32 frames) noexcept {
    std::array<f32, kMusicControls> values{};
    for (usize i = 0; i < kMusicControls; ++i) {
        controls_[i].advance(frames);
        values[i] = controls_[i].value();
    }
    std::array<f32, kMusicTracks> gains{};
    (law_ != nullptr ? law_ : default_law)(values, gains);
    for (usize i = 0; i < kMusicTracks; ++i) {
        tracks_[i].gain_start = tracks_[i].gain_end;
        tracks_[i].gain_end   = std::max(gains[i], 0.0f);
    }
}

// --- Pause ---------------------------------------------------------------------------

void Mixer::set_paused(bool paused) noexcept {
    pause_.set(paused ? 0.0f : 1.0f, frames_of(kDeclick));
    if (!paused) {
        held_ = false;
    }
}

bool Mixer::is_held() const noexcept {
    return held_;
}

f32 Mixer::take_limiter_low() noexcept {
    const f32 low      = stats_.limiter_low;
    stats_.limiter_low = 1.0f;
    return low;
}

// --- Real time ---------------------------------------------------------------------

void Mixer::mix(std::span<f32> out) noexcept {
    G2T_ASSERT(out.size() % 2 == 0, "interleaved stereo");
    const usize frames = out.size() / 2;
    for (usize done = 0; done < frames; done += kLawBlock) {
        const auto block = static_cast<u32>(std::min<usize>(kLawBlock, frames - done));
        mix_block(out.subspan(2 * done, 2 * static_cast<usize>(block)), block);
    }
    stats_.frames += frames;
}

void Mixer::mix_block(std::span<f32> out, u32 frames) noexcept {
    if (held_) {
        std::ranges::fill(out, 0.0f);
        return;
    }
    for (auto& buffer : bus_buffers_) {
        std::ranges::fill(buffer, 0.0f);
    }
    // The law at the block's end; its gains are interpolated across it.
    update_law(frames);
    mix_tracks(frames);
    for (Voice& voice : voices_) {
        if (voice.state != VoiceState::Free) {
            mix_voice(voice, frames);
        }
    }
    for (Voice& voice : tails_) {
        if (voice.state != VoiceState::Free) {
            mix_voice(voice, frames);
        }
    }

    const auto& music        = bus_buffers_[static_cast<usize>(Bus::Music)];
    const auto& effects      = bus_buffers_[static_cast<usize>(Bus::Effects)];
    Ramp&       music_gain   = buses_[static_cast<usize>(Bus::Music)];
    Ramp&       effects_gain = buses_[static_cast<usize>(Bus::Effects)];
    f32         low          = stats_.limiter_low;
    for (usize i = 0; i < frames; ++i) {
        const f32 gain  = master_.next() * pause_.next();
        const f32 gm    = music_gain.next() * gain;
        const f32 ge    = effects_gain.next() * gain;
        const f32 left  = (music[2 * i] * gm) + (effects[2 * i] * ge);
        const f32 right = (music[(2 * i) + 1] * gm) + (effects[(2 * i) + 1] * ge);
        // Instant attack: the output never goes past the ceiling; then a
        // smooth release back to 1.
        const f32 peak = std::max(std::abs(left), std::abs(right));
        const f32 need = peak > kLimiterCeiling ? kLimiterCeiling / peak : 1.0f;
        limiter_gain_  = std::min(need, limiter_gain_ + (1.0f - limiter_gain_) * limiter_release_);
        low            = std::min(low, limiter_gain_);
        out[2 * i]     = clamp(left * limiter_gain_, -1.0f, 1.0f);
        out[(2 * i) + 1] = clamp(right * limiter_gain_, -1.0f, 1.0f);
    }
    stats_.limiter_low = low;
    if (pause_.target() == 0.0f && !pause_.moving()) {
        held_ = true; // faded out: from now on nothing moves
    }
}

void Mixer::mix_tracks(u32 frames) noexcept {
    for (const Track& track : tracks_) {
        if (!track.sound.is_valid() || (track.gain_start == 0.0f && track.gain_end == 0.0f)) {
            continue; // silent: its place on the clock moves on all the same
        }
        if (clock_step_ == kUnitStep) {
            mix_track(track, frames);
        } else {
            mix_track_resampled(track, frames);
        }
    }
    // The clock moves on, heard or not.
    const u64 fraction =
        clock_fraction_ + (static_cast<u64>(frames) * (clock_step_ & kFractionMask));
    clock_frames_ +=
        (static_cast<u64>(frames) * (clock_step_ >> kFractionBits)) + (fraction >> kFractionBits);
    clock_fraction_ = static_cast<u32>(fraction & kFractionMask);
}

void Mixer::mix_track(const Track& track, u32 frames) noexcept {
    // At the clips' rate: sample for sample, wrapping wherever the loop ends
    // inside the block.
    auto&       bus    = bus_buffers_[static_cast<usize>(Bus::Music)];
    const Slot& slot   = slots_[track.sound.index];
    const Clip& clip   = slot.clip;
    const bool  stereo = clip.channels == 2;
    const f32   delta  = (track.gain_end - track.gain_start) / static_cast<f32>(frames);
    auto        index  = static_cast<usize>(clock_frames_ % clip.frames);
    for (usize i = 0; i < frames; ++i) {
        const f32 gain  = (track.gain_start + delta * static_cast<f32>(i)) * slot.scale;
        const f32 left  = sample(clip, index, 0);
        const f32 right = stereo ? sample(clip, index, 1) : left;
        bus[2 * i] += left * gain;
        bus[(2 * i) + 1] += right * gain;
        if (++index == clip.frames) {
            index = 0;
        }
    }
}

void Mixer::mix_track_resampled(const Track& track, u32 frames) noexcept {
    // The same fixed-point position as every other track: no drift between them.
    auto&       bus      = bus_buffers_[static_cast<usize>(Bus::Music)];
    const Slot& slot     = slots_[track.sound.index];
    const Clip& clip     = slot.clip;
    const bool  stereo   = clip.channels == 2;
    const f32   delta    = (track.gain_end - track.gain_start) / static_cast<f32>(frames);
    u64         whole    = clock_frames_;
    u64         fraction = clock_fraction_;
    for (usize i = 0; i < frames; ++i) {
        const f32  gain = (track.gain_start + delta * static_cast<f32>(i)) * slot.scale;
        const auto at   = static_cast<i64>(whole % clip.frames);
        const auto t    = static_cast<f32>(static_cast<f64>(fraction) / kFractionUnit);
        const f32  left = interpolate(clip, at, t, 0, true);
        bus[2 * i] += left * gain;
        bus[(2 * i) + 1] += (stereo ? interpolate(clip, at, t, 1, true) : left) * gain;
        fraction += clock_step_ & kFractionMask;
        whole += (clock_step_ >> kFractionBits) + (fraction >> kFractionBits);
        fraction &= kFractionMask;
    }
}

void Mixer::mix_voice(Voice& voice, u32 frames) noexcept {
    const Slot& slot   = slots_[voice.sound.index];
    const Clip& clip   = slot.clip;
    const auto  length = static_cast<f64>(clip.frames);
    const bool  stereo = clip.channels == 2;
    auto&       bus    = bus_buffers_[static_cast<usize>(voice.bus)];

    // The pan moves to its new gains across the block.
    f32 to_left  = 0.0f;
    f32 to_right = 0.0f;
    pan_gains(voice.pan, clip.channels, to_left, to_right);
    const f32 inverse    = 1.0f / static_cast<f32>(frames);
    const f32 left_step  = (to_left - voice.pan_left) * inverse;
    const f32 right_step = (to_right - voice.pan_right) * inverse;

    bool ended = false;
    for (usize i = 0; i < frames; ++i) {
        if (!voice.loop && voice.position >= length) {
            ended = true;
            break;
        }
        const f32 gain  = voice.gain.next() * slot.scale;
        f32       left  = 0.0f;
        f32       right = 0.0f;
        const f64 floor = std::floor(voice.position);
        if (voice.step == 1.0 && floor == voice.position) {
            const auto index = static_cast<usize>(voice.position);
            left             = sample(clip, index, 0);
            right            = stereo ? sample(clip, index, 1) : left;
        } else {
            const auto at   = static_cast<i64>(floor);
            const auto t    = static_cast<f32>(voice.position - floor);
            const auto read = [&](u32 channel) {
                return interpolate(clip, at, t, channel, voice.loop);
            };
            left  = read(0);
            right = stereo ? read(1) : left;
        }
        const f32 pan_left  = voice.pan_left + left_step * static_cast<f32>(i);
        const f32 pan_right = voice.pan_right + right_step * static_cast<f32>(i);
        bus[2 * i] += left * gain * pan_left;
        bus[(2 * i) + 1] += right * gain * pan_right;

        voice.position += voice.step;
        if (voice.loop && voice.position >= length) {
            voice.position = std::fmod(voice.position, length);
        }
        if (voice.state == VoiceState::Stopping && !voice.gain.moving() &&
            voice.gain.value() == 0.0f) {
            ended = true;
            break;
        }
    }
    voice.pan_left  = to_left;
    voice.pan_right = to_right;
    if (ended) {
        voice.state = VoiceState::Free;
        ++voice.generation;
    }
}

} // namespace g2t::audio
