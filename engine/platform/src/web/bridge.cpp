#include "web/bridge.hpp"

#include "event_feed.hpp"

#ifdef __EMSCRIPTEN__
#include <emscripten/html5.h>
#endif

namespace g2t::platform::web {

#ifdef __EMSCRIPTEN__

void watch_visibility(EventFeed& feed) noexcept {
    emscripten_set_visibilitychange_callback(
        &feed, true, [](int, const EmscriptenVisibilityChangeEvent* event, void* user) -> bool {
            static_cast<EventFeed*>(user)->focus_changed(event->hidden == 0);
            return false;
        });
}

#else

void watch_visibility(EventFeed& /*feed*/) noexcept {
}

#endif

} // namespace g2t::platform::web
