#pragma once

#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>

namespace g2t::platform {

struct WindowConfig {
    const char* title  = "Grégoire2Tours";
    i32         width  = 1280;
    i32         height = 720;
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
};

// Opens the window and drives `app` until it closes.
//
// Natively this blocks until the window is closed. In the browser it returns
// immediately and the frames are driven by requestAnimationFrame, so `app`
// must outlive the call (e.g. a static in main()).
int run(const WindowConfig& config, Application& app);

[[nodiscard]] f32 aspect_ratio() noexcept;

} // namespace g2t::platform
