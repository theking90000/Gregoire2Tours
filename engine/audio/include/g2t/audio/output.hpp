#pragma once

#include <g2t/audio/clip.hpp>
#include <g2t/core/types.hpp>

#include <atomic>

namespace g2t::audio {

class LiveMixer;

// The device's side of the sound (C20 T6). Every value here is a knob:
// smaller is quicker, larger survives a slower device thread.
struct OutputConfig {
    u32 sample_rate = kSampleRate; // asked for; the device may choose another
    // The device's buffer, in frames: what each callback mixes at once (a
    // multiple of 128). 0 for 256 natively (5.8 ms at 44.1 kHz: CoreAudio
    // keeps two in flight, so an order is heard one to two of them later)
    // and 1024 in the browser (23 ms: a ScriptProcessorNode, called on the
    // page's thread between frames, keeps two too).
    u32 buffer_frames = 0;
    // In the browser, the mixer in an AudioWorklet (C20 T6, decision 5: a
    // trial, `?audio=worklet`): a copy of it on the browser's audio thread,
    // in blocks of 128 frames, fed by messages. Falls back to the page's
    // callback where there is no AudioWorklet. Ignored natively.
    bool worklet = false;
};

// The sound card, through sokol_audio in callback mode (C20 T6, decision
// 4): the device's own thread (natively) or the page's audio callback (in
// the browser) asks for a block, and the LiveMixer connected to it applies
// the game's orders and mixes that block, there and then. The game never
// feeds the device: a slow frame delays nothing but its own orders.
//
// Without a sound card, or when the browser refuses, open() returns false
// and every call does nothing: the game runs silent. Only one Output may be
// open at a time (sokol_audio is a single device).
class Output {
public:
    Output()                         = default;
    Output(const Output&)            = delete;
    Output& operator=(const Output&) = delete;
    Output(Output&&)                 = delete;
    Output& operator=(Output&&)      = delete;
    ~Output();

    // Opens the device; false (logged) if there is none. It plays silence
    // until connect().
    bool open(const OutputConfig& config = {});
    // Stops the device: once this returns, its thread no longer calls the
    // mixer.
    void close() noexcept;

    // The mixer the device renders, once open (once). It must outlive the
    // open device: close() first, then destroy the mixer.
    void connect(LiveMixer& mixer) noexcept;

    [[nodiscard]] bool is_open() const noexcept { return open_; }
    // The device's rate (give it to MixerConfig::output_rate); kSampleRate
    // when closed.
    [[nodiscard]] u32 sample_rate() const noexcept { return rate_; }
    // In the browser, before the first touch, or while held: the device
    // plays nothing and nothing is mixed, so the music's clock waits too.
    [[nodiscard]] bool is_suspended() const noexcept;

    // The game in the background (C30, decision 13): nothing plays until
    // released. In the browser the page's audio context is suspended;
    // natively the device's callback mixes nothing (the orders still go
    // through, the music's clock waits) and plays silence. May be called
    // before open().
    void               hold(bool held) noexcept;
    [[nodiscard]] bool is_held() const noexcept { return held_.load(std::memory_order_relaxed); }

    // The device's buffer, in frames (what each of its callbacks mixes).
    [[nodiscard]] u32 buffer_frames() const noexcept { return buffer_frames_; }
    // A block's duration: an order mixed into it is heard at most one more
    // block later (the device plays the previous one meanwhile).
    [[nodiscard]] Seconds block_time() const noexcept {
        return static_cast<Seconds>(worklet_ ? kWorkletFrames : buffer_frames_) / rate_;
    }
    // Where the mixer runs, for the ?perf line: "thread" (the device's own,
    // natively), "page" (the browser's ScriptProcessorNode, on the page's
    // thread), "worklet" (the browser's audio thread).
    [[nodiscard]] const char* mode() const noexcept;
    // Blocks the device has asked for since it opened.
    [[nodiscard]] u64 blocks() const noexcept { return blocks_.load(std::memory_order_relaxed); }

    // The worklet's quantum (the Web Audio API's render quantum).
    static constexpr u32 kWorkletFrames = 128;

private:
    static void stream(float* buffer, int frames, int channels, void* self) noexcept;

    bool                    open_          = false;
    bool                    worklet_       = false;
    u32                     rate_          = kSampleRate;
    u32                     buffer_frames_ = 0;
    std::atomic<bool>       held_{false};
    std::atomic<LiveMixer*> mixer_{nullptr};
    std::atomic<u64>        blocks_{0};
};

} // namespace g2t::audio
