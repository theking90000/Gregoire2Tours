#pragma once

namespace g2t::platform {
class EventFeed;
}

// Every exchange between C++ and the browser goes through bridge.cpp
// (AGENT.md §8). Outside the browser these functions do nothing.
namespace g2t::platform::web {

// Reports the tab being hidden or shown again as focus changes: sokol_app
// only sees window blur/focus, which some browsers skip on a tab switch.
void watch_visibility(EventFeed& feed) noexcept;

} // namespace g2t::platform::web
