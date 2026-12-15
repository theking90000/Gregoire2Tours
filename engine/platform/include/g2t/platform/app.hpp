#pragma once

#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>
#include <g2t/platform/lifecycle.hpp>

namespace g2t::platform {

// How the browser hands the screen's touches to the game (C20 T2b: on an
// iPhone, a finger held on the screen, even still, slowed every frame to
// about 45 ms). Ignored natively.
enum class TouchInput : u8 {
    // sokol_app's listeners on the canvas: not passive, they cancel the
    // browser's own handling of each touch (preventDefault).
    Blocking,
    // The game's own passive touch listeners on the canvas: the browser never
    // waits for the page before going on with a touch. The page's CSS
    // (`touch-action: none`) keeps it from scrolling or zooming.
    Passive,
    // Passive pointer events (`pointerType` "touch") instead of touch events.
    Pointer,
};

struct WindowConfig {
    const char* title  = "Grégoire2Tours";
    i32         width  = 1280;
    i32         height = 720;

    // Multisample anti-aliasing of the window: 1 (off) or 4. Fixed for the
    // life of the window. Smooths the edges of low-poly models, which would
    // otherwise shimmer.
    i32 sample_count = 4;

    // In the browser, the most framebuffer pixels per CSS pixel. Phones
    // report 3; rendering at 2 is still sharp and draws 2.25× fewer pixels
    // (with 4× MSAA, ~42 MB of framebuffer instead of ~95 MB on a large
    // phone). Natively the screen's own ratio is used.
    f32 max_pixel_ratio = 2.0f;

    TouchInput touch_input = TouchInput::Blocking;
};

// The game, as seen by the platform layer. Callbacks run on the main thread,
// one after the other: init() once the window and graphics context exist,
// frame() every display refresh, shutdown() before the window closes.
class Application {
public:
    Application()                              = default;
    Application(const Application&)            = delete;
    Application& operator=(const Application&) = delete;
    Application(Application&&)                 = delete;
    Application& operator=(Application&&)      = delete;
    virtual ~Application()                     = default;

    virtual void init() = 0;

    // `frame_time`: smoothed duration of the last frame, to advance clocks
    // and animations. `now`: the platform clock at the start of this frame,
    // the clock that stamps `input::Event::time`. `events`: everything
    // received since the previous frame, oldest first; only valid during the
    // call.
    virtual void frame(Seconds frame_time, Seconds now, const input::EventQueue& events) = 0;

    virtual void shutdown() = 0;

    // The game went to the background, came back, or is about to close
    // (C30, decision 13). Called at once, on the main thread, between
    // frames, and possibly while no frame runs (a hidden tab draws
    // nothing): the place for what cannot wait, putting the save out of
    // harm's way and stopping the sound. Leaving or regaining
    // Lifecycle::Active is also queued as a FocusLost / FocusGained input
    // event for the next frame (the pause). Possibly before init().
    virtual void lifecycle(LifecycleChange /*change*/) {}
};

// Opens the window and drives `app` until it closes.
//
// Natively this blocks until the window is closed. In the browser it returns
// immediately and the frames are driven by requestAnimationFrame, so `app`
// must outlive the call (e.g. a static in main()).
int run(const WindowConfig& config, Application& app);

[[nodiscard]] f32 aspect_ratio() noexcept;

// Asks the window to close (natively: run() then returns, after the
// Application's shutdown()). Used by the debug tools' screenshot (C19).
void quit() noexcept;

} // namespace g2t::platform
