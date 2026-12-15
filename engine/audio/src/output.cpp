#include <g2t/audio/live_mixer.hpp>
#include <g2t/audio/output.hpp>
#include <g2t/core/assert.hpp>
#include <g2t/core/log.hpp>
#include <g2t/platform/page.hpp>

#include <sokol_audio.h>
#include <sokol_log.h>

#include <algorithm>
#include <span>
#include <utility>

namespace g2t::audio {

namespace {

constexpr u32 kChannels = 2;
// The device buffers' defaults (OutputConfig::buffer_frames, C20 T6).
constexpr u32 kNativeBufferFrames  = 256;
constexpr u32 kBrowserBufferFrames = 1024;
// sokol_audio's packets: unused in callback mode, but the buffer must be a
// multiple of them.
constexpr u32 kPacketFrames = 128;

// sokol_audio is one device for the whole program, global itself: this only
// guards against opening it twice.
bool g_device_open = false; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

} // namespace

Output::~Output() {
    close();
}

bool Output::open(const OutputConfig& config) {
    G2T_ASSERT(!open_ && !g_device_open, "one audio output at a time");
    if (open_ || g_device_open) {
        return false;
    }
    buffer_frames_ = config.buffer_frames;
    if (buffer_frames_ == 0) {
        buffer_frames_ = platform::in_browser() ? kBrowserBufferFrames : kNativeBufferFrames;
    }
    G2T_ASSERT(buffer_frames_ % kPacketFrames == 0, "a buffer of whole packets");
    saudio_desc desc{};
    desc.sample_rate        = static_cast<int>(config.sample_rate);
    desc.num_channels       = static_cast<int>(kChannels);
    desc.buffer_frames      = static_cast<int>(buffer_frames_);
    desc.packet_frames      = static_cast<int>(kPacketFrames);
    desc.stream_userdata_cb = &Output::stream;
    desc.user_data          = this;
    desc.logger.func        = slog_func;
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
    platform::watch_browser_audio();
    platform::hold_browser_audio(is_held());
    log::info("sound: {} Hz, the mixer on the device's {}, blocks of {} frames ({:.1f} ms)", rate_,
              platform::in_browser() ? "audio callback" : "thread", buffer_frames_,
              1000.0 * buffer_frames_ / rate_);
    if (rate_ != kSampleRate) {
        log::info("sound: resampled from {} Hz", kSampleRate);
    }
    return true;
}

void Output::close() noexcept {
    if (!open_) {
        return;
    }
    // Stops the device's thread (sokol_audio joins it, or stops CoreAudio's
    // queue at once): the mixer is no longer called after this.
    saudio_shutdown();
    mixer_.store(nullptr, std::memory_order_relaxed);
    open_         = false;
    g_device_open = false;
    rate_         = kSampleRate;
}

void Output::connect(LiveMixer& mixer) noexcept {
    G2T_ASSERT(mixer_.load(std::memory_order_relaxed) == nullptr, "one mixer per output");
    G2T_ASSERT(!open_ || mixer.output_rate() == rate_, "a mixer at the output's rate");
    // Release: the mixer, built on this thread, is whole when the device's
    // thread sees it.
    mixer_.store(&mixer, std::memory_order_release);
}

const char* Output::mode() const noexcept {
    return platform::in_browser() ? "page" : "thread";
}

bool Output::is_suspended() const noexcept {
    return open_ && (is_held() || saudio_suspended());
}

void Output::hold(bool held) noexcept {
    if (held == is_held()) {
        return;
    }
    held_.store(held, std::memory_order_relaxed);
    if (open_) {
        platform::hold_browser_audio(held);
    }
}

// On the device's thread (natively) or in the page's audio callback.
void Output::stream(float* buffer, int frames, int channels, void* self) noexcept {
    auto&                output = *static_cast<Output*>(self);
    const std::span<f32> out(buffer, static_cast<usize>(frames) * static_cast<usize>(channels));
    output.blocks_.fetch_add(1, std::memory_order_relaxed);
    LiveMixer* mixer = output.mixer_.load(std::memory_order_acquire);
    if (mixer == nullptr || std::cmp_not_equal(channels, kChannels)) {
        std::ranges::fill(out, 0.0f);
        return;
    }
    if (output.held_.load(std::memory_order_relaxed)) {
        mixer->receive(); // the orders go on, time does not
        std::ranges::fill(out, 0.0f);
        return;
    }
    mixer->render(out);
}

} // namespace g2t::audio
