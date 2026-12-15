#include <g2t/audio/live_mixer.hpp>
#include <g2t/audio/output.hpp>
#include <g2t/core/assert.hpp>
#include <g2t/core/log.hpp>
#include <g2t/platform/audio_worklet.hpp>
#include <g2t/platform/page.hpp>

#include "steady_seconds.hpp"
#include <sokol_audio.h>
#include <sokol_log.h>

#include <algorithm>
#include <array>
#include <span>
#include <utility>

namespace g2t::audio {

namespace {

constexpr u32 kChannels = 2;
// The device buffers' defaults (OutputConfig::buffer_frames, C20 T6).
constexpr u32 kNativeBufferFrames  = 1024;
constexpr u32 kBrowserBufferFrames = 1024;
// sokol_audio's packets: unused in callback mode, but the buffer must be a
// multiple of them.
constexpr u32 kPacketFrames = 128;

// sokol_audio is one device for the whole program, global itself: this only
// guards against opening it twice.
bool g_device_open = false; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

// The LiveMixer's remote, the browser's AudioWorklet (C20 T6): its orders
// and clips posted as bytes, its voices' ends and wait read back.
constexpr RemoteMixer kWorklet{
    .send =
        [](void* /*user*/, std::span<const Order> orders) noexcept {
            // The batch's stamp (last): the time of its first order, on the
            // same steady clock as LiveMixer's.
            f64 age_ms = 0.0;
            if (!orders.empty() && orders.back().kind == Order::Kind::Stamp) {
                age_ms = std::max(0.0, 1000.0 * (steady_seconds() - orders.back().time));
            }
            platform::post_audio_worklet_orders(std::as_bytes(orders),
                                                static_cast<u32>(orders.size()), age_ms);
            return true; // the page keeps it until the worklet is up
        },
    .clip =
        [](void* /*user*/, SoundId sound, const Clip& clip) noexcept {
            platform::post_audio_worklet_clip(sound.index, clip.channels, clip.frames,
                                              clip.samples);
        },
    .ended =
        [](void* /*user*/, std::span<VoiceId> out) noexcept {
            std::array<u32, kVoiceHandles> words{};
            const usize                    count = platform::take_audio_worklet_ended(
                std::span(words).first(std::min(out.size(), words.size())));
            for (usize i = 0; i < count; ++i) {
                out[i] = {static_cast<u16>(words[i] & 0xFFFFu), static_cast<u16>(words[i] >> 16u)};
            }
            return count;
        },
    .wait =
        [](void* /*user*/) noexcept {
            const platform::AudioWorkletWait wait = platform::take_audio_worklet_wait();
            return OrderWait{.last = wait.last_ms, .worst = wait.worst_ms, .count = wait.count};
        },
};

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
    if (config.worklet && platform::in_browser()) {
        worklet_ = platform::start_audio_worklet();
        if (!worklet_) {
            log::warning("sound: no AudioWorklet here, the mixer stays in the page's callback");
        }
    }
    const char* where = "device's thread";
    if (worklet_) {
        where = "browser's audio thread (AudioWorklet, a trial)";
    } else if (platform::in_browser()) {
        where = "page's audio callback";
    }
    log::info("sound: {} Hz, the mixer on the {}, blocks of {} frames ({:.1f} ms)", rate_, where,
              worklet_ ? kWorkletFrames : buffer_frames_, 1000.0 * block_time());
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
    worklet_      = false;
    g_device_open = false;
    rate_         = kSampleRate;
}

void Output::connect(LiveMixer& mixer) noexcept {
    G2T_ASSERT(mixer_.load(std::memory_order_relaxed) == nullptr, "one mixer per output");
    G2T_ASSERT(!open_ || mixer.output_rate() == rate_, "a mixer at the output's rate");
    if (worklet_) {
        mixer.use_remote(kWorklet); // mixed over there from now on
    }
    // Release: the mixer, built on this thread, is whole when the device's
    // thread sees it.
    mixer_.store(&mixer, std::memory_order_release);
}

const char* Output::mode() const noexcept {
    if (worklet_) {
        return "worklet";
    }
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

Output::Timing Output::take_timing() noexcept {
    return {
        .blocks    = blocks_.load(std::memory_order_relaxed),
        .late      = late_.load(std::memory_order_relaxed),
        .gap_ms    = worst_gap_ms_.exchange(0.0f, std::memory_order_relaxed),
        .render_ms = worst_render_ms_.exchange(0.0f, std::memory_order_relaxed),
    };
}

namespace {

void keep_worst(std::atomic<f32>& worst, f32 value) noexcept {
    if (value > worst.load(std::memory_order_relaxed)) {
        worst.store(value, std::memory_order_relaxed);
    }
}

} // namespace

// On the device's thread (natively) or in the page's audio callback.
void Output::stream(float* buffer, int frames, int channels, void* self) noexcept {
    auto&           output = *static_cast<Output*>(self);
    const std::span out{buffer, static_cast<usize>(frames) * static_cast<usize>(channels)};
    // Acquire: what open() wrote on the game's thread (rate_) before
    // connect() published the mixer is seen here. The device starts calling
    // before open() returns: until a mixer is connected, silence, unmeasured.
    LiveMixer* mixer = output.mixer_.load(std::memory_order_acquire);
    if (mixer == nullptr) {
        std::ranges::fill(out, 0.0f);
        return;
    }
    const f64 start = steady_seconds();
    if (output.last_start_ > 0.0) {
        const f64 gap   = start - output.last_start_;
        const f64 block = static_cast<f64>(frames) / output.rate_;
        if (gap > 1.5 * block) {
            output.late_.fetch_add(1, std::memory_order_relaxed);
        }
        keep_worst(output.worst_gap_ms_, static_cast<f32>(1000.0 * gap));
    }
    output.last_start_ = start;
    output.blocks_.fetch_add(1, std::memory_order_relaxed);
    output.fill(*mixer, out, channels);
    keep_worst(output.worst_render_ms_, static_cast<f32>(1000.0 * (steady_seconds() - start)));
}

void Output::fill(LiveMixer& mixer, std::span<f32> out, int channels) noexcept {
    // Mixed in the worklet: this callback, if the browser still calls it,
    // only plays silence.
    if (mixer.is_remote() || std::cmp_not_equal(channels, kChannels)) {
        std::ranges::fill(out, 0.0f);
        return;
    }
    if (held_.load(std::memory_order_relaxed)) {
        mixer.receive(); // the orders go on, time does not
        std::ranges::fill(out, 0.0f);
        return;
    }
    mixer.render(out);
}

} // namespace g2t::audio
