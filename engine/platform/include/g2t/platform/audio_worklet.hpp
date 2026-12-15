#pragma once

#include <g2t/core/types.hpp>

#include <cstddef>
#include <span>

namespace g2t::platform {

// The browser's AudioWorklet (C20 T6, decision 5: a measured trial, behind
// `?audio=worklet`): the sound mixed on the browser's audio thread by a copy
// of the mixer (g2t-audio.wasm, web/src/audio-worklet.js), driven by
// messages, without Wasm threads (no COOP/COEP headers). The audio module
// speaks through these; they know nothing of its orders but their bytes.
// Natively, and in a browser without AudioWorklet, start_audio_worklet()
// returns false and the others do nothing.

// Sets the worklet up on the page's audio context (sokol_audio's), once:
// it loads in the background; until then, what is posted waits in the
// page. Once it runs, sokol_audio's ScriptProcessorNode is disconnected.
// False if it cannot be tried (no AudioWorklet, the shell gave no URLs).
[[nodiscard]] bool start_audio_worklet() noexcept;

// A batch of orders (`count` of them, as bytes), the first given `age_ms`
// ago (the worklet measures their wait from then).
void post_audio_worklet_orders(std::span<const std::byte> orders, u32 count, f64 age_ms) noexcept;

// A sound's samples, before the order that names it.
void post_audio_worklet_clip(u16 sound, u32 channels, u32 frames,
                             std::span<const i16> samples) noexcept;

// The voices that ended over there since the last call, as words (index |
// generation << 16); returns how many were written.
[[nodiscard]] usize take_audio_worklet_ended(std::span<u32> words) noexcept;

// The wait of the orders over there, from their first one to the quantum
// that mixes them: the last, the worst since the previous call, how many.
struct AudioWorkletWait {
    f32 last_ms  = 0.0f;
    f32 worst_ms = 0.0f;
    u64 count    = 0;
};
[[nodiscard]] AudioWorkletWait take_audio_worklet_wait() noexcept;

} // namespace g2t::platform
