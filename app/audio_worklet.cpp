// The mixer in the browser's AudioWorklet (C20 T6, decision 5: a measured
// trial, `?audio=worklet`). Built as a module of its own (g2t-audio.wasm,
// no JavaScript glue, no threads): web/src/audio-worklet.js instantiates it
// on the audio rendering thread and drives it by messages. The game's
// LiveMixer posts its orders (the same Order structs, byte for byte: both
// modules are built by the same compiler) and its clips; this applies them
// and mixes each 128-frame quantum, then says which voices ended.
//
// Exported functions (C, `g2t_worklet_*`): see each one. Single-threaded:
// the worklet calls them one after another.

#include <g2t/audio/clip.hpp>
#include <g2t/audio/orders.hpp>

#include "music_law.hpp"

#include <array>
#include <optional>
#include <utility>
#include <vector>

using namespace g2t;

namespace {

struct Worklet {
    audio::MixerBack                                 back;
    std::vector<audio::Clip>                         clips; // received, until their SetClip order
    std::vector<f32>                                 out;   // one quantum, interleaved stereo
    std::vector<std::byte>                           orders;
    std::array<audio::VoiceId, audio::kVoiceHandles> ended{};
    usize                                            ended_count = 0;
    std::array<u32, audio::kVoiceHandles>            words{};

    explicit Worklet(u32 rate)
        : back(audio::MixerConfig{.output_rate = rate}), clips(audio::MixerConfig{}.sound_slots),
          out(usize{2} * 128) {}

    void note_ended() {
        for (const audio::VoiceId handle : back.take_ended()) {
            if (ended_count < ended.size()) {
                ended[ended_count++] = handle;
            }
        }
    }
};

std::optional<Worklet> g_worklet; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

} // namespace

extern "C" {

// Once, with the AudioContext's rate.
__attribute__((export_name("g2t_worklet_start"))) void g2t_worklet_start(u32 rate) {
    g_worklet.emplace(rate);
}

// Room for a sound's samples (channels × frames 16-bit samples), to fill
// before the SetClip order that names it.
__attribute__((export_name("g2t_worklet_clip"))) i16* g2t_worklet_clip(u32 sound, u32 channels,
                                                                       u32 frames) {
    if (!g_worklet || sound >= g_worklet->clips.size()) {
        return nullptr;
    }
    audio::Clip& clip = g_worklet->clips[sound];
    clip.channels     = channels;
    clip.frames       = frames;
    clip.samples.assign(static_cast<usize>(channels) * frames, 0);
    return clip.samples.data();
}

// Room for `count` orders, to fill then apply.
__attribute__((export_name("g2t_worklet_orders"))) std::byte* g2t_worklet_orders(u32 count) {
    if (!g_worklet) {
        return nullptr;
    }
    g_worklet->orders.resize(static_cast<usize>(count) * sizeof(audio::Order));
    return g_worklet->orders.data();
}

// Applies the `count` orders written at g2t_worklet_orders().
__attribute__((export_name("g2t_worklet_apply"))) void g2t_worklet_apply(u32 count) {
    if (!g_worklet || static_cast<usize>(count) * sizeof(audio::Order) > g_worklet->orders.size()) {
        return;
    }
    const auto* orders = reinterpret_cast<const audio::Order*>( // NOLINT: written as Orders
        g_worklet->orders.data());
    for (u32 i = 0; i < count; ++i) {
        audio::Order order = orders[i];
        switch (order.kind) {
        case audio::Order::Kind::ClearClip: g_worklet->back.clear_clip(order.sound); break;
        case audio::Order::Kind::SetClip:
            if (order.sound.index < g_worklet->clips.size() &&
                audio::is_playable(g_worklet->clips[order.sound.index])) {
                g_worklet->back.set_clip(order.sound,
                                         std::move(g_worklet->clips[order.sound.index]));
            }
            break;
        case audio::Order::Kind::MusicLaw:
            // A function of the game's module: here, the same law's copy.
            order.law = order.law != nullptr ? &app::music_law : nullptr;
            g_worklet->back.apply(order);
            break;
        default: g_worklet->back.apply(order); break;
        }
    }
    g_worklet->note_ended();
}

// Mixes `frames` stereo frames; returns them interleaved.
__attribute__((export_name("g2t_worklet_render"))) const f32* g2t_worklet_render(u32 frames) {
    if (!g_worklet) {
        return nullptr;
    }
    g_worklet->out.resize(usize{2} * frames);
    g_worklet->back.mix(g_worklet->out);
    g_worklet->note_ended();
    return g_worklet->out.data();
}

// The voices that ended since the last call: how many, written as
// (index | generation << 16) words at g2t_worklet_ended_words().
__attribute__((export_name("g2t_worklet_take_ended"))) u32 g2t_worklet_take_ended() {
    if (!g_worklet) {
        return 0;
    }
    for (usize i = 0; i < g_worklet->ended_count; ++i) {
        const audio::VoiceId handle = g_worklet->ended[i];
        g_worklet->words[i] =
            static_cast<u32>(handle.index) | (static_cast<u32>(handle.generation) << 16u);
    }
    const auto count       = static_cast<u32>(g_worklet->ended_count);
    g_worklet->ended_count = 0;
    return count;
}

__attribute__((export_name("g2t_worklet_ended_words"))) const u32* g2t_worklet_ended_words() {
    return g_worklet ? g_worklet->words.data() : nullptr;
}

} // extern "C"
