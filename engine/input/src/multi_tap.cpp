#include <g2t/input/multi_tap.hpp>

#include <algorithm>

namespace g2t::input {

bool MultiTap::remove(PointerId pointer) noexcept {
    for (u32 i = 0; i < count_; ++i) {
        if (down_.at(i) == pointer) {
            down_.at(i) = down_.at(count_ - 1);
            --count_;
            return true;
        }
    }
    return false;
}

MultiTapResult MultiTap::feed(const Event& event) noexcept {
    if (event.type == EventType::FocusLost) {
        *this = MultiTap(fingers_, max_duration_);
        return {};
    }
    if (!event.is_pointer() || event.kind != PointerKind::Touch) {
        return {};
    }

    MultiTapResult result;
    switch (event.type) {
    case EventType::PointerDown:
        if (count_ == 0) {
            most_    = 0;
            started_ = event.time;
            claimed_ = false;
            spoiled_ = false;
        }
        if (count_ < kMaxFingers) {
            down_.at(count_) = event.pointer;
            ++count_;
        } else {
            spoiled_ = true; // more fingers than we follow
        }
        most_ = std::max(most_, count_);
        if (count_ >= 2 && !claimed_) {
            claimed_      = true;
            result.cancel = down_.at(0);
        }
        result.claimed = claimed_;
        return result;

    case EventType::PointerMove: result.claimed = claimed_; return result;

    case EventType::PointerUp:
    case EventType::PointerCancel: {
        if (!remove(event.pointer)) {
            result.claimed = claimed_;
            return result;
        }
        result.claimed = claimed_;
        if (event.type == EventType::PointerCancel) {
            spoiled_ = true;
        }
        if (count_ == 0 && claimed_) {
            result.tap = !spoiled_ && most_ == fingers_ && event.time - started_ <= max_duration_;
            claimed_   = false;
        }
        return result;
    }

    default: return result;
    }
}

} // namespace g2t::input
