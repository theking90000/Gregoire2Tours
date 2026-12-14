#include <g2t/audio/mixer.hpp>
#include <g2t/audio/output.hpp>
#include <g2t/core/assert.hpp>
#include <g2t/core/log.hpp>
#include <g2t/platform/page.hpp>

#include <sokol_audio.h>
#include <sokol_log.h>

#include <algorithm>
#include <cmath>
#include <span>

namespace g2t::audio {

namespace {

constexpr u32 kChannels = 2;
// The device buffers' defaults (OutputConfig::buffer_frames): see
// C17 decision 18 for the latency they give.
constexpr u32 kNativeBufferFrames  = 512;
constexpr u32 kBrowserBufferFrames = 1024;

// The longest frame the queue's lead follows (a hidden tab's or a
// debugger's says nothing of the next ones).
constexpr Seconds kMaxFrameTime = 0.1;

// sokol_audio is one device for the whole program, global itself: this only
// guards against opening it twice.
bool g_device_open = false; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

} // namespace

Output::~Output() {
    close();
}

bool Output::open(const OutputConfig& config) {
    G2T_ASSERT(!open_ && !g_device_open, "one audio output at a time");
    G2T_ASSERT(config.packet_frames > 0 && config.packets > 1);
    if (open_ || g_device_open) {
        return false;
    }
    buffer_frames_ = config.buffer_frames;
    if (buffer_frames_ == 0) {
        buffer_frames_ = platform::in_browser() ? kBrowserBufferFrames : kNativeBufferFrames;
    }
    saudio_desc desc{};
    desc.sample_rate   = static_cast<int>(config.sample_rate);
    desc.num_channels  = static_cast<int>(kChannels);
    desc.buffer_frames = static_cast<int>(buffer_frames_);
    desc.packet_frames = static_cast<int>(config.packet_frames);
    desc.num_packets   = static_cast<int>(config.packets);
    desc.logger.func   = slog_func;
    saudio_setup(&desc);
    if (!saudio_isvalid() || saudio_channels() != static_cast<int>(kChannels) ||
        saudio_sample_rate() < 8'000) {
        log::warning("sound: no audio output ({}), the game runs silent",
                     saudio_isvalid() ? "unexpected format" : "no device");
        saudio_shutdown();
        return false;
    }
    g_device_open  = true;
    open_          = true;
    rate_          = static_cast<u32>(saudio_sample_rate());
    buffer_frames_ = static_cast<u32>(std::max(saudio_buffer_frames(), 1));
    capacity_      = config.packet_frames * config.packets;
    fill_.emplace(config, rate_, buffer_frames_);
    scratch_.assign(static_cast<usize>(capacity_) * kChannels, 0.0f);
    platform::watch_browser_audio();
    platform::hold_browser_audio(held_);
    log::info("sound: {} Hz, device buffer {} frames, queue filled to {} frames at 60 fps "
              "({:.1f} ms)",
              rate_, buffer_frames_, fill_->target_at(1.0 / 60.0),
              1000.0 * fill_->target_at(1.0 / 60.0) / rate_);
    if (rate_ != kSampleRate) {
        log::info("sound: resampled from {} Hz", kSampleRate);
    }
    return true;
}

void Output::close() noexcept {
    if (!open_) {
        return;
    }
    saudio_shutdown();
    open_         = false;
    g_device_open = false;
    rate_         = kSampleRate;
}

bool Output::is_suspended() const noexcept {
    return open_ && (held_ || saudio_suspended());
}

void Output::hold(bool held) noexcept {
    if (held == held_) {
        return;
    }
    held_ = held;
    if (open_) {
        platform::hold_browser_audio(held);
    }
}

void Output::pump(Mixer& mixer, Seconds frame_time) noexcept {
    if (!open_ || !fill_ || held_ || saudio_suspended()) {
        return;
    }
    G2T_ASSERT(mixer.output_rate() == rate_, "a mixer at the output's rate");
    const u32 free = static_cast<u32>(std::clamp(saudio_expect(), 0, static_cast<int>(capacity_)));
    queued_        = capacity_ - free;
    if (queued_ == 0 && pumps_ > 0) {
        ++starved_;
    }
    ++pumps_;
    const u32 frames = fill_->frames_to_add(queued_, free, frame_time);
    if (frames == 0) {
        return;
    }
    const std::span<f32> block(scratch_.data(), static_cast<usize>(frames) * kChannels);
    mixer.mix(block);
    saudio_push(block.data(), static_cast<int>(frames));
}

QueueFill::QueueFill(const OutputConfig& config, u32 rate, u32 buffer_frames) noexcept
    : rate_{rate}, buffer_frames_{buffer_frames},
      packet_frames_{std::max(config.packet_frames, 1u)},
      capacity_{config.packet_frames * config.packets}, min_lead_{config.min_lead},
      frame_leads_{config.frame_leads}, release_{config.lead_release} {
}

u32 QueueFill::target_at(Seconds frame_time) const noexcept {
    const Seconds lead  = std::max(min_lead_, frame_leads_ * frame_time);
    const u32     ahead = static_cast<u32>(std::ceil(lead * static_cast<f64>(rate_)));
    // Whole packets: the queue hands over nothing smaller.
    const u32 frames =
        (buffer_frames_ + ahead + packet_frames_ - 1) / packet_frames_ * packet_frames_;
    return std::min(capacity_, frames);
}

u32 QueueFill::target() const noexcept {
    return target_at(held_);
}

u32 QueueFill::frames_to_add(u32 queued, u32 free, Seconds frame_time) noexcept {
    // A frame far too long (a hidden tab, a debugger) says nothing of the
    // next ones: bounded.
    const Seconds now = std::clamp(frame_time, 0.0, kMaxFrameTime);
    // Up at once with a slow frame; back down as time passes.
    held_ = now >= held_ ? now
                         : held_ + ((now - held_) * std::min(1.0, now / std::max(release_, 1e-3)));
    const u32 goal = target();
    if (goal <= queued) {
        return 0;
    }
    return std::min(free / packet_frames_ * packet_frames_, goal - queued);
}

} // namespace g2t::audio
