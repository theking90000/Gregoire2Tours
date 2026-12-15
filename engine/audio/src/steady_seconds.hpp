#pragma once

#include <g2t/core/types.hpp>

#include <chrono>

namespace g2t::audio {

// Seconds on the steady clock (performance.now() in the browser), on either
// side of the sound's threads: an order's wait is the difference of two of
// them, its stamp taken on the game's side, read on the audio side (C20 T6).
// Never locks nor allocates.
[[nodiscard]] inline f64 steady_seconds() noexcept {
    return std::chrono::duration<f64>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

} // namespace g2t::audio
