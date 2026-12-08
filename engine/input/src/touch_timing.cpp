#include <g2t/input/touch_timing.hpp>

#include <algorithm>

namespace g2t::input {

void TouchTiming::begin_frame(Seconds now) noexcept {
    now_        = now;
    last_.burst = 0;
    if (now - window_start_ >= kWindow) {
        previous_     = current_;
        current_      = {};
        window_start_ = now;
    }
}

void TouchTiming::feed(const Event& event) noexcept {
    if (event.type == EventType::FocusLost) {
        ++last_.focus_losses;
        return;
    }
    if (!event.is_pointer() || event.kind != PointerKind::Touch) {
        return;
    }
    ++last_.burst;
    current_.burst   = std::max(current_.burst, last_.burst);
    last_.wait_ms    = (now_ - event.time) * 1000.0;
    current_.wait_ms = std::max(current_.wait_ms, last_.wait_ms);
    if (event.type == EventType::PointerDown) {
        down_time_ = event.time;
        down_y_    = event.position.y;
        moves_     = 0;
    } else if (event.type == EventType::PointerMove) {
        ++moves_;
    }
}

void TouchTiming::gesture(const Event& completing) noexcept {
    if (!completing.is_pointer() || completing.kind != PointerKind::Touch) {
        return;
    }
    last_.gesture_ms      = (completing.time - down_time_) * 1000.0;
    last_.gesture_moves   = moves_;
    last_.gesture_start_y = down_y_;
    current_.gesture_ms   = std::max(current_.gesture_ms, last_.gesture_ms);
}

TouchReading TouchTiming::reading() const noexcept {
    TouchReading reading     = last_;
    reading.gesture_ms_worst = std::max(current_.gesture_ms, previous_.gesture_ms);
    reading.wait_ms_worst    = std::max(current_.wait_ms, previous_.wait_ms);
    reading.burst_worst      = std::max(current_.burst, previous_.burst);
    return reading;
}

} // namespace g2t::input
