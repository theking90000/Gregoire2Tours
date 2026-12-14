#pragma once

#include <g2t/audio/clip.hpp>
#include <g2t/core/types.hpp>

#include <optional>
#include <vector>

namespace g2t::audio {

class Mixer;

// The latency of the sound (C17 decision 18): what is queued ahead of the
// device, plus the device's own buffer. Every value here is a knob: smaller
// is quicker, larger survives slower frames.
struct OutputConfig {
    u32 sample_rate = kSampleRate; // asked for; the device may choose another
    // The device's own buffer, in frames (a multiple of packet_frames): 0
    // for 512 natively (11.6 ms) and 1024 in the browser (23 ms, a
    // ScriptProcessorNode on the page's thread, whose callbacks wait for the
    // frame in progress). Each device read takes this much at once from the
    // queue below.
    u32 buffer_frames = 0;
    // The queue between the game and the device (sokol_audio's packets).
    u32 packet_frames = 128;
    u32 packets       = 64;
    // How far ahead the queue is kept filled past one device read: at least
    // `min_lead`, and `frame_leads` display frames, so that the device is
    // still fed when the next frame comes late. The frame time used is the
    // slowest of the last moments, released over `lead_release` (QueueFill).
    Seconds min_lead     = 0.015;
    f64     frame_leads  = 1.5;
    Seconds lead_release = 1.0;
};

// How full Output keeps the device's queue (C17 decision 18), apart from
// the device so that it can be tested and measured: one device read plus a
// lead of max(min_lead, frame_leads × the frame time), in whole packets.
// The frame time it uses jumps up with a slow frame and comes back down
// over `lead_release`: after a hitch the queue stays deeper for a moment,
// in case another follows, then the latency returns.
//
// At 44.1 kHz natively (512-frame device buffer): 1 664 frames, 37.7 ms,
// at 60 fps; 1 280 frames, 29 ms, at 120 fps. In the browser (1024): 2 176
// frames, 49 ms, at 60 fps. A frame twice as long as the others never
// starves the device (tests/audio/output_tests.cpp).
class QueueFill {
public:
    // `rate`, `buffer_frames`: the device's, as opened.
    QueueFill(const OutputConfig& config, u32 rate, u32 buffer_frames) noexcept;

    // Frames to mix and queue now, `queued` frames waiting and `free` room
    // left, after a display frame of `frame_time`: whole packets, 0 when the
    // queue is deep enough.
    [[nodiscard]] u32 frames_to_add(u32 queued, u32 free, Seconds frame_time) noexcept;

    // Frames the queue is filled to, at the frame time held now.
    [[nodiscard]] u32 target() const noexcept;
    // ... and at a steady `frame_time`.
    [[nodiscard]] u32 target_at(Seconds frame_time) const noexcept;
    // The frame time the lead follows (the slowest of the last moments).
    [[nodiscard]] Seconds held_frame_time() const noexcept { return held_; }

private:
    u32     rate_;
    u32     buffer_frames_;
    u32     packet_frames_;
    u32     capacity_;
    Seconds min_lead_;
    f64     frame_leads_;
    Seconds release_;
    Seconds held_ = 0.0;
};

// The sound card, through sokol_audio in push mode (C17 decision 4): the
// mixer runs on the main thread, in pump(), and its frames go into a queue
// that the device's own thread (natively) or callback (in the browser)
// reads. The device's side only copies from that queue: it never waits on
// the game, and plays silence if the queue runs dry (a frame far too late).
//
// pump() keeps the queue filled ahead by a target that follows the frame
// time: low latency at 60 fps, still fed at 20. Mixed frames are the
// music's clock (Mixer::music_frame()): the music never skips, it is late
// at worst.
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

    // Opens the device; false (logged) if there is none.
    bool open(const OutputConfig& config = {});
    void close() noexcept;

    [[nodiscard]] bool is_open() const noexcept { return open_; }
    // The device's rate (give it to MixerConfig::output_rate); kSampleRate
    // when closed.
    [[nodiscard]] u32 sample_rate() const noexcept { return rate_; }
    // In the browser, before the first touch, or while held: the device
    // plays nothing and pump() mixes nothing, so the music's clock waits
    // too.
    [[nodiscard]] bool is_suspended() const noexcept;

    // The game in the background (C30, decision 13): nothing plays until
    // released. In the browser the page's audio context is suspended;
    // natively pump() stops feeding the device, which plays silence. May
    // be called before open().
    void               hold(bool held) noexcept;
    [[nodiscard]] bool is_held() const noexcept { return held_; }

    // Mixes what the queue lacks and hands it over. Once per frame, with
    // the time since the previous frame (measured, not averaged: a slow
    // frame must deepen the queue). Never blocks, never allocates.
    void pump(Mixer& mixer, Seconds frame_time) noexcept;

    // Pumps that found the queue empty: the device has probably played
    // silence since the previous one (an underrun).
    [[nodiscard]] u64 starved() const noexcept { return starved_; }
    // Frames queued at the last pump, before it added any.
    [[nodiscard]] u32 queued() const noexcept { return queued_; }
    // The device's buffer, in frames (what each of its reads takes).
    [[nodiscard]] u32 buffer_frames() const noexcept { return buffer_frames_; }

private:
    bool                     open_          = false;
    bool                     held_          = false;
    u32                      rate_          = kSampleRate;
    u32                      buffer_frames_ = 0;
    u32                      capacity_      = 0; // frames of the queue
    std::optional<QueueFill> fill_;
    std::vector<f32>         scratch_; // a whole queue of stereo frames
    u64                      pumps_   = 0;
    u64                      starved_ = 0;
    u32                      queued_  = 0;
};

} // namespace g2t::audio
