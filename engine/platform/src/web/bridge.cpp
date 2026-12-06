#include "web/bridge.hpp"

#include "event_feed.hpp"

#ifdef __EMSCRIPTEN__
#include <emscripten/em_js.h>
#include <emscripten/html5.h>
#endif

#ifdef __EMSCRIPTEN__

// CSS env() values can only be read through a styled element: a hidden probe
// whose padding is the safe area, created on first use.
// NOLINTBEGIN
// clang-format off
EM_JS(double, g2t_safe_area_inset, (int side), {
    let probe = document.getElementById("g2t-safe-area-probe");
    if (!probe) {
        probe = document.createElement("div");
        probe.id = "g2t-safe-area-probe";
        probe.style.cssText = "position:fixed;top:0;left:0;visibility:hidden;pointer-events:none;" +
            "padding:env(safe-area-inset-top) env(safe-area-inset-right) " +
            "env(safe-area-inset-bottom) env(safe-area-inset-left)";
        document.body.appendChild(probe);
    }
    const sides = ["paddingTop", "paddingRight", "paddingBottom", "paddingLeft"];
    return parseFloat(getComputedStyle(probe)[sides[side]]) || 0;
});

EM_JS(void, g2t_log_viewport, (), {
    const canvas = Module.canvas || document.getElementById("canvas");
    const box = canvas ? canvas.getBoundingClientRect() : { width: 0, height: 0, top: 0 };
    const visual = window.visualViewport;
    const size = (w, h) => Math.round(w) + "x" + Math.round(h);
    console.log("viewport: window " + size(innerWidth, innerHeight) +
        ", visual " + (visual ? size(visual.width, visual.height) + " at " + Math.round(visual.offsetTop) : "n/a") +
        ", screen " + size(screen.width, screen.height) +
        ", canvas " + size(box.width, box.height) + " at " + Math.round(box.top) +
        ", dpr " + devicePixelRatio);
});
// clang-format on
// NOLINTEND

#endif

namespace g2t::platform::web {

#ifdef __EMSCRIPTEN__

bool is_browser() noexcept {
    return true;
}

void watch_visibility(EventFeed& feed) noexcept {
    emscripten_set_visibilitychange_callback(
        &feed, true, [](int, const EmscriptenVisibilityChangeEvent* event, void* user) -> bool {
            static_cast<EventFeed*>(user)->focus_changed(event->hidden == 0);
            return false;
        });
}

SafeArea safe_area_css() noexcept {
    const auto inset = [](int side) { return static_cast<f32>(g2t_safe_area_inset(side)); };
    return {.top = inset(0), .right = inset(1), .bottom = inset(2), .left = inset(3)};
}

void log_viewport() noexcept {
    g2t_log_viewport();
}

#else

bool is_browser() noexcept {
    return false;
}

void watch_visibility(EventFeed& /*feed*/) noexcept {
}

SafeArea safe_area_css() noexcept {
    return {};
}

void log_viewport() noexcept {
}

#endif

} // namespace g2t::platform::web
