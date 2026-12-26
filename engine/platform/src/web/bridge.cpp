#include "web/bridge.hpp"

#include <array>

#ifdef __EMSCRIPTEN__
#include <emscripten/em_js.h>
#include <emscripten/heap.h>
#include <malloc.h>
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

// Sound (C17, C30): sokol_audio keeps its WebAudio context in
// Module._saudio_context and resumes it when the tab shows again, on any
// state change, and on the first touch, click or key (which browsers require
// before any sound). The game holds it suspended while it is in the
// background (hold_browser_audio, driven by the lifecycle: nothing plays,
// no battery spent on a silent stream); sokol_audio's resumes are kept,
// except while held.
EM_JS(void, g2t_watch_browser_audio, (), {
    if (Module["g2tAudioWatched"]) {
        return;
    }
    Module["g2tAudioWatched"] = true;
    const watched = Module._saudio_context;
    if (watched && watched.onstatechange) {
        const resume = watched.onstatechange;
        watched.onstatechange = (event) => {
            if (!Module["g2tAudioHeld"]) {
                resume(event);
            }
        };
    }
    if (watched && Module["g2tAudioHeld"] && watched.state === "running") {
        watched.suspend().catch(() => {});
    }
    // sokol_audio listens for the first touch, click or key only once: if
    // that resume fails, or a later one without a gesture does (Safari after
    // an interruption: a call, the screen locked), the game would stay
    // silent. Any later gesture while not held resumes it again.
    const resume_on_gesture = () => {
        const context = Module._saudio_context;
        if (context && !Module["g2tAudioHeld"] &&
            (context.state === "suspended" || context.state === "interrupted")) {
            context.resume().catch(() => {});
        }
    };
    for (const type of ["touchend", "click", "keydown"]) {
        document.addEventListener(type, resume_on_gesture, {passive: true});
    }
});
EM_JS(void, g2t_hold_browser_audio, (int held), {
    Module["g2tAudioHeld"] = held !== 0;
    const context = Module._saudio_context;
    if (!context) {
        return;
    }
    if (held && context.state === "running") {
        context.suspend().catch(() => {});
    } else if (!held && (context.state === "suspended" || context.state === "interrupted")) {
        context.resume().catch(() => {});
    }
});
// The browser's own audio delay (C20 T6), in seconds; -1 without a context.
EM_JS(double, g2t_browser_audio_latency, (), {
    const context = Module._saudio_context;
    if (!context) {
        return -1;
    }
    const base = typeof context.baseLatency === "number" ? context.baseLatency : 0;
    const output = typeof context.outputLatency === "number" ? context.outputLatency : 0;
    return base + output;
});
// The mixer in an AudioWorklet (C20 T6, decision 5: a trial behind
// ?audio=worklet). The shell gives the processor's and the module's URLs
// (Module.g2tAudioWorklet, web/src/main.ts); the worklet runs on sokol_audio's
// context, so the lifecycle's suspend and the gesture's resume (above) hold
// for it too. Messages wait in the page until the worklet is up; then
// sokol_audio's ScriptProcessorNode is disconnected (no more callbacks on
// the page's thread).
EM_JS(int, g2t_start_audio_worklet, (), {
    const urls = Module["g2tAudioWorklet"];
    const context = Module._saudio_context;
    if (!urls || !context || !context.audioWorklet || typeof AudioWorkletNode === "undefined") {
        return 0;
    }
    const link = {node: null, queue: [], ended: [], last: 0, worst: 0, count: 0};
    Module["g2tWorklet"] = link;
    (async () => {
        try {
            const [bytes] = await Promise.all([
                fetch(urls.wasm).then((response) => {
                    if (!response.ok) throw new Error(urls.wasm + ": " + response.status);
                    return response.arrayBuffer();
                }),
                context.audioWorklet.addModule(urls.processor),
            ]);
            const node = new AudioWorkletNode(context, "g2t-mixer", {
                numberOfInputs: 0,
                numberOfOutputs: 1,
                outputChannelCount: [2],
                processorOptions: {wasm: bytes},
            });
            node.port.onmessage = (event) => {
                const message = event.data;
                if (message.type === "ended") {
                    for (const word of message.words) link.ended.push(word);
                } else if (message.type === "wait") {
                    link.last = message.last;
                    link.worst = Math.max(link.worst, message.worst);
                    link.count = message.count;
                } else if (message.type === "error") {
                    console.error("g2t: sound worklet: " + message.message);
                }
            };
            if (Module._saudio_node) {
                Module._saudio_node.onaudioprocess = null;
                Module._saudio_node.disconnect();
            }
            node.connect(context.destination);
            for (const [message, transfer] of link.queue) node.port.postMessage(message, transfer);
            link.queue = null;
            link.node = node;
            console.log("g2t: sound mixed in an AudioWorklet (base latency " +
                        Math.round((context.baseLatency || 0) * 1000) + " ms)");
        } catch (error) {
            link.queue = null; // nothing will read them
            console.error("g2t: the sound's AudioWorklet failed, the game is silent:", error);
        }
    })();
    return 1;
});
EM_JS(void, g2t_post_audio_worklet, (int kind, const void* data, int bytes, int a, int b, int c, double age_ms), {
    const link = Module["g2tWorklet"];
    if (!link) return;
    let message;
    let buffer;
    if (kind === 0) {
        const copy = HEAPU8.slice(data, data + bytes);
        buffer = copy.buffer;
        message = {type: "orders", count: a, bytes: copy, stamp: Date.now() - age_ms};
    } else {
        const copy = HEAP16.slice(data >> 1, (data >> 1) + (bytes >> 1));
        buffer = copy.buffer;
        message = {type: "clip", sound: a, channels: b, frames: c, samples: copy};
    }
    if (link.node) {
        link.node.port.postMessage(message, [buffer]);
    } else if (link.queue) {
        link.queue.push([message, [buffer]]);
    }
});
EM_JS(int, g2t_take_audio_worklet_ended, (unsigned* words, int most), {
    const link = Module["g2tWorklet"];
    if (!link) return 0;
    const count = Math.min(most, link.ended.length);
    for (let i = 0; i < count; ++i) HEAPU32[(words >> 2) + i] = link.ended[i];
    link.ended.splice(0, count);
    return count;
});
EM_JS(void, g2t_take_audio_worklet_wait, (double* out), {
    const link = Module["g2tWorklet"];
    if (!link) return;
    HEAPF64[out >> 3] = link.last;
    HEAPF64[(out >> 3) + 1] = link.worst;
    HEAPF64[(out >> 3) + 2] = link.count;
    link.worst = 0;
});
// The page's life (C30): the tab shown or hidden (visibilitychange), the
// page being left (pagehide: the last event a page surely gets, on iOS
// too) or restored from the back-forward cache (pageshow). Calls
// listener(user, signal) at once, signal being a PageSignal: 0 shown,
// 1 hidden, 2 leaving, 3 back.
EM_JS_DEPS(g2t_page_lifecycle, "$getWasmTableEntry");
EM_JS(void, g2t_watch_page_lifecycle, (void* listener, void* user), {
    const signal = (value) => getWasmTableEntry(listener)(user, value);
    document.addEventListener("visibilitychange",
                              () => signal(document.visibilityState === "hidden" ? 1 : 0));
    window.addEventListener("pagehide", () => signal(2));
    window.addEventListener("pageshow", (event) => {
        if (event.persisted) {
            signal(3);
        }
    });
});

// The save (C30): localStorage, one character per byte. Every access may
// throw (storage blocked, quota): the C++ side gets an error code instead.
EM_JS(int, g2t_storage_available, (), {
    try {
        const probe = "gregoire2tours/.probe";
        localStorage.setItem(probe, "1");
        localStorage.removeItem(probe);
        return 1;
    } catch (error) {
        return 0;
    }
});
// The stored string's length; -1 when there is none, -2 when refused.
EM_JS(int, g2t_storage_length, (const char* key, int key_length), {
    try {
        const value = localStorage.getItem(UTF8ToString(key, key_length));
        return value === null ? -1 : value.length;
    } catch (error) {
        return -2;
    }
});
EM_JS(int, g2t_storage_copy, (const char* key, int key_length, unsigned char* bytes, int length), {
    try {
        const value = localStorage.getItem(UTF8ToString(key, key_length));
        if (value === null || value.length !== length) {
            return 0;
        }
        for (let i = 0; i < length; ++i) {
            HEAPU8[bytes + i] = value.charCodeAt(i) & 255;
        }
        return 1;
    } catch (error) {
        return 0;
    }
});
EM_JS(int, g2t_storage_set, (const char* key, int key_length, const unsigned char* bytes, int length), {
    try {
        let value = "";
        const chunk = 8192; // String.fromCharCode's arguments are limited
        for (let i = 0; i < length; i += chunk) {
            value += String.fromCharCode.apply(null, HEAPU8.subarray(bytes + i, bytes + Math.min(length, i + chunk)));
        }
        localStorage.setItem(UTF8ToString(key, key_length), value);
        return 1;
    } catch (error) {
        return 0;
    }
});
EM_JS(int, g2t_storage_remove, (const char* key, int key_length), {
    try {
        localStorage.removeItem(UTF8ToString(key, key_length));
        return 1;
    } catch (error) {
        return 0;
    }
});
// Safari clears a site's storage after 7 days without a visit unless the
// browser agreed to keep it (or the game is installed on the home screen).
EM_JS(void, g2t_request_persistent_storage, (), {
    const storage = navigator.storage;
    if (!storage || !storage.persist || !storage.persisted) {
        console.warn("[warn] save: the browser cannot be asked to keep the data; it may clear it");
        return;
    }
    storage.persisted()
        .then((kept) => kept || storage.persist())
        .then((kept) => {
            if (kept) {
                console.log("[info] save: the browser keeps the data (persistent storage)");
            } else {
                console.warn("[warn] save: the browser may clear the data (persistent storage refused;" +
                             " installing the game on the home screen keeps it)");
            }
        })
        .catch(() => {});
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

// Since the browser started loading the page (navigation start): the HTML,
// the scripts and the .wasm included (C20 T2).
EM_JS(double, g2t_page_age, (), {
    return performance.now() / 1000;
});

// 0: logical processors, 1: memory in GB (Chrome only), 2: primary pointer
// is coarse (touch first, unlike a laptop with an optional touchscreen).
EM_JS(double, g2t_device_value, (int which), {
    if (which === 2) {
        return window.matchMedia && window.matchMedia("(pointer: coarse)").matches ? 1 : 0;
    }
    return (which === 0 ? navigator.hardwareConcurrency : navigator.deviceMemory) || 0;
});

// Today on the page's clock, local time (C31): 20261219 for 2026-12-19.
EM_JS(double, g2t_today, (), {
    const now = new Date();
    return now.getFullYear() * 10000 + (now.getMonth() + 1) * 100 + now.getDate();
});

// After a new cap of the device pixel ratio while running (C20 T3):
// sokol_app reads the ratio again on its window resize listener.
EM_JS(void, g2t_resize_window, (), {
    window.dispatchEvent(new Event("resize"));
});

// The page's JavaScript heap, in bytes; -1 where the browser does not tell
// (performance.memory is Chrome's only).
EM_JS(double, g2t_script_heap, (), {
    const memory = performance.memory;
    return memory ? memory.usedJSHeapSize : -1;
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

void watch_page_lifecycle(PageListener listener, void* user) noexcept {
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): a wasm table index for JS
    g2t_watch_page_lifecycle(reinterpret_cast<void*>(listener), user);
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

std::optional<Seconds> page_age() noexcept {
    return g2t_page_age();
}

std::optional<DeviceReading> read_device() noexcept {
    return DeviceReading{
        .cores         = static_cast<u32>(g2t_device_value(0)),
        .memory_gb     = static_cast<f32>(g2t_device_value(1)),
        .touch_primary = g2t_device_value(2) != 0.0,
    };
}

std::optional<Day> today() noexcept {
    const auto number = static_cast<u32>(g2t_today());
    const Day  day{
        .year  = static_cast<i32>(number / 10'000),
        .month = number / 100 % 100,
        .day   = number % 100,
    };
    return is_valid(day) ? std::optional<Day>{day} : std::nullopt;
}

void change_max_pixel_ratio(f32 ratio) noexcept {
    g2t_set_max_pixel_ratio(ratio);
    g2t_resize_window();
}

std::optional<MemoryReading> read_memory() noexcept {
    const struct mallinfo info   = mallinfo();
    const double          script = g2t_script_heap();
    return MemoryReading{
        .used     = static_cast<u64>(info.uordblks),
        .reserved = static_cast<u64>(emscripten_get_heap_size()),
        .script   = script > 0.0 ? static_cast<u64>(script) : 0,
    };
}

void set_page_color(u32 srgb) noexcept {
    g2t_set_page_color(static_cast<int>(srgb & 0xFFFFFFu));
}

void watch_browser_audio() noexcept {
    g2t_watch_browser_audio();
}

void hold_browser_audio(bool held) noexcept {
    g2t_hold_browser_audio(held ? 1 : 0);
}

std::optional<Seconds> browser_audio_latency() noexcept {
    const f64 latency = g2t_browser_audio_latency();
    return latency >= 0.0 ? std::optional<Seconds>{latency} : std::nullopt;
}

bool start_audio_worklet() noexcept {
    return g2t_start_audio_worklet() != 0;
}

void post_audio_worklet_orders(std::span<const std::byte> orders, u32 count, f64 age_ms) noexcept {
    g2t_post_audio_worklet(0, orders.data(), static_cast<int>(orders.size()),
                           static_cast<int>(count), 0, 0, age_ms);
}

void post_audio_worklet_clip(u16 sound, u32 channels, u32 frames,
                             std::span<const i16> samples) noexcept {
    g2t_post_audio_worklet(1, samples.data(), static_cast<int>(samples.size_bytes()), sound,
                           static_cast<int>(channels), static_cast<int>(frames), 0.0);
}

usize take_audio_worklet_ended(std::span<u32> words) noexcept {
    return static_cast<usize>(
        g2t_take_audio_worklet_ended(words.data(), static_cast<int>(words.size())));
}

AudioWorkletWait take_audio_worklet_wait() noexcept {
    std::array<f64, 3> values{};
    g2t_take_audio_worklet_wait(values.data());
    return {
        .last_ms  = static_cast<f32>(values[0]),
        .worst_ms = static_cast<f32>(values[1]),
        .count    = static_cast<u64>(values[2]),
    };
}

void log_viewport() noexcept {
    g2t_log_viewport(g2t_canvas_hidden(0), g2t_canvas_hidden(1), g2t_canvas_hidden(2),
                     g2t_canvas_hidden(3));
}

bool storage_available() noexcept {
    return g2t_storage_available() != 0;
}

std::optional<StoredBytes> storage_read(std::string_view key) {
    const int key_length = static_cast<int>(key.size());
    const int length     = g2t_storage_length(key.data(), key_length);
    if (length == -1) {
        return StoredBytes{};
    }
    if (length < 0) {
        return std::nullopt;
    }
    StoredBytes stored{.present = true,
                       .bytes   = std::vector<std::byte>(static_cast<usize>(length))};
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): bytes for JS
    auto* bytes = reinterpret_cast<unsigned char*>(stored.bytes.data());
    if (g2t_storage_copy(key.data(), key_length, bytes, length) == 0) {
        return std::nullopt;
    }
    return stored;
}

bool storage_write(std::string_view key, std::span<const std::byte> bytes) noexcept {
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): bytes for JS
    const auto* data = reinterpret_cast<const unsigned char*>(bytes.data());
    return g2t_storage_set(key.data(), static_cast<int>(key.size()), data,
                           static_cast<int>(bytes.size())) != 0;
}

bool storage_remove(std::string_view key) noexcept {
    return g2t_storage_remove(key.data(), static_cast<int>(key.size())) != 0;
}

void request_persistent_storage() noexcept {
    g2t_request_persistent_storage();
}

#else

bool is_browser() noexcept {
    return false;
}

void set_max_pixel_ratio(f32 /*ratio*/) noexcept {
}

void watch_page_lifecycle(PageListener /*listener*/, void* /*user*/) noexcept {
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

std::optional<Seconds> page_age() noexcept {
    return std::nullopt;
}

std::optional<DeviceReading> read_device() noexcept {
    return std::nullopt;
}

std::optional<Day> today() noexcept {
    return std::nullopt;
}

void change_max_pixel_ratio(f32 /*ratio*/) noexcept {
}

std::optional<MemoryReading> read_memory() noexcept {
    return std::nullopt;
}

void set_page_color(u32 /*srgb*/) noexcept {
}

void watch_browser_audio() noexcept {
}

void hold_browser_audio(bool /*held*/) noexcept {
}

std::optional<Seconds> browser_audio_latency() noexcept {
    return std::nullopt;
}

bool start_audio_worklet() noexcept {
    return false;
}

void post_audio_worklet_orders(std::span<const std::byte> /*orders*/, u32 /*count*/,
                               f64 /*age_ms*/) noexcept {
}

void post_audio_worklet_clip(u16 /*sound*/, u32 /*channels*/, u32 /*frames*/,
                             std::span<const i16> /*samples*/) noexcept {
}

usize take_audio_worklet_ended(std::span<u32> /*words*/) noexcept {
    return 0;
}

AudioWorkletWait take_audio_worklet_wait() noexcept {
    return {};
}

void loading_progress(f32 /*fraction*/) noexcept {
}

void loading_done() noexcept {
}

void loading_failed(std::string_view /*message*/) noexcept {
}

bool storage_available() noexcept {
    return false;
}

std::optional<StoredBytes> storage_read(std::string_view /*key*/) {
    return std::nullopt;
}

bool storage_write(std::string_view /*key*/, std::span<const std::byte> /*bytes*/) noexcept {
    return false;
}

bool storage_remove(std::string_view /*key*/) noexcept {
    return false;
}

void request_persistent_storage() noexcept {
}

#endif

} // namespace g2t::platform::web

#if defined(G2T_ONLINE_URL) && defined(__EMSCRIPTEN__)
// NOLINTBEGIN
// clang-format off
EM_JS_DEPS(g2t_signed, "$UTF8ToString,$getWasmTableEntry");
EM_JS(void, g2t_signed_request, (void* token, void* finish,
        const char* base, const char* location, const char* verb, const char* route,
        const char* payload, size_t limit), {
    const tasks = Module["g2tRequests"] ||= new Map();
    const controller = new AbortController();
    tasks.set(token, controller);
    const origin = UTF8ToString(base), slot = UTF8ToString(location);
    const method = UTF8ToString(verb), path = UTF8ToString(route), body = UTF8ToString(payload);
    const encoder = new TextEncoder();
    const hex = bytes => Array.from(new Uint8Array(bytes), x => x.toString(16).padStart(2, "0")).join("");

    // Keep a CryptoKey pair, never a serialised private seed. Recheck inside
    // the write transaction: two tabs can both have seen an empty store.
    const keys = async () => {
        const db = await new Promise((resolve, reject) => {
            const req = indexedDB.open("g2t-devices", 1);
            req.onupgradeneeded = () => req.result.createObjectStore("keys");
            req.onsuccess = () => resolve(req.result);
            req.onerror = reject;
        });
        const read = candidate => new Promise((resolve, reject) => {
            const tx = db.transaction("keys", candidate ? "readwrite" : "readonly");
            const store = tx.objectStore("keys");
            const req = store.get(slot);
            req.onsuccess = () => {
                if (!req.result && candidate) store.add(candidate, slot);
            };
            tx.oncomplete = () => resolve(req.result || candidate);
            tx.onabort = reject;
        });
        try {
            return await read() || await read(await crypto.subtle.generateKey("Ed25519", false, ["sign", "verify"]));
        } finally {
            db.close();
        }
    };
    const send = async (target, method, body, headers = {}) => {
        const res = await fetch(origin + target, {
            method, body: body || undefined, headers: { "Content-Type": "application/json", ...headers },
            redirect: "error", cache: "no-store", credentials: "omit", signal: controller.signal
        });
        const reader = res.body.getReader(), chunks = [];
        let size = 0;
        for (;;) {
            const { value, done } = await reader.read();
            if (done) break;
            size += value.length;
            if (size > limit) {
                controller.abort();
                throw new Error();
            }
            chunks.push(value);
        }
        const data = new Uint8Array(size);
        let offset = 0;
        for (const chunk of chunks) {
            data.set(chunk, offset);
            offset += chunk.length;
        }
        return { status: res.status, data };
    };
    const run = async () => {
        // An anonymous read does not open IndexedDB or request a challenge.
        if (!slot) return send(path, method, body);
        const pair = await keys();
        const key = hex(await crypto.subtle.exportKey("raw", pair.publicKey));
        const first = await send("/v1/challenge", "POST", JSON.stringify({ key }));
        if (first.status !== 200) return first;
        const nonce = JSON.parse(new TextDecoder().decode(first.data)).challenge;
        if (typeof nonce !== "string" || nonce.length !== 64 || /[^0-9a-f]/.test(nonce)) throw new Error();
        const bytes = encoder.encode(["g2t-v1", method, path, nonce, body].join(String.fromCharCode(10)));
        const signature = hex(await crypto.subtle.sign("Ed25519", pair.privateKey, bytes));
        const result = await send(path, method, body, {
            "X-Key": key, "X-Challenge": nonce, "X-Signature": signature
        });
        return { ...result, key };
    };
    const done = ({ status = 0, data = new Uint8Array(), key = "" } = {}) => {
        if (tasks.get(token) !== controller) return;
        clearTimeout(controller.timer);
        controller.data = data;
        controller.key = encoder.encode(key);
        getWasmTableEntry(finish)(token, status, data.length, key.length);
        tasks.delete(token);
    };
    controller.timer = setTimeout(() => { controller.abort(); done(); }, 12000);
    run().then(done, () => done());
});
EM_JS(void, g2t_signed_copy, (void* token, char* data, char* key), {
    const controller = Module["g2tRequests"].get(token);
    HEAPU8.set(controller.data, data);
    HEAPU8.set(controller.key, key);
});
EM_JS(void, g2t_signed_cancel, (void* token), {
    const tasks = Module["g2tRequests"], controller = tasks.get(token);
    if (controller) {
        tasks.delete(token);
        clearTimeout(controller.timer);
        controller.abort();
    }
});
// clang-format on
// NOLINTEND

namespace g2t::platform::web {
void start_signed(std::optional<SignedReply>& result, const std::string& location,
                  const std::string& method, const std::string& path, const std::string& body,
                  usize limit) {
    const auto finish = +[](void* target, int status, usize size, usize key_size) {
        auto& reply  = static_cast<std::optional<SignedReply>*>(target)->emplace();
        reply.status = status;
        reply.body.resize(size);
        reply.public_key.resize(key_size);
        g2t_signed_copy(target, reply.body.data(), reply.public_key.data());
    };
    g2t_signed_request(&result, reinterpret_cast<void*>(finish), G2T_ONLINE_URL, location.c_str(),
                       method.c_str(), path.c_str(), body.c_str(), limit);
}

void cancel_signed(std::optional<SignedReply>& result) noexcept {
    g2t_signed_cancel(&result);
}
} // namespace g2t::platform::web
#endif
