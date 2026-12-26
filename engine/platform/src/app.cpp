#include <g2t/platform/app.hpp>

#include "android/android.hpp"
#include "event_feed.hpp"
#include "safe_area.hpp"
#include "web/bridge.hpp"
#include <sokol_app.h>
#include <sokol_log.h>

#include <optional>

#ifdef __ANDROID__
#include <g2t/core/assert.hpp>

#include <array>
#endif

namespace g2t::platform {

namespace {

// Everything the sokol_app callbacks need. It lives as long as the program:
// in the browser, run() returns before the first frame.
struct Runtime {
    Application*     app = nullptr;
    EventFeed        feed;
    LifecycleTracker lifecycle;
    bool             mouse_down = false; // left button held over the window
};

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

// On a computer (C36): full screen and back with F11, as in most programs,
// or ⌃⌘F on a Mac (its keyboards keep F11 for the desktop). The game never
// sees these keys. Not in the browser (its own F11) nor on a phone.
[[nodiscard]] bool toggles_fullscreen(const sapp_event& event) noexcept {
#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)
    (void)event;
    return false;
#else
    if (event.type != SAPP_EVENTTYPE_KEY_DOWN || event.key_repeat) {
        return false;
    }
#ifdef __APPLE__
    constexpr bool kIsApple = true;
#else
    constexpr bool kIsApple = false;
#endif
    constexpr u32 kControlCommand = SAPP_MODIFIER_CTRL | SAPP_MODIFIER_SUPER;
    return event.key_code == SAPP_KEYCODE_F11 ||
           (kIsApple && event.key_code == SAPP_KEYCODE_F &&
            (event.modifiers & kControlCommand) == kControlCommand);
#endif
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
    for (int i = 0; i < event.num_touches; ++i) {
        const sapp_touchpoint& touch = event.touches[i];
        if (touch.changed) {
            runtime.feed.push(pointer_event(type, input::PointerKind::Touch, touch.identifier,
                                            touch.pos_x, touch.pos_y));
        }
    }
}

void on_mouse(Runtime& runtime, const sapp_event& event, input::EventType type) noexcept {
    runtime.feed.push(pointer_event(type, input::PointerKind::Mouse, input::kMousePointer,
                                    event.mouse_x, event.mouse_y));
}

void on_event(const sapp_event* event, void* user_data) noexcept {
    Runtime& runtime = runtime_from(user_data);
    using input::EventType;

    switch (event->type) {
    case SAPP_EVENTTYPE_CHAR:
        runtime.feed.push({.type = EventType::Character, .character = event->char_code});
        break;
    case SAPP_EVENTTYPE_KEY_DOWN:
    case SAPP_EVENTTYPE_KEY_UP:
        if (toggles_fullscreen(*event)) {
            sapp_toggle_fullscreen();
            break;
        }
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
        // Android: the activity paused (another app, the home screen, the
        // screen turned off). sokol_app keeps the OpenGL context; only the
        // window goes, and a new one comes on return (C35).
#ifdef __ANDROID__
        android::forget_window();
#endif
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

    // Android's back button or gesture (C35): Escape (the pause in flight,
    // back from a menu) when the game takes it; else, left unconsumed,
    // Android sends the app to the background (at the title).
    case SAPP_EVENTTYPE_ANDROID_BACK:
        if (runtime.app->takes_back()) {
            runtime.feed.push({.type = EventType::KeyDown, .key = input::Key::Escape});
            runtime.feed.push({.type = EventType::KeyUp, .key = input::Key::Escape});
            sapp_consume_event();
        }
        break;

    default: break;
    }
}

void on_init(void* user_data) noexcept {
#ifdef __ANDROID__
    android::log_start();
#endif
    refresh_safe_area();
    runtime_from(user_data).app->init();
}

void on_frame(void* user_data) noexcept {
    Runtime& runtime = runtime_from(user_data);
#ifdef __ANDROID__
    android::fit_framebuffer();
    if (android::take_insets_change()) {
        refresh_safe_area();
    }
    // The focus went and came back while no frame ran: the pause now.
    if (android::take_focus_loss()) {
        lifecycle_changed(runtime, runtime.lifecycle.focus(false));
        lifecycle_changed(runtime, runtime.lifecycle.focus(true));
    }
#endif
    runtime.app->frame(sapp_frame_duration(), runtime.feed.now(), runtime.feed.events());
    runtime.feed.clear();
}

#ifdef __ANDROID__
// What run() asked for, handed to sokol_app by sokol_main().
[[nodiscard]] std::optional<sapp_desc>& android_desc() noexcept {
    static std::optional<sapp_desc> desc;
    return desc;
}
#endif

} // namespace

int run(const WindowConfig& config, Application& app) {
    static Runtime runtime;
    runtime.app = &app;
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
#ifdef __ANDROID__
    android::set_max_pixel_ratio(config.max_pixel_ratio);
#endif
    desc.logger.func = slog_func;
#ifdef __ANDROID__
    android_desc() = desc; // opened by sokol_app once sokol_main() returns it
#else
    sapp_run(&desc);
#endif
    return 0;
}

f32 aspect_ratio() noexcept {
    return sapp_widthf() / sapp_heightf();
}

void quit() noexcept {
    sapp_request_quit();
}

} // namespace g2t::platform

#ifdef __ANDROID__
// Android has no main(): when the activity starts, sokol_app's
// ANativeActivity_onCreate asks for its sapp_desc here, on the activity's
// thread; the frames then run on sokol_app's own thread. The program's
// g2t_main() builds the game and calls run(), which only records the window
// (C35). When the activity is destroyed, sokol_app ends the process: the
// next start begins afresh.
sapp_desc sokol_main(int /*argc*/, char* /*argv*/[]) {
    static std::array<char, 4> program{'g', '2', 't', '\0'};
    std::array<char*, 2>       arguments{program.data(), nullptr};
    g2t_main(1, arguments.data());
    G2T_ASSERT(g2t::platform::android_desc().has_value(), "g2t_main() must call platform::run()");
    return *g2t::platform::android_desc();
}
#endif
