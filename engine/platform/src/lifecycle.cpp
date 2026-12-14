#include <g2t/platform/lifecycle.hpp>

namespace g2t::platform {

std::string_view name(Lifecycle state) noexcept {
    switch (state) {
    case Lifecycle::Active: return "active";
    case Lifecycle::Unfocused: return "unfocused";
    case Lifecycle::Hidden: return "hidden";
    case Lifecycle::Closing: return "closing";
    }
    return "?";
}

std::optional<LifecycleChange> LifecycleTracker::focus(bool focused) noexcept {
    focused_ = focused;
    return refresh();
}

std::optional<LifecycleChange> LifecycleTracker::visibility(bool visible) noexcept {
    visible_ = visible;
    if (visible) {
        focused_ = true;
    }
    return refresh();
}

std::optional<LifecycleChange> LifecycleTracker::closing(bool closing) noexcept {
    closing_ = closing;
    return refresh();
}

std::optional<LifecycleChange> LifecycleTracker::refresh() noexcept {
    Lifecycle state = Lifecycle::Active;
    if (closing_) {
        state = Lifecycle::Closing;
    } else if (!visible_) {
        state = Lifecycle::Hidden;
    } else if (!focused_) {
        state = Lifecycle::Unfocused;
    }
    if (state == state_) {
        return std::nullopt;
    }
    const LifecycleChange change{.from = state_, .to = state};
    state_ = state;
    return change;
}

} // namespace g2t::platform
