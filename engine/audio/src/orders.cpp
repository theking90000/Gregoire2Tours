#include <g2t/audio/orders.hpp>
#include <g2t/core/assert.hpp>

#include <utility>

namespace g2t::audio {

MixerBack::MixerBack(const MixerConfig& config) : mixer_(config) {
}

MixerBack::Bound* MixerBack::bound(VoiceId handle) noexcept {
    if (handle.index >= bound_.size()) {
        return nullptr;
    }
    Bound& entry = bound_[handle.index];
    return entry.live && entry.generation == handle.generation ? &entry : nullptr;
}

void MixerBack::end(u16 index) noexcept {
    Bound& entry = bound_[index];
    entry.live   = false;
    G2T_ASSERT(ended_count_ < ended_.size(), "a handle ends once per play");
    if (ended_count_ < ended_.size()) {
        ended_[ended_count_++] = {index, entry.generation};
    }
}

void MixerBack::set_clip(SoundId sound, Clip&& clip) noexcept {
    mixer_.set_clip(sound, std::move(clip));
}

void MixerBack::apply(const Order& order) noexcept {
    using Kind = Order::Kind;
    switch (order.kind) {
    case Kind::Stamp:
    case Kind::ClearClip:
    case Kind::SetClip: return; // the host's
    case Kind::Play: {
        if (order.voice.index >= bound_.size()) {
            return;
        }
        // A handle the game played again replaces its old voice, which
        // plays on unaddressed (the game only reuses a handle it saw end).
        Bound& entry     = bound_[order.voice.index];
        entry.generation = order.voice.generation;
        entry.voice      = mixer_.play(order.sound, {
                                                        .volume   = order.value,
                                                        .pan      = order.pan,
                                                        .pitch    = order.pitch,
                                                        .loop     = order.flag,
                                                        .fade_in  = order.seconds,
                                                        .priority = order.index,
                                                        .bus      = order.bus,
                                                    });
        entry.live       = true;
        if (!entry.voice.is_valid()) {
            end(order.voice.index); // refused (no voice to take): ended at once
        }
        return;
    }
    case Kind::Stop:
        if (const Bound* entry = bound(order.voice)) {
            mixer_.stop(entry->voice, order.seconds);
        }
        return;
    case Kind::StopAll: mixer_.stop_all(order.seconds); return;
    case Kind::Volume:
        if (const Bound* entry = bound(order.voice)) {
            mixer_.set_volume(entry->voice, order.value, order.seconds);
        }
        return;
    case Kind::Pan:
        if (const Bound* entry = bound(order.voice)) {
            mixer_.set_pan(entry->voice, order.pan);
        }
        return;
    case Kind::Pitch:
        if (const Bound* entry = bound(order.voice)) {
            mixer_.set_pitch(entry->voice, order.pitch);
        }
        return;
    case Kind::BusGain:
        if (order.index < kBusCount) {
            mixer_.set_bus_gain(static_cast<Bus>(order.index), order.value, order.seconds);
        }
        return;
    case Kind::MasterGain: mixer_.set_master_gain(order.value, order.seconds); return;
    case Kind::MusicTrack:
        if (order.index < kMusicTracks) {
            mixer_.set_music_track(order.index, order.sound);
        }
        return;
    case Kind::MusicControl:
        if (order.index < kMusicControls) {
            mixer_.set_music_control(order.index, order.value, order.seconds);
        }
        return;
    case Kind::MusicLaw: mixer_.set_music_law(order.law); return;
    case Kind::ResetClock: mixer_.reset_music_clock(); return;
    case Kind::Pause: mixer_.set_paused(order.flag); return;
    }
}

void MixerBack::mix(std::span<f32> out) noexcept {
    mixer_.mix(out);
    // Played out, or stolen by another sound: the mixer no longer knows the
    // voice.
    for (usize i = 0; i < bound_.size(); ++i) {
        if (bound_[i].live && !mixer_.is_playing(bound_[i].voice)) {
            end(static_cast<u16>(i));
        }
    }
}

std::span<const VoiceId> MixerBack::take_ended() noexcept {
    const std::span<const VoiceId> ended(ended_.data(), ended_count_);
    ended_count_ = 0;
    return ended;
}

} // namespace g2t::audio
