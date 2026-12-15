#include <g2t/platform/app.hpp>

#include "event_feed.hpp"
#include "safe_area.hpp"
#include "web/bridge.hpp"
#include <sokol_app.h>
#include <sokol_log.h>

#include <array>
#include <optional>
#include <utility>

namespace g2t::platform {

namespace {

// Everything the sokol_app callbacks need. It lives as long as the program:
// in the browser, run() returns before the first frame.
struct Runtime {
    Application*     app = nullptr;
    EventFeed        feed;
    LifecycleTracker lifecycle;
    bool             mouse_down  = false; // left button held over the window
    TouchInput       touch_input = TouchInput::Blocking;
    // The last touch: the mouse events a browser makes up after a tap
    // (with passive touch listeners nothing cancels them) are dropped.
    std::optional<Seconds> last_touch;
};

// A browser's compatibility mouse events follow a tap within a few hundred
// milliseconds.
constexpr Seconds kTouchMouseWindow = 1.0;

[[nodiscard]] bool mouse_from_touch(const Runtime& runtime) noexcept {
    return runtime.last_touch && runtime.feed.now() - *runtime.last_touch < kTouchMouseWindow;
}

[[nodiscard]] Runtime& runtime_from(void* user_data) noexcept {
    return *static_cast<Runtime*>(user_data);
}

[[nodiscard]] input::Key translate_key(sapp_keycode key) noexcept {
    if (key >= SAPP_KEYCODE_A && key <= SAPP_KEYCODE_Z) {
        return static_cast<input::Key>(static_cast<int>(input::Key::A) + (key - SAPP_KEYCODE_A));
    }
    switch (key) {
    case SAPP_KEYCODE_LEFT: return input::Key::Left;
    case SAPP_KEYCODE_RIGHT: return input::Key::Right;
    case SAPP_KEYCODE_UP: return input::Key::Up;
    case SAPP_KEYCODE_DOWN: return input::Key::Down;
    case SAPP_KEYCODE_SPACE: return input::Key::Space;
    case SAPP_KEYCODE_ENTER: return input::Key::Enter;
    case SAPP_KEYCODE_ESCAPE: return input::Key::Escape;
    case SAPP_KEYCODE_TAB: return input::Key::Tab;
    case SAPP_KEYCODE_BACKSPACE: return input::Key::Backspace;
    case SAPP_KEYCODE_LEFT_BRACKET: return input::Key::LeftBracket;
    case SAPP_KEYCODE_RIGHT_BRACKET: return input::Key::RightBracket;
    default: return input::Key::Other;
    }
}

[[nodiscard]] Vec2 screen_size() noexcept {
    return {sapp_widthf(), sapp_heightf()};
}

// sokol_app gives pixels; input events carry [0, 1] positions.
[[nodiscard]] input::Event pointer_event(input::EventType type, input::PointerKind kind,
                                         input::PointerId pointer, f32 x, f32 y) noexcept {
    const Vec2 screen = screen_size();
    return {
        .type     = type,
        .kind     = kind,
        .pointer  = pointer,
        .position = {x / screen.x, y / screen.y},
        .screen   = screen,
    };
}

// One lifecycle for everyone (C30, decision 13): the frame's input events
// (the pause) and the application, at once (the save, the sound).
void lifecycle_changed(Runtime& runtime, std::optional<LifecycleChange> change) {
    if (!change) {
        return;
    }
    if (change->focus_lost()) {
        runtime.mouse_down = false;
        runtime.feed.push({.type = input::EventType::FocusLost});
    } else if (change->focus_gained()) {
        runtime.feed.push({.type = input::EventType::FocusGained});
    }
    runtime.app->lifecycle(*change);
}

void on_page(void* user, web::PageSignal signal) noexcept {
    Runtime& runtime = runtime_from(user);
    switch (signal) {
    case web::PageSignal::Shown:
        lifecycle_changed(runtime, runtime.lifecycle.visibility(true));
        break;
    case web::PageSignal::Hidden:
        lifecycle_changed(runtime, runtime.lifecycle.visibility(false));
        break;
    case web::PageSignal::Leaving:
        lifecycle_changed(runtime, runtime.lifecycle.closing(true));
        break;
    case web::PageSignal::Back: lifecycle_changed(runtime, runtime.lifecycle.closing(false)); break;
    }
}

void on_touches(Runtime& runtime, const sapp_event& event, input::EventType type) noexcept {
    runtime.last_touch = runtime.feed.now();
    for (int i = 0; i < event.num_touches; ++i) {
        const sapp_touchpoint& touch = event.touches[i];
        if (touch.changed) {
            runtime.feed.push(pointer_event(type, input::PointerKind::Touch, touch.identifier,
                                            touch.pos_x, touch.pos_y));
        }
    }
}

// A touch from the game's own listeners (TouchInput::Passive, Pointer).
void on_web_touch(void* user, int type, int id, double x, double y) noexcept {
    using input::EventType;
    constexpr std::array kTypes{
        EventType::PointerDown,
        EventType::PointerMove,
        EventType::PointerUp,
        EventType::PointerCancel,
    };
    if (type < 0 || std::cmp_greater_equal(type, kTypes.size())) {
        return;
    }
    Runtime& runtime   = runtime_from(user);
    runtime.last_touch = runtime.feed.now();
    const f32 scale    = sapp_dpi_scale(); // CSS pixels to framebuffer pixels, as sokol_app
    runtime.feed.push(pointer_event(kTypes.at(static_cast<usize>(type)), input::PointerKind::Touch,
                                    static_cast<input::PointerId>(static_cast<u32>(id)),
                                    static_cast<f32>(x) * scale, static_cast<f32>(y) * scale));
}

void on_mouse(Runtime& runtime, const sapp_event& event, input::EventType type) noexcept {
    if (mouse_from_touch(runtime)) {
        return;
    }
    runtime.feed.push(pointer_event(type, input::PointerKind::Mouse, input::kMousePointer,
                                    event.mouse_x, event.mouse_y));
}

void on_event(const sapp_event* event, void* user_data) noexcept {
    Runtime& runtime = runtime_from(user_data);
    using input::EventType;

    switch (event->type) {
    case SAPP_EVENTTYPE_KEY_DOWN:
    case SAPP_EVENTTYPE_KEY_UP:
        runtime.feed.push({
            .type = event->type == SAPP_EVENTTYPE_KEY_DOWN ? EventType::KeyDown : EventType::KeyUp,
            .key  = translate_key(event->key_code),
            .repeat = event->key_repeat,
        });
        break;

    // Only the left button acts as a finger; the others are ignored.
    case SAPP_EVENTTYPE_MOUSE_DOWN:
        if (event->mouse_button == SAPP_MOUSEBUTTON_LEFT && !runtime.mouse_down) {
            runtime.mouse_down = true;
            on_mouse(runtime, *event, EventType::PointerDown);
        }
        break;
    case SAPP_EVENTTYPE_MOUSE_UP:
        if (event->mouse_button == SAPP_MOUSEBUTTON_LEFT && runtime.mouse_down) {
            runtime.mouse_down = false;
            on_mouse(runtime, *event, EventType::PointerUp);
        }
        break;
    case SAPP_EVENTTYPE_MOUSE_MOVE: on_mouse(runtime, *event, EventType::PointerMove); break;
    case SAPP_EVENTTYPE_MOUSE_SCROLL: {
        input::Event scroll = pointer_event(EventType::Scroll, input::PointerKind::Mouse,
                                            input::kMousePointer, event->mouse_x, event->mouse_y);
        scroll.scroll       = {event->scroll_x, event->scroll_y};
        runtime.feed.push(scroll);
        break;
    }
    case SAPP_EVENTTYPE_MOUSE_LEAVE:
        // The release may happen outside the window, where we would not see it.
        if (runtime.mouse_down) {
            runtime.mouse_down = false;
            on_mouse(runtime, *event, EventType::PointerCancel);
        }
        break;

    case SAPP_EVENTTYPE_TOUCHES_BEGAN: on_touches(runtime, *event, EventType::PointerDown); break;
    case SAPP_EVENTTYPE_TOUCHES_MOVED: on_touches(runtime, *event, EventType::PointerMove); break;
    case SAPP_EVENTTYPE_TOUCHES_ENDED: on_touches(runtime, *event, EventType::PointerUp); break;
    case SAPP_EVENTTYPE_TOUCHES_CANCELLED:
        on_touches(runtime, *event, EventType::PointerCancel);
        break;

    case SAPP_EVENTTYPE_UNFOCUSED:
        lifecycle_changed(runtime, runtime.lifecycle.focus(false));
        break;
    case SAPP_EVENTTYPE_FOCUSED: lifecycle_changed(runtime, runtime.lifecycle.focus(true)); break;
    case SAPP_EVENTTYPE_ICONIFIED:
    case SAPP_EVENTTYPE_SUSPENDED:
        lifecycle_changed(runtime, runtime.lifecycle.visibility(false));
        break;
    case SAPP_EVENTTYPE_RESTORED:
    case SAPP_EVENTTYPE_RESUMED:
        lifecycle_changed(runtime, runtime.lifecycle.visibility(true));
        break;
    // The window is closing (natively): the last moment to save.
    case SAPP_EVENTTYPE_QUIT_REQUESTED:
        lifecycle_changed(runtime, runtime.lifecycle.closing(true));
        break;

    // Also sent on rotation, when the safe area changes too.
    case SAPP_EVENTTYPE_RESIZED: refresh_safe_area(); break;

    default: break;
    }
}

void on_init(void* user_data) noexcept {
    refresh_safe_area();
    Runtime& runtime = runtime_from(user_data);
    if (runtime.touch_input != TouchInput::Blocking) {
        web::watch_touches(runtime.touch_input == TouchInput::Pointer, on_web_touch, &runtime);
    }
    runtime_from(user_data).app->init();
}

void on_frame(void* user_data) noexcept {
    Runtime& runtime = runtime_from(user_data);
    runtime.app->frame(sapp_frame_duration(), runtime.feed.now(), runtime.feed.events());
    runtime.feed.clear();
}

} // namespace

int run(const WindowConfig& config, Application& app) {
    static Runtime runtime;
    runtime.app         = &app;
    runtime.touch_input = config.touch_input;
    web::watch_page_lifecycle(on_page, &runtime);

    sapp_desc desc{};
    desc.user_data           = &runtime;
    desc.init_userdata_cb    = on_init;
    desc.frame_userdata_cb   = on_frame;
    desc.cleanup_userdata_cb = [](void* user) { runtime_from(user).app->shutdown(); };
    desc.event_userdata_cb   = on_event;
    desc.window_title        = config.title;
    desc.width               = config.width;
    desc.height              = config.height;
    desc.high_dpi            = true;
    desc.sample_count        = config.sample_count;
    desc.depth_format        = SAPP_PIXELFORMAT_DEPTH;
    // Never an sRGB swapchain: WebGL2 cannot have one, so the shaders encode
    // their output to sRGB themselves on every backend (C01, decision 14).
    // gfx::Device checks it.
    desc.srgb = false;
    web::set_max_pixel_ratio(config.max_pixel_ratio);
    desc.logger.func = slog_func;
    sapp_run(&desc);
    return 0;
}

f32 aspect_ratio() noexcept {
    return sapp_widthf() / sapp_heightf();
}

void quit() noexcept {
    sapp_request_quit();
}

} // namespace g2t::platform
