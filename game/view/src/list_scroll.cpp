#include <g2t/anim/smooth.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/view/list_scroll.hpp>

namespace g2t::view {
namespace {

// Released this long after its last move, a drag does not fling.
constexpr Seconds kStill = 0.1;

} // namespace

bool ListScroll::feed(const input::Event& event, const Rect& panel, Vec2 size, f32 scale) noexcept {
    switch (event.type) {
    case input::EventType::Scroll: target_ -= event.scroll.y * tuning_.wheel * scale; return true;
    case input::EventType::PointerDown: {
        const Vec2 at = event.position * size;
        if (drag_ || !panel.contains(at)) {
            return false;
        }
        drag_ = Drag{.kind = event.kind, .pointer = event.pointer, .y = at.y, .time = event.time};
        return true;
    }
    case input::EventType::PointerMove:
    case input::EventType::PointerUp:
    case input::EventType::PointerCancel: {
        if (!drag_ || drag_->kind != event.kind || drag_->pointer != event.pointer) {
            return false;
        }
        Drag&     drag = *drag_;
        const f32 y    = event.position.y * size.y;
        const f32 dt   = static_cast<f32>(event.time - drag.time);
        if (event.type == input::EventType::PointerMove) {
            target_ -= y - drag.y;
            if (dt > 0.0f) {
                drag.speed = anim::damp(drag.speed, (drag.y - y) / dt, tuning_.speed_half_life, dt);
            }
            drag.y    = y;
            drag.time = event.time;
        } else {
            // Let go while moving: the list glides on, slowing down.
            const bool moving =
                event.type == input::EventType::PointerUp && event.time - drag.time < kStill;
            if (moving) {
                target_ += drag.speed * tuning_.fling;
            }
            drag_.reset();
        }
        return true;
    }
    default: return false;
    }
}

void ListScroll::update(f32 dt) noexcept {
    target_ = clamp(target_, 0.0f, range_);
    shown_  = drag_ ? target_ : anim::damp(shown_, target_, tuning_.scroll_half_life, dt);
}

void ListScroll::reset() noexcept {
    target_ = 0.0f;
    shown_  = 0.0f;
    drag_.reset();
}

void ListScroll::set_range(f32 range) noexcept {
    range_  = range;
    target_ = clamp(target_, 0.0f, range_);
    shown_  = clamp(shown_, 0.0f, range_);
}

} // namespace g2t::view
