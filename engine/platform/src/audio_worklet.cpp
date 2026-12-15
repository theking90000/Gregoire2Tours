#include <g2t/platform/audio_worklet.hpp>

#include "web/bridge.hpp"

namespace g2t::platform {

bool start_audio_worklet() noexcept {
    return web::start_audio_worklet();
}

void post_audio_worklet_orders(std::span<const std::byte> orders, u32 count, f64 age_ms) noexcept {
    web::post_audio_worklet_orders(orders, count, age_ms);
}

void post_audio_worklet_clip(u16 sound, u32 channels, u32 frames,
                             std::span<const i16> samples) noexcept {
    web::post_audio_worklet_clip(sound, channels, frames, samples);
}

usize take_audio_worklet_ended(std::span<u32> words) noexcept {
    return web::take_audio_worklet_ended(words);
}

AudioWorkletWait take_audio_worklet_wait() noexcept {
    return web::take_audio_worklet_wait();
}

} // namespace g2t::platform
