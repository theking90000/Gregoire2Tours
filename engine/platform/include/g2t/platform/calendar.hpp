#pragma once

#include <g2t/core/calendar.hpp>

namespace g2t::platform {

// Today, as the device's clock and time zone show it (C31: the daily
// challenge's day): the local time natively, the page's `Date` in the
// browser. Read when it is needed (a screen opened, a game started), not
// every frame. Should the clock be unreadable: 1970-01-01.
[[nodiscard]] Day today() noexcept;

} // namespace g2t::platform
