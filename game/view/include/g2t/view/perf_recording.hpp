#pragma once

#include <g2t/core/types.hpp>
#include <g2t/view/debug_overlay.hpp>

#include <array>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace g2t::view {

// One frame of a recorded game (C20 T2).
struct FrameSample {
    f32  interval_ms = 0.0f;  // from the previous frame's start to this one's: what the player sees
    f32  work_ms     = 0.0f;  // the time the game's own code took (CPU, the GPU's work excluded)
    bool moving      = false; // the plane in a move (a lane change, a jump, a dive)
    bool touching    = false; // a finger on the screen, or touch events this frame
};

// The frame times of some of a game's frames.
struct FrameTimes {
    u32 frames     = 0;
    f64 fps        = 0.0; // frames / their summed intervals
    f64 p50_ms     = 0.0;
    f64 p95_ms     = 0.0;
    f64 p99_ms     = 0.0;
    f64 worst_ms   = 0.0;
    u32 slow       = 0;   // frames over PerfBudget::slow_ms
    f64 slow_share = 0.0; // slow / frames
};

// One of the worst frames, and when it came.
struct WorstFrame {
    Seconds at          = 0.0; // into the recording, summed intervals
    f32     interval_ms = 0.0f;
    f32     work_ms     = 0.0f;
    bool    moving      = false;
};

// The budget (C20, decision 1): 60 frames per second, steady; at most 1 %
// of frames over 20 ms in a 3-minute game; the title in under 3 s.
struct PerfBudget {
    f64     fps        = 59.0; // a 60 Hz screen's average, give or take the clock's jitter
    f64     slow_ms    = 20.0;
    f64     slow_share = 0.01;
    Seconds title      = 3.0;
    Seconds game       = 180.0; // the length of a game that measures the budget
};

// A recorded game, summed up.
struct PerfReport {
    Seconds    duration = 0.0; // summed intervals of the recorded frames
    FrameTimes all;
    FrameTimes moving;   // frames with the plane in a move
    FrameTimes steady;   // the others
    FrameTimes touching; // frames with a finger on the screen
    // The game's own work per frame (CPU): high with slow frames, the game
    // is too slow; low, the time goes elsewhere (GPU, browser, compositor).
    f64 work_p50_ms   = 0.0;
    f64 work_p95_ms   = 0.0;
    f64 work_worst_ms = 0.0;
    // Frames left out: paused, or gaps (a hidden tab, a debugger) longer
    // than PerfRecording::kGap.
    u32 skipped = 0;
    // The recording filled up: the report covers its first kCapacity frames.
    bool                      full = false;
    std::array<WorstFrame, 5> worst{}; // the longest first
    usize                     worst_count = 0;
};

// What the report says along with the frames: measured elsewhere.
struct PerfContext {
    std::string_view       backend;             // gfx::Device::backend()
    std::string_view       quality;             // the quality profile at the end (C20 T3)
    u64                    memory_used     = 0; // platform::MemoryReading, bytes
    u64                    memory_reserved = 0;
    u64                    memory_script   = 0;
    bool                   memory_peak     = false;
    std::optional<Seconds> title; // from the launch to the title screen
};

// Records the time of every frame of a game, with `?perf` / `--perf`
// (C20 T2): a fixed buffer, reserved once, so recording never allocates;
// the report is computed when the game ends.
//
//     PerfRecording recording; // at start-up: reserves its buffers
//     recording.start();       // the game starts
//     recording.add({.interval_ms = 16.7f, .work_ms = 4.2f});  // every frame
//     const PerfReport report = recording.finish();           // the game is over
class PerfRecording {
public:
    // 9 minutes at 60 Hz, 4.5 at 120 Hz.
    static constexpr usize kCapacity = usize{1} << 15u;
    // A longer interval is not a frame the player saw: the tab was hidden,
    // the page frozen. Left out, counted as skipped.
    static constexpr f32 kGap = 1000.0f;

    explicit PerfRecording(PerfBudget budget = {});

    // Forgets the last game and starts recording.
    void               start() noexcept;
    [[nodiscard]] bool recording() const noexcept { return recording_; }
    // A frame, while recording (ignored otherwise). `skip`: a frame not to
    // count (the game paused).
    void add(FrameSample frame, bool skip = false) noexcept;
    // Stops and sums up; no allocation.
    [[nodiscard]] PerfReport finish() noexcept;

    [[nodiscard]] const PerfBudget& budget() const noexcept { return budget_; }

private:
    enum class Subset : u8 { All, Moving, Steady, Touching };
    [[nodiscard]] FrameTimes times_of(Subset subset) noexcept;

    PerfBudget               budget_;
    std::vector<FrameSample> frames_;  // capacity kCapacity, reserved once
    std::vector<f32>         scratch_; // the same, for the percentiles
    usize                    size_      = 0;
    u32                      skipped_   = 0;
    bool                     full_      = false;
    bool                     recording_ = false;
};

// The report on screen (C20 T2): short lines (about 30 characters, a
// phone's width in the debug font), formatted without allocating.
//
//     game 182s  WebGL2 / GLES3 high
//     fps 59.8  >20ms 0.4% (43)
//     p50 16.7 p95 17.2 p99 33.3
//     worst 52.1 ms at 95.2 s
//     cpu p50 3.1 p95 5.0 max 14.2
//     moves 58.1 fps >20ms 1.2%
//     still 60.0 fps >20ms 0.1%
//     touch 57.2 fps >20ms 2.0%
//     mem 52/96 MB  js 31 MB
//     title 2.4 s
//     budget ok
struct PerfLines {
    std::array<TextLine, 11> lines{};
    usize                    count = 0;

    [[nodiscard]] std::span<const TextLine> view() const noexcept {
        return std::span(lines).first(count);
    }
};

[[nodiscard]] PerfLines format_report(const PerfReport& report, const PerfContext& context,
                                      const PerfBudget& budget) noexcept;

// What breaks the budget, in a few words ("fps >20ms title short"), or
// nothing.
struct BudgetCheck {
    bool fps         = true; // average high enough
    bool slow        = true; // few frames over slow_ms
    bool title       = true; // the title on time (true when unknown)
    bool long_enough = true; // the game lasted budget.game

    [[nodiscard]] bool met() const noexcept { return fps && slow && title; }
};

[[nodiscard]] BudgetCheck check_budget(const PerfReport& report, const PerfContext& context,
                                       const PerfBudget& budget) noexcept;

// The report in the log (natively the terminal, in the browser the
// console): the lines above, and the worst frames.
void log_report(const PerfReport& report, const PerfContext& context,
                const PerfBudget& budget) noexcept;

} // namespace g2t::view
