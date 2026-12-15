#include <g2t/platform/page.hpp>

#include "web/bridge.hpp"

namespace g2t::platform {

void watch_page() noexcept {
    web::watch_page();
}

PageReadings read_page() noexcept {
    return web::read_page();
}

std::optional<Seconds> page_age() noexcept {
    return web::page_age();
}

void set_page_color(u32 srgb) noexcept {
    web::set_page_color(srgb);
}

bool in_browser() noexcept {
    return web::is_browser();
}

void watch_browser_audio() noexcept {
    web::watch_browser_audio();
}

void hold_browser_audio(bool held) noexcept {
    web::hold_browser_audio(held);
}

std::optional<Seconds> browser_audio_latency() noexcept {
    return web::browser_audio_latency();
}

} // namespace g2t::platform
