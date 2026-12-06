#include "event_feed.hpp"

#include <g2t/core/log.hpp>

#include <sokol_time.h>

namespace g2t::platform {

namespace {

[[nodiscard]] u64 start_clock() noexcept {
    stm_setup();
    return stm_now();
}

} // namespace

EventFeed::EventFeed() noexcept : start_(start_clock()) {
}

Seconds EventFeed::now() const noexcept {
    return stm_sec(stm_since(start_));
}

void EventFeed::push(input::Event event) noexcept {
    event.time = now();
    if (events_.push(event)) {
        return;
    }
    // Once per run: if this ever happens, kMaxEventsPerFrame is too small.
    if (!reported_overflow_) {
        reported_overflow_ = true;
        log::warning("input: more than {} events in one frame, dropping the rest",
                     input::kMaxEventsPerFrame);
    }
}

void EventFeed::focus_changed(bool focused) noexcept {
    if (focused == focused_) {
        return;
    }
    focused_ = focused;
    push({.type = focused ? input::EventType::FocusGained : input::EventType::FocusLost});
}

} // namespace g2t::platform
