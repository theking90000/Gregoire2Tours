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

constexpr u32 kChannels            = 2;
constexpr u32 kNativeBufferFrames  = 1024;
constexpr u32 kBrowserBufferFrames = 2048;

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
    packet_frames_ = config.packet_frames;
    capacity_      = config.packet_frames * config.packets;
    min_lead_      = config.min_lead;
    frame_leads_   = config.frame_leads;
    scratch_.assign(static_cast<usize>(capacity_) * kChannels, 0.0f);
    platform::suspend_audio_when_hidden();
    log::info("sound: {} Hz, device buffer {} frames, queue {} frames", rate_, buffer_frames_,
              capacity_);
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
    return open_ && saudio_suspended();
}

void Output::pump(Mixer& mixer, Seconds frame_time) noexcept {
    if (!open_ || saudio_suspended()) {
        return;
    }
    G2T_ASSERT(mixer.output_rate() == rate_, "a mixer at the output's rate");
    const u32 free = static_cast<u32>(std::clamp(saudio_expect(), 0, static_cast<int>(capacity_)));
    queued_        = capacity_ - free;
    if (queued_ == 0 && pumps_ > 0) {
        ++starved_;
    }
    ++pumps_;
    // One device read, plus what covers the next frames.
    const f64 ahead  = std::max(min_lead_, frame_leads_ * std::clamp(frame_time, 0.0, 0.25));
    const u32 target = std::min(
        capacity_, buffer_frames_ + static_cast<u32>(std::ceil(ahead * static_cast<f64>(rate_))));
    if (target <= queued_) {
        return;
    }
    // Whole packets: the queue hands over nothing smaller.
    u32 frames = target - queued_;
    frames     = std::min(free, (frames + packet_frames_ - 1) / packet_frames_ * packet_frames_);
    if (frames == 0) {
        return;
    }
    const std::span<f32> block(scratch_.data(), static_cast<usize>(frames) * kChannels);
    mixer.mix(block);
    saudio_push(block.data(), static_cast<int>(frames));
}

} // namespace g2t::audio
