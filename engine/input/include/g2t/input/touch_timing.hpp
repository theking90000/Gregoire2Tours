#pragma once

#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>

namespace g2t::input {

// The timing of the touches, for the performance counter (C19 T3: the swipe
// lag on iPhone). "Worst" values cover the last 5 to 10 seconds.
struct TouchReading {
    // From the finger landing to the event that completed the last gesture
    // (on the events' times): short with many moves means the events came
    // late, all at once.
    f64 gesture_ms       = 0.0;
    f64 gesture_ms_worst = 0.0;
    u32 gesture_moves    = 0;    // moves between the finger landing and the gesture
    f32 gesture_start_y  = 0.0f; // where the finger landed, [0, 1] from the top
    // How long touch events waited for the frame that handles them.
    f64 wait_ms       = 0.0;
    f64 wait_ms_worst = 0.0;
    // Touch events handled in one frame.
    u32 burst        = 0;
    u32 burst_worst  = 0;
    u32 focus_losses = 0; // since the start
};

// Follows the touch events frame by frame:
//
//     timing.begin_frame(now);
//     for (const Event& event : events) {
//         timing.feed(event);
//         if (event completed a gesture) timing.gesture(event);
//     }
class TouchTiming {
public:
    static constexpr Seconds kWindow = 5.0;

    void begin_frame(Seconds now) noexcept;
    void feed(const Event& event) noexcept;
    // `completing` (a touch event) made the controls recognise a gesture.
    void gesture(const Event& completing) noexcept;

    [[nodiscard]] TouchReading reading() const noexcept;

private:
    struct Worst {
        f64 gesture_ms = 0.0;
        f64 wait_ms    = 0.0;
        u32 burst      = 0;
    };

    TouchReading last_;
    Worst        current_;  // this window
    Worst        previous_; // the one before
    Seconds      window_start_ = 0.0;
    Seconds      now_          = 0.0;
    Seconds      down_time_    = 0.0;
    u32          moves_        = 0;
    f32          down_y_       = 0.0f;
};

} // namespace g2t::input
