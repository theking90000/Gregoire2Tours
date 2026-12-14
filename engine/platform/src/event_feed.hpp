#pragma once

#include <g2t/input/event.hpp>

namespace g2t::platform {

// Collects the input events of the current frame and stamps them with the
// platform clock. Fed by sokol_app callbacks, and by the lifecycle
// (FocusLost / FocusGained, app.cpp).
class EventFeed {
public:
    EventFeed() noexcept;

    // Seconds since the feed was created.
    [[nodiscard]] Seconds now() const noexcept;

    // Stamps `event` with now() and queues it (dropped, with a warning, when
    // the frame's queue is full).
    void push(input::Event event) noexcept;

    [[nodiscard]] const input::EventQueue& events() const noexcept { return events_; }
    void                                   clear() noexcept { events_.clear(); }

private:
    u64               start_;
    input::EventQueue events_;
    bool              reported_overflow_ = false;
};

} // namespace g2t::platform
