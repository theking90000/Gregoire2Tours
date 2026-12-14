#include <g2t/platform/lifecycle.hpp>

#include <doctest/doctest.h>

#include <optional>

using namespace g2t;
using platform::Lifecycle;
using platform::LifecycleChange;
using platform::LifecycleTracker;

namespace {

[[nodiscard]] std::optional<LifecycleChange> change(Lifecycle from, Lifecycle to) {
    return LifecycleChange{.from = from, .to = to};
}

} // namespace

static_assert(platform::has_focus(Lifecycle::Active));
static_assert(!platform::has_focus(Lifecycle::Unfocused));
static_assert(!platform::in_background(Lifecycle::Unfocused));
static_assert(platform::in_background(Lifecycle::Hidden));
static_assert(platform::in_background(Lifecycle::Closing));
static_assert(LifecycleChange{.from = Lifecycle::Active, .to = Lifecycle::Hidden}.focus_lost());
static_assert(!LifecycleChange{.from = Lifecycle::Unfocused, .to = Lifecycle::Hidden}.focus_lost());
static_assert(LifecycleChange{.from = Lifecycle::Hidden, .to = Lifecycle::Active}.focus_gained());
static_assert(
    !LifecycleChange{.from = Lifecycle::Hidden, .to = Lifecycle::Unfocused}.focus_gained());

TEST_CASE("lifecycle: a tab switch is one change, however many signals") {
    LifecycleTracker tracker;
    CHECK(tracker.state() == Lifecycle::Active);
    // The browser blurs the window, then hides the tab: the pause comes once.
    CHECK(tracker.focus(false) == change(Lifecycle::Active, Lifecycle::Unfocused));
    CHECK(tracker.visibility(false) == change(Lifecycle::Unfocused, Lifecycle::Hidden));
    CHECK(tracker.visibility(false) == std::nullopt);
    CHECK(tracker.focus(false) == std::nullopt);
    // Back: shown again means focused, as before C30; the focus that follows changes nothing.
    CHECK(tracker.visibility(true) == change(Lifecycle::Hidden, Lifecycle::Active));
    CHECK(tracker.focus(true) == std::nullopt);
}

TEST_CASE("lifecycle: the focus coming back before the tab changes nothing yet") {
    LifecycleTracker tracker;
    CHECK(tracker.visibility(false) == change(Lifecycle::Active, Lifecycle::Hidden));
    CHECK(tracker.focus(true) == std::nullopt); // still hidden
    CHECK(tracker.visibility(true) == change(Lifecycle::Hidden, Lifecycle::Active));
}

TEST_CASE("lifecycle: another window takes the focus, the game stays visible") {
    LifecycleTracker      tracker;
    const LifecycleChange lost = tracker.focus(false).value_or(LifecycleChange{});
    CHECK(lost.focus_lost());                      // the pause
    CHECK_FALSE(platform::in_background(lost.to)); // the sound goes on
    CHECK(tracker.focus(true).value_or(LifecycleChange{}).focus_gained());
}

TEST_CASE("lifecycle: closing wins over everything, and the page may come back") {
    LifecycleTracker tracker;
    CHECK(tracker.visibility(false) == change(Lifecycle::Active, Lifecycle::Hidden));
    CHECK(tracker.closing(true) == change(Lifecycle::Hidden, Lifecycle::Closing));
    CHECK(tracker.visibility(true) == std::nullopt); // still closing
    // Restored from the back-forward cache, visible.
    CHECK(tracker.closing(false) == change(Lifecycle::Closing, Lifecycle::Active));
}

TEST_CASE("lifecycle: closing a window in view pauses, stops the sound and saves at once") {
    // Natively, QUIT_REQUESTED; in the browser, pagehide without a
    // visibilitychange first (some browsers).
    LifecycleTracker      tracker;
    const LifecycleChange closing = tracker.closing(true).value_or(LifecycleChange{});
    CHECK(closing == LifecycleChange{.from = Lifecycle::Active, .to = Lifecycle::Closing});
    CHECK(closing.focus_lost());
    CHECK(platform::in_background(closing.to));
}

TEST_CASE("lifecycle: names for the log") {
    CHECK(platform::name(Lifecycle::Active) == "active");
    CHECK(platform::name(Lifecycle::Unfocused) == "unfocused");
    CHECK(platform::name(Lifecycle::Hidden) == "hidden");
    CHECK(platform::name(Lifecycle::Closing) == "closing");
}
