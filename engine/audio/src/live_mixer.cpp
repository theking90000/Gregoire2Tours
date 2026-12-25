#include <g2t/audio/live_mixer.hpp>
#include <g2t/core/assert.hpp>
#include <g2t/core/log.hpp>

#include "steady_seconds.hpp"

#include <algorithm>
#include <utility>

namespace g2t::audio {

static_assert(LiveMixer::kBatch + 1 <= LiveMixer::kQueue, "a batch and its stamp fit the queue");
static_assert(LiveMixer::kReserve < LiveMixer::kBatch);

namespace {

// Orders whose loss would leave a sound playing for ever, or the music
// wrong for good: the game gives them once. They always find a place.
[[nodiscard]] bool must_arrive(Order::Kind kind) noexcept {
    using Kind = Order::Kind;
    return kind == Kind::Stop || kind == Kind::StopAll || kind == Kind::ResetClock ||
           kind == Kind::MusicLaw;
}

// Whether `later` makes `earlier` useless: the same change of the same
// thing, of which only the last counts. Never a play (each is a sound).
[[nodiscard]] bool supersedes(const Order& later, const Order& earlier) noexcept {
    using Kind = Order::Kind;
    if (later.kind != earlier.kind) {
        return false;
    }
    switch (later.kind) {
    case Kind::Stop:
    case Kind::Volume:
    case Kind::Pan:
    case Kind::Pitch: return later.voice == earlier.voice;
    case Kind::BusGain:
    case Kind::MusicTrack:
    case Kind::MusicControl: return later.index == earlier.index;
    case Kind::StopAll:
    case Kind::MasterGain:
    case Kind::MusicLaw:
    case Kind::ResetClock:
    case Kind::Pause: return true;
    case Kind::Stamp:
    case Kind::ClearClip:
    case Kind::SetClip:
    case Kind::Play: return false;
    }
    return false;
}

} // namespace

LiveMixer::LiveMixer(const MixerConfig& config)
    : output_rate_(config.output_rate), clip_frames_(config.sound_slots, 0),
      clip_sent_(config.sound_slots, Transfer::Pending), clips_(config.sound_slots),
      retired_(config.sound_slots), back_(config) {
    bus_target_.fill(1.0f); // the mixer's buses start at 1, its controls at 0
}

// --- Game side: clips ------------------------------------------------------------

void LiveMixer::set_clip(SoundId sound, Clip clip) {
    G2T_ASSERT(sound.index < clips_.size(), "a sound slot of the mixer");
    G2T_ASSERT(is_playable(clip), "a decoded clip");
    if (sound.index >= clips_.size() || clip_sent_[sound.index] != Transfer::Pending ||
        !is_playable(clip) || clip_frames_[sound.index] != 0) {
        G2T_ASSERT(sound.index >= clips_.size() || clip_frames_[sound.index] == 0,
                   "a slot is written once");
        return;
    }
    clip_frames_[sound.index] = clip.frames;
    clips_[sound.index]       = std::move(clip);
    ++clips_to_send_;
}

bool LiveMixer::clear_clip(SoundId sound) noexcept {
    const usize i = sound.index;
    if (i >= clips_.size()) {
        return false;
    }
    if (clip_sent_[i] == Transfer::Retiring) {
        if (!retired_[i].exchange(false, std::memory_order_acquire)) {
            return false;
        }
        clips_[i]     = {};
        clip_sent_[i] = Transfer::Pending;
        return true;
    }
    if (!has_clip(sound)) {
        return true;
    }
    if (batch_count_ != 0 || clip_sent_[i] == Transfer::Pending) {
        return false;
    }
    const Order order{.kind = Order::Kind::ClearClip, .sound = sound};
    const bool  remote = is_remote();
    if (!(remote ? remote_.send(remote_.user, std::span(&order, 1)) : queue_.push(order))) {
        return false;
    }
    std::ranges::replace(track_, sound, SoundId{});
    clip_frames_[i] = 0;
    clip_sent_[i]   = remote ? Transfer::Pending : Transfer::Retiring;
    return remote;
}

bool LiveMixer::has_clip(SoundId sound) const noexcept {
    return clip_frames(sound) != 0;
}

u32 LiveMixer::clip_frames(SoundId sound) const noexcept {
    return sound.index < clip_frames_.size() ? clip_frames_[sound.index] : 0;
}

// --- Game side: voices -------------------------------------------------------------

bool LiveMixer::owns(VoiceId id) const noexcept {
    return id.index < kVoiceHandles && busy_[id.index] && generation_[id.index] == id.generation;
}

bool LiveMixer::is_playing(VoiceId id) const noexcept {
    // Ended: reported by the audio side (or by poll_remote(), from over there).
    return owns(id) && ended_[id.index].load(std::memory_order_acquire) != id.generation;
}

VoiceId LiveMixer::play(SoundId sound, const PlayParams& params) noexcept {
    G2T_ASSERT(params.volume >= 0.0f && params.pitch > 0.0f, "a volume and a pitch");
    G2T_ASSERT(params.pan >= -1.0f && params.pan <= 1.0f, "a pan in [-1, 1]");
    if (!has_clip(sound)) {
        return {};
    }
    // A handle the audio side has finished with (or never used).
    for (u16 tried = 0; tried < kVoiceHandles; ++tried) {
        const u16 index = next_handle_;
        next_handle_    = static_cast<u16>((next_handle_ + 1) % kVoiceHandles);
        if (busy_[index] && ended_[index].load(std::memory_order_acquire) != generation_[index]) {
            continue;
        }
        if (batch_count_ >= kBatch - kReserve) {
            break; // no room for the order (the stops' is kept): dropped below
        }
        busy_[index] = true;
        ++generation_[index];
        const VoiceId handle{index, generation_[index]};
        sent_[index] = {.volume = params.volume, .pan = params.pan, .pitch = params.pitch};
        static_cast<void>(post({
            .kind    = Order::Kind::Play,
            .index   = params.priority,
            .flag    = params.loop,
            .bus     = params.bus,
            .sound   = sound,
            .voice   = handle,
            .value   = params.volume,
            .pan     = params.pan,
            .pitch   = params.pitch,
            .seconds = static_cast<f32>(params.fade_in),
        }));
        return handle;
    }
    ++dropped_;
    return {};
}

void LiveMixer::stop(VoiceId id, Seconds fade) noexcept {
    if (is_playing(id)) {
        static_cast<void>(
            post({.kind = Order::Kind::Stop, .voice = id, .seconds = static_cast<f32>(fade)}));
    }
}

void LiveMixer::stop_all(Seconds fade) noexcept {
    static_cast<void>(post({.kind = Order::Kind::StopAll, .seconds = static_cast<f32>(fade)}));
}

void LiveMixer::set_volume(VoiceId id, f32 volume, Seconds ramp) noexcept {
    G2T_ASSERT(volume >= 0.0f);
    if (is_playing(id) && sent_[id.index].volume != volume &&
        post({
            .kind    = Order::Kind::Volume,
            .voice   = id,
            .value   = volume,
            .seconds = static_cast<f32>(ramp),
        })) {
        sent_[id.index].volume = volume;
    }
}

void LiveMixer::set_pan(VoiceId id, f32 pan) noexcept {
    G2T_ASSERT(pan >= -1.0f && pan <= 1.0f);
    if (is_playing(id) && sent_[id.index].pan != pan &&
        post({.kind = Order::Kind::Pan, .voice = id, .pan = pan})) {
        sent_[id.index].pan = pan;
    }
}

void LiveMixer::set_pitch(VoiceId id, f32 pitch) noexcept {
    G2T_ASSERT(pitch > 0.0f);
    if (is_playing(id) && sent_[id.index].pitch != pitch &&
        post({.kind = Order::Kind::Pitch, .voice = id, .pitch = pitch})) {
        sent_[id.index].pitch = pitch;
    }
}

// --- Game side: buses, music, pause ---------------------------------------------------

void LiveMixer::set_bus_gain(Bus bus, f32 gain, Seconds ramp) noexcept {
    G2T_ASSERT(gain >= 0.0f);
    const auto index = static_cast<usize>(bus);
    // The mixer's ramp ignores a target it has: so does this.
    if (index < kBusCount && bus_target_[index] != gain &&
        post({
            .kind    = Order::Kind::BusGain,
            .index   = static_cast<u8>(index),
            .value   = gain,
            .seconds = static_cast<f32>(ramp),
        })) {
        bus_target_[index] = gain;
    }
}

void LiveMixer::set_master_gain(f32 gain, Seconds ramp) noexcept {
    G2T_ASSERT(gain >= 0.0f);
    if (master_target_ != gain && post({
                                      .kind    = Order::Kind::MasterGain,
                                      .value   = gain,
                                      .seconds = static_cast<f32>(ramp),
                                  })) {
        master_target_ = gain;
    }
}

void LiveMixer::set_music_track(usize track, SoundId sound) noexcept {
    G2T_ASSERT(track < kMusicTracks);
    G2T_ASSERT(!sound.is_valid() || has_clip(sound), "a track plays a loaded clip");
    if (track < kMusicTracks && track_[track] != sound &&
        post({.kind = Order::Kind::MusicTrack, .index = static_cast<u8>(track), .sound = sound})) {
        track_[track] = sound;
    }
}

void LiveMixer::set_music_control(usize control, f32 target, Seconds ramp) noexcept {
    G2T_ASSERT(control < kMusicControls);
    if (control < kMusicControls && control_target_[control] != target &&
        post({
            .kind    = Order::Kind::MusicControl,
            .index   = static_cast<u8>(control),
            .value   = target,
            .seconds = static_cast<f32>(ramp),
        })) {
        control_target_[control] = target;
    }
}

void LiveMixer::set_music_law(MusicLaw law) noexcept {
    static_cast<void>(post({.kind = Order::Kind::MusicLaw, .law = law}));
}

void LiveMixer::reset_music_clock() noexcept {
    static_cast<void>(post({.kind = Order::Kind::ResetClock}));
}

void LiveMixer::set_paused(bool paused) noexcept {
    if (paused != paused_ && post({.kind = Order::Kind::Pause, .flag = paused})) {
        paused_ = paused;
    }
}

// --- Game side: sending ----------------------------------------------------------------

bool LiveMixer::post(const Order& order) noexcept {
    // The audio side has not read for a long while: what the order makes
    // useless goes first, and the stops keep their own places.
    const usize room = must_arrive(order.kind) ? kBatch : kBatch - kReserve;
    if (batch_count_ >= room) {
        if (replace(order)) {
            return true;
        }
        ++dropped_;
        return false;
    }
    if (batch_count_ == 0) {
        batch_time_ = steady_seconds();
    }
    batch_[batch_count_++] = order;
    return true;
}

bool LiveMixer::replace(const Order& order) noexcept {
    const std::span<Order> waiting = std::span(batch_).first(batch_count_);
    const auto             old     = std::ranges::find_if(
        waiting, [&](const Order& earlier) { return supersedes(order, earlier); });
    if (old == waiting.end()) {
        return false;
    }
    // Last, where it was given: what came between still applies before it.
    std::shift_left(old, waiting.end(), 1);
    waiting.back() = order;
    return true;
}

bool LiveMixer::send_clips() noexcept {
    for (usize i = 0; i < clips_.size() && clips_to_send_ > 0; ++i) {
        if (clip_frames_[i] == 0 || clip_sent_[i] != Transfer::Pending) {
            continue;
        }
        const SoundId sound{static_cast<u16>(i)};
        const Order   order{.kind = Order::Kind::SetClip, .sound = sound};
        if (is_remote()) {
            remote_.clip(remote_.user, sound, clips_[i]);
            if (!remote_.send(remote_.user, std::span(&order, 1))) {
                return false;
            }
            clips_[i] = {}; // over there now: not kept twice
        } else if (!queue_.push(order)) {
            return false;
        }
        clip_sent_[i] = Transfer::Sent;
        --clips_to_send_;
    }
    return true;
}

void LiveMixer::send() noexcept {
    if (is_remote()) {
        poll_remote();
    }
    // The clips first: an order may name one.
    if (!send_clips() || batch_count_ == 0) {
        return;
    }
    // Measured from the batch's first order (the wait of a late batch
    // included).
    G2T_ASSERT(batch_count_ < kBatch + 1);
    const Order stamp{.kind = Order::Kind::Stamp, .time = batch_time_};
    if (batch_count_ < kBatch) {
        batch_[batch_count_] = stamp;
    }
    const usize count = std::min(batch_count_ + 1, kBatch);
    const bool  sent  = is_remote() ? remote_.send(remote_.user, std::span(batch_).first(count))
                                    : queue_.push_all(std::span(batch_).first(count));
    if (sent) {
        batch_count_ = 0;
    }
}

void LiveMixer::use_remote(const RemoteMixer& remote) noexcept {
    G2T_ASSERT(!is_remote() && remote.send != nullptr && remote.clip != nullptr &&
               remote.ended != nullptr && remote.wait != nullptr);
    remote_ = remote;
}

void LiveMixer::poll_remote() noexcept {
    std::array<VoiceId, kVoiceHandles> ended{};
    const usize                        count = remote_.ended(remote_.user, ended);
    for (usize i = 0; i < std::min(count, ended.size()); ++i) {
        if (ended[i].index < kVoiceHandles) {
            ended_[ended[i].index].store(ended[i].generation, std::memory_order_relaxed);
        }
    }
    const OrderWait wait = remote_.wait(remote_.user);
    remote_wait_.last    = wait.last;
    remote_wait_.worst   = std::max(remote_wait_.worst, wait.worst);
    remote_wait_.count   = wait.count;
}

OrderWait LiveMixer::take_wait() noexcept {
    if (is_remote()) {
        return std::exchange(remote_wait_,
                             {.last = remote_wait_.last, .count = remote_wait_.count});
    }
    return {
        .last  = wait_last_.load(std::memory_order_relaxed),
        .worst = wait_worst_.exchange(0.0f, std::memory_order_relaxed),
        .count = wait_count_.load(std::memory_order_relaxed),
    };
}

// --- Audio side --------------------------------------------------------------------------

void LiveMixer::receive() noexcept {
    Order order;
    while (queue_.pop(order)) {
        switch (order.kind) {
        case Order::Kind::Stamp: {
            const auto wait = static_cast<f32>(1000.0 * (steady_seconds() - order.time));
            wait_last_.store(wait, std::memory_order_relaxed);
            if (wait > wait_worst_.load(std::memory_order_relaxed)) {
                wait_worst_.store(wait, std::memory_order_relaxed);
            }
            wait_count_.fetch_add(1, std::memory_order_relaxed);
            break;
        }
        case Order::Kind::ClearClip:
            clips_[order.sound.index] = back_.clear_clip(order.sound);
            retired_[order.sound.index].store(true, std::memory_order_release);
            break;
        case Order::Kind::SetClip:
            if (order.sound.index < clips_.size()) {
                back_.set_clip(order.sound, std::move(clips_[order.sound.index]));
            }
            break;
        default: back_.apply(order); break;
        }
    }
    report_ended(back_.take_ended()); // refused plays
}

void LiveMixer::render(std::span<f32> out) noexcept {
    receive();
    back_.mix(out);
    report_ended(back_.take_ended());
}

void LiveMixer::report_ended(std::span<const VoiceId> ended) noexcept {
    for (const VoiceId handle : ended) {
        ended_[handle.index].store(handle.generation, std::memory_order_release);
    }
}

} // namespace g2t::audio
