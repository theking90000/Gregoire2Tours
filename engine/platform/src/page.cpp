#include <g2t/platform/page.hpp>

#include "web/bridge.hpp"

namespace g2t::platform {

void watch_page() noexcept {
    web::watch_page();
}

PageReadings read_page() noexcept {
    return web::read_page();
}

void set_page_color(u32 srgb) noexcept {
    web::set_page_color(srgb);
}

} // namespace g2t::platform
