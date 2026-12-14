#include "web/bridge.hpp"

#include "event_feed.hpp"

#ifdef __EMSCRIPTEN__
#include <emscripten/em_js.h>
#include <emscripten/html5.h>
#endif

#ifdef __EMSCRIPTEN__

// CSS env() values can only be read through a styled element: a hidden probe
// whose padding is the safe area, created on first use. It is absolute, not
// fixed: a fixed element at a screen edge makes iOS Safari tint its bars.
// NOLINTBEGIN
// clang-format off
EM_JS(double, g2t_safe_area_inset, (int side), {
    let probe = document.getElementById("g2t-safe-area-probe");
    if (!probe) {
        probe = document.createElement("div");
        probe.id = "g2t-safe-area-probe";
        probe.style.cssText = "position:absolute;top:0;left:0;visibility:hidden;pointer-events:none;" +
            "padding:env(safe-area-inset-top) env(safe-area-inset-right) " +
            "env(safe-area-inset-bottom) env(safe-area-inset-left)";
        document.body.appendChild(probe);
    }
    const sides = ["paddingTop", "paddingRight", "paddingBottom", "paddingLeft"];
    return parseFloat(getComputedStyle(probe)[sides[side]]) || 0;
});

// How far the canvas reaches past the visible area on one side (top, right,
// bottom, left), in CSS pixels: on iOS Safari it goes behind the floating
// toolbar, which the visual viewport leaves out.
EM_JS(double, g2t_canvas_hidden, (int side), {
    const canvas = Module.canvas || document.getElementById("canvas");
    if (!canvas) {
        return 0;
    }
    const box = canvas.getBoundingClientRect();
    const visual = window.visualViewport;
    const left = visual ? visual.offsetLeft : 0;
    const top = visual ? visual.offsetTop : 0;
    const right = left + (visual ? visual.width : innerWidth);
    const bottom = top + (visual ? visual.height : innerHeight);
    const hidden = [top - box.top, box.right - right, box.bottom - bottom, left - box.left];
    return Math.max(0, hidden[side]);
});

EM_JS(void, g2t_log_viewport, (double top, double right, double bottom, double left), {
    const canvas = Module.canvas || document.getElementById("canvas");
    const box = canvas ? canvas.getBoundingClientRect() : { width: 0, height: 0, top: 0, bottom: 0 };
    const visual = window.visualViewport;
    const size = (w, h) => Math.round(w) + "x" + Math.round(h);
    const px = (v) => Math.round(parseFloat(v) || 0);
    console.log("viewport: window " + size(innerWidth, innerHeight) +
        ", visual " + (visual ? size(visual.width, visual.height) + " at " + Math.round(visual.offsetTop) : "n/a") +
        ", screen " + size(screen.width, screen.height) +
        ", canvas " + size(box.width, box.height) + " at " + Math.round(box.top) + ".." + Math.round(box.bottom) +
        ", dpr " + devicePixelRatio);

    const probe = document.createElement("div");
    probe.style.cssText = "position:absolute;top:0;left:0;width:0;visibility:hidden;pointer-events:none;" +
        "padding:env(safe-area-inset-top) env(safe-area-inset-right) env(safe-area-inset-bottom) env(safe-area-inset-left)";
    document.body.appendChild(probe);
    const units = ["svh", "dvh", "lvh"].map((unit) => {
        probe.style.height = "100" + unit;
        return unit + " " + px(getComputedStyle(probe).height);
    });
    const env = getComputedStyle(probe);
    const insets = [env.paddingTop, env.paddingRight, env.paddingBottom, env.paddingLeft].map(px).join("/");
    probe.remove();

    const describe = (name, element) => {
        const style = getComputedStyle(element);
        return name + " " + px(style.height) + " " + style.overflow + " " + style.position;
    };
    const fixed = [...document.querySelectorAll("body *")]
        .filter((element) => getComputedStyle(element).position === "fixed")
        .map((element) => element.id || element.className || element.tagName.toLowerCase());
    console.log("viewport css: " + describe("html", document.documentElement) +
        ", " + describe("body", document.body) +
        ", " + units.join(" ") +
        ", env t/r/b/l " + insets +
        ", hidden t/r/b/l " + [top, right, bottom, left].map(Math.round).join("/") +
        ", scroll " + Math.round(scrollY) + "/" + document.documentElement.scrollHeight +
        ", fixed " + (fixed.length ? fixed.join(" ") : "none"));
});
// Read by web/pixel_ratio.js.
EM_JS(void, g2t_set_max_pixel_ratio, (double ratio), {
    Module["g2tMaxPixelRatio"] = ratio;
});
// Loading screen: the shell (web/src/main.ts) listens to these events.
EM_JS_DEPS(g2t_loading, "$UTF8ToString");
EM_JS(void, g2t_loading_event, (const char* type, double progress, const char* message, int length), {
    const detail = { progress: progress, message: UTF8ToString(message, length) };
    window.dispatchEvent(new CustomEvent(UTF8ToString(type), { detail: detail }));
});
// The page around the game (C19 T3): touch delivery delays, scrolls,
// visual viewport changes. Passive listeners that only count: they never
// change how the page or the game handle an event.
EM_JS(void, g2t_watch_page, (), {
    if (Module["g2tPage"]) {
        return;
    }
    const page = { last: 0, worst: 0, scrolls: 0, viewport: 0 };
    Module["g2tPage"] = page;
    const touch = (event) => {
        // Some engines stamp events in epoch milliseconds.
        const stamp = event.timeStamp;
        const delay = stamp > 1e12 ? Date.now() - stamp : performance.now() - stamp;
        page.last = delay;
        page.worst = Math.max(page.worst, delay);
    };
    const options = { capture: true, passive: true };
    for (const type of ["touchstart", "touchmove", "touchend", "touchcancel"]) {
        window.addEventListener(type, touch, options);
    }
    document.addEventListener("scroll", () => { page.scrolls += 1; }, options);
    if (window.visualViewport) {
        const moved = () => { page.viewport += 1; };
        window.visualViewport.addEventListener("resize", moved);
        window.visualViewport.addEventListener("scroll", moved);
    }
});
// 0: last delay, 1: worst delay (then reset), 2: scrolls, 3: viewport
// changes, 4: scroll position, 5: standalone.
// The page's sky (C16 T6): the CSS variable the page's background uses, and
// the browser's bar colour.
EM_JS(void, g2t_set_page_color, (int rgb), {
    const css = "#" + (rgb >>> 0).toString(16).padStart(6, "0");
    document.documentElement.style.setProperty("--sky", css);
    const meta = document.querySelector('meta[name="theme-color"]');
    if (meta) meta.setAttribute("content", css);
});

// Sound (C17): sokol_audio keeps its WebAudio context in
// Module._saudio_context and resumes it when the tab shows again; this
// suspends it while the tab is hidden (nothing playing in the background,
// no battery spent on a silent stream). sokol_audio also resumes the
// context on any state change: that is kept, except while hidden.
EM_JS(void, g2t_suspend_audio_when_hidden, (), {
    if (Module["g2tAudioWatched"]) {
        return;
    }
    Module["g2tAudioWatched"] = true;
    const watched = Module._saudio_context;
    if (watched && watched.onstatechange) {
        const resume = watched.onstatechange;
        watched.onstatechange = (event) => {
            if (document.visibilityState !== "hidden") {
                resume(event);
            }
        };
    }
    document.addEventListener("visibilitychange", () => {
        const context = Module._saudio_context;
        if (context && document.visibilityState === "hidden" && context.state === "running") {
            context.suspend().catch(() => {});
        }
    });
    // sokol_audio listens for the first touch, click or key only once: if
    // that resume fails, or a later one without a gesture does (Safari after
    // an interruption: a call, the screen locked), the game would stay
    // silent. Any later gesture of a visible page resumes it again.
    const resume_on_gesture = () => {
        const context = Module._saudio_context;
        if (context && document.visibilityState !== "hidden" &&
            (context.state === "suspended" || context.state === "interrupted")) {
            context.resume().catch(() => {});
        }
    };
    for (const type of ["touchend", "click", "keydown"]) {
        document.addEventListener(type, resume_on_gesture, {passive: true});
    }
});

EM_JS(double, g2t_page_value, (int which), {
    const page = Module["g2tPage"];
    if (!page) {
        return 0;
    }
    switch (which) {
    case 0: return page.last;
    case 1: { const worst = page.worst; page.worst = 0; return worst; }
    case 2: return page.scrolls;
    case 3: return page.viewport;
    case 4: return window.scrollY || document.documentElement.scrollTop || 0;
    case 5: return (navigator.standalone === true ||
                    window.matchMedia("(display-mode: standalone)").matches) ? 1 : 0;
    default: return 0;
    }
});
// clang-format on
// NOLINTEND

#endif

namespace g2t::platform::web {

#ifdef __EMSCRIPTEN__

bool is_browser() noexcept {
    return true;
}

void set_max_pixel_ratio(f32 ratio) noexcept {
    g2t_set_max_pixel_ratio(ratio);
}

void watch_visibility(EventFeed& feed) noexcept {
    emscripten_set_visibilitychange_callback(
        &feed, true, [](int, const EmscriptenVisibilityChangeEvent* event, void* user) -> bool {
            static_cast<EventFeed*>(user)->focus_changed(event->hidden == 0);
            return false;
        });
}

SafeArea safe_area_css() noexcept {
    // The insets count from the visible edges; the canvas may reach past them.
    const auto inset = [](int side) {
        return static_cast<f32>(g2t_safe_area_inset(side) + g2t_canvas_hidden(side));
    };
    return {.top = inset(0), .right = inset(1), .bottom = inset(2), .left = inset(3)};
}

void loading_progress(f32 fraction) noexcept {
    g2t_loading_event("g2t:loading", fraction, "", 0);
}

void loading_done() noexcept {
    g2t_loading_event("g2t:ready", 1.0, "", 0);
}

void loading_failed(std::string_view message) noexcept {
    g2t_loading_event("g2t:error", 0.0, message.data(), static_cast<int>(message.size()));
}

void watch_page() noexcept {
    g2t_watch_page();
}

PageReadings read_page() noexcept {
    return {
        .touch_delay_ms       = g2t_page_value(0),
        .touch_delay_worst_ms = g2t_page_value(1),
        .scrolls              = static_cast<u32>(g2t_page_value(2)),
        .viewport_changes     = static_cast<u32>(g2t_page_value(3)),
        .scroll_y             = static_cast<f32>(g2t_page_value(4)),
        .standalone           = g2t_page_value(5) != 0.0,
    };
}

void set_page_color(u32 srgb) noexcept {
    g2t_set_page_color(static_cast<int>(srgb & 0xFFFFFFu));
}

void suspend_audio_when_hidden() noexcept {
    g2t_suspend_audio_when_hidden();
}

void log_viewport() noexcept {
    g2t_log_viewport(g2t_canvas_hidden(0), g2t_canvas_hidden(1), g2t_canvas_hidden(2),
                     g2t_canvas_hidden(3));
}

#else

bool is_browser() noexcept {
    return false;
}

void set_max_pixel_ratio(f32 /*ratio*/) noexcept {
}

void watch_visibility(EventFeed& /*feed*/) noexcept {
}

SafeArea safe_area_css() noexcept {
    return {};
}

void log_viewport() noexcept {
}

void watch_page() noexcept {
}

PageReadings read_page() noexcept {
    return {};
}

void set_page_color(u32 /*srgb*/) noexcept {
}

void suspend_audio_when_hidden() noexcept {
}

void loading_progress(f32 /*fraction*/) noexcept {
}

void loading_done() noexcept {
}

void loading_failed(std::string_view /*message*/) noexcept {
}

#endif

} // namespace g2t::platform::web
