#include <g2t/core/log.hpp>
#include <g2t/view/perf_recording.hpp>

#include <algorithm>
#include <cmath>

namespace g2t::view {

namespace {

constexpr f64 kMegabyte = 1024.0 * 1024.0;

// Nearest rank: the smallest value with at least `p` of the values at or
// under it.
[[nodiscard]] f64 percentile(std::span<const f32> sorted, f64 p) noexcept {
    if (sorted.empty()) {
        return 0.0;
    }
    const auto  rank  = static_cast<usize>(std::ceil(p * static_cast<f64>(sorted.size())));
    const usize index = std::clamp<usize>(rank, 1, sorted.size()) - 1;
    return sorted[index];
}

[[nodiscard]] f64 megabytes(u64 bytes) noexcept {
    return static_cast<f64>(bytes) / kMegabyte;
}

} // namespace

PerfRecording::PerfRecording(PerfBudget budget)
    : budget_(budget), frames_(kCapacity), scratch_(kCapacity) {
}

void PerfRecording::start() noexcept {
    size_      = 0;
    skipped_   = 0;
    full_      = false;
    recording_ = true;
}

void PerfRecording::add(FrameSample frame, bool skip) noexcept {
    if (!recording_) {
        return;
    }
    if (skip || frame.interval_ms > kGap) {
        ++skipped_;
        return;
    }
    if (size_ == frames_.size()) {
        full_ = true;
        return;
    }
    frames_[size_++] = frame;
}

FrameTimes PerfRecording::times_of(Subset subset) noexcept {
    FrameTimes times;
    usize      count = 0;
    f64        sum   = 0.0;
    for (usize i = 0; i < size_; ++i) {
        const FrameSample& frame = frames_[i];
        const bool in = subset == Subset::All || (subset == Subset::Moving && frame.moving) ||
                        (subset == Subset::Steady && !frame.moving) ||
                        (subset == Subset::Touching && frame.touching);
        if (!in) {
            continue;
        }
        scratch_[count++] = frame.interval_ms;
        sum += frame.interval_ms;
        if (frame.interval_ms > budget_.slow_ms) {
            ++times.slow;
        }
    }
    if (count == 0) {
        return times;
    }
    const std::span<f32> values = std::span(scratch_).first(count);
    std::ranges::sort(values);
    times.frames     = static_cast<u32>(count);
    times.fps        = sum > 0.0 ? static_cast<f64>(count) * 1000.0 / sum : 0.0;
    times.p50_ms     = percentile(values, 0.50);
    times.p95_ms     = percentile(values, 0.95);
    times.p99_ms     = percentile(values, 0.99);
    times.worst_ms   = values.back();
    times.slow_share = static_cast<f64>(times.slow) / static_cast<f64>(count);
    return times;
}

PerfReport PerfRecording::finish() noexcept {
    recording_ = false;
    PerfReport report;
    report.skipped  = skipped_;
    report.full     = full_;
    report.all      = times_of(Subset::All);
    report.moving   = times_of(Subset::Moving);
    report.steady   = times_of(Subset::Steady);
    report.touching = times_of(Subset::Touching);

    // The worst frames, the longest first, and the recording's length.
    Seconds at = 0.0;
    for (usize i = 0; i < size_; ++i) {
        const FrameSample& frame = frames_[i];
        at += frame.interval_ms / 1000.0;
        scratch_[i] = frame.work_ms;
        const WorstFrame candidate{
            .at          = at,
            .interval_ms = frame.interval_ms,
            .work_ms     = frame.work_ms,
            .moving      = frame.moving,
        };
        usize slot = report.worst_count;
        while (slot > 0 && report.worst.at(slot - 1).interval_ms < candidate.interval_ms) {
            --slot;
        }
        if (slot < report.worst.size()) {
            const usize last = std::min(report.worst_count, report.worst.size() - 1);
            for (usize j = last; j > slot; --j) {
                report.worst.at(j) = report.worst.at(j - 1);
            }
            report.worst.at(slot) = candidate;
            report.worst_count    = std::min(report.worst_count + 1, report.worst.size());
        }
    }
    report.duration = at;

    const std::span<f32> work = std::span(scratch_).first(size_);
    std::ranges::sort(work);
    report.work_p50_ms   = percentile(work, 0.50);
    report.work_p95_ms   = percentile(work, 0.95);
    report.work_worst_ms = work.empty() ? 0.0 : work.back();
    return report;
}

BudgetCheck check_budget(const PerfReport& report, const PerfContext& context,
                         const PerfBudget& budget) noexcept {
    return {
        .fps         = report.all.fps >= budget.fps,
        .slow        = report.all.slow_share <= budget.slow_share,
        .title       = !context.title || *context.title <= budget.title,
        .long_enough = report.duration >= budget.game,
    };
}

PerfLines format_report(const PerfReport& report, const PerfContext& context,
                        const PerfBudget& budget) noexcept {
    PerfLines  out;
    const auto add     = [&out](const TextLine& line) { out.lines.at(out.count++) = line; };
    const f64  slow_ms = budget.slow_ms;

    add(text_line("game {:.0f}s  {} {}", report.duration, context.backend, context.quality));
    add(text_line("fps {:.1f}  >{:.0f}ms {:.1f}% ({})", report.all.fps, slow_ms,
                  report.all.slow_share * 100.0, report.all.slow));
    add(text_line("p50 {:.1f} p95 {:.1f} p99 {:.1f}", report.all.p50_ms, report.all.p95_ms,
                  report.all.p99_ms));
    if (report.worst_count > 0) {
        add(text_line("worst {:.1f} ms at {:.1f} s", report.worst.at(0).interval_ms,
                      report.worst.at(0).at));
    } else {
        add(text_line("worst -"));
    }
    add(text_line("cpu p50 {:.1f} p95 {:.1f} max {:.1f}", report.work_p50_ms, report.work_p95_ms,
                  report.work_worst_ms));
    const auto subset = [&](std::string_view name, const FrameTimes& times) {
        if (times.frames == 0) {
            add(text_line("{} -", name));
        } else {
            add(text_line("{} {:.1f} fps >{:.0f}ms {:.1f}%", name, times.fps, slow_ms,
                          times.slow_share * 100.0));
        }
    };
    subset("moves", report.moving);
    subset("still", report.steady);
    subset("touch", report.touching);
    const char* const peak = context.memory_peak ? " peak" : "";
    if (context.memory_reserved > 0 && context.memory_script > 0) {
        add(text_line("mem {:.0f}/{:.0f} MB  js {:.0f} MB", megabytes(context.memory_used),
                      megabytes(context.memory_reserved), megabytes(context.memory_script)));
    } else if (context.memory_reserved > 0) {
        add(text_line("mem {:.0f}/{:.0f} MB", megabytes(context.memory_used),
                      megabytes(context.memory_reserved)));
    } else {
        add(text_line("mem{} {:.0f} MB", peak, megabytes(context.memory_used)));
    }
    if (context.title) {
        add(text_line("title {:.1f} s", *context.title));
    } else {
        add(text_line("title -"));
    }
    const BudgetCheck check = check_budget(report, context, budget);
    add(text_line("budget {}{}{}{}{}", check.met() ? "ok" : "over:", check.fps ? "" : " fps",
                  check.slow ? "" : " slow", check.title ? "" : " title",
                  check.long_enough ? "" : " (short)"));
    return out;
}

void log_report(const PerfReport& report, const PerfContext& context,
                const PerfBudget& budget) noexcept {
    const PerfLines lines = format_report(report, context, budget);
    log::info("perf: report of the game ({} frames, {} left out{})", report.all.frames,
              report.skipped, report.full ? ", recording full" : "");
    for (const TextLine& line : lines.view()) {
        log::info("perf:   {}", line.view());
    }
    for (usize i = 0; i < report.worst_count; ++i) {
        const WorstFrame& frame = report.worst.at(i);
        log::info("perf:   worst #{}: {:.1f} ms at {:.1f} s, cpu {:.1f} ms{}", i + 1,
                  frame.interval_ms, frame.at, frame.work_ms, frame.moving ? ", moving" : "");
    }
}

} // namespace g2t::view
