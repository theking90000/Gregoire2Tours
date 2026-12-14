#pragma once

#include <g2t/audio/clip.hpp>
#include <g2t/core/types.hpp>

#include <vector>

namespace g2t::audio {

class Mixer;

struct OutputConfig {
    u32 sample_rate = kSampleRate; // asked for; the device may choose another
    // The device's own buffer, in frames: 0 for 1024 natively, 2048 in the
    // browser (a ScriptProcessorNode on the page's thread: smaller ones
    // crackle on phones). Each device read takes this much at once from
    // the queue below.
    u32 buffer_frames = 0;
    // The queue between the game and the device (sokol_audio's packets).
    u32 packet_frames = 128;
    u32 packets       = 64;
    // How far ahead the queue is kept filled past one device read: at least
    // `min_lead`, and `frame_leads` display frames, so that a late frame
    // does not starve the device.
    Seconds min_lead    = 0.025;
    f64     frame_leads = 2.5;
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
    // In the browser, before the first touch (or while the tab is hidden):
    // the device plays nothing and pump() mixes nothing, so the music's
    // clock waits too.
    [[nodiscard]] bool is_suspended() const noexcept;

    // Mixes what the queue lacks and hands it over. Once per frame, with
    // the frame's duration. Never blocks, never allocates.
    void pump(Mixer& mixer, Seconds frame_time) noexcept;

    // Pumps that found the queue empty: the device has probably played
    // silence since the previous one (an underrun).
    [[nodiscard]] u64 starved() const noexcept { return starved_; }
    // Frames queued at the last pump, before it added any.
    [[nodiscard]] u32 queued() const noexcept { return queued_; }

private:
    bool             open_          = false;
    u32              rate_          = kSampleRate;
    u32              buffer_frames_ = 0;
    u32              packet_frames_ = 0;
    u32              capacity_      = 0; // frames of the queue
    Seconds          min_lead_      = 0.0;
    f64              frame_leads_   = 0.0;
    std::vector<f32> scratch_; // a whole queue of stereo frames
    u64              pumps_   = 0;
    u64              starved_ = 0;
    u32              queued_  = 0;
};

} // namespace g2t::audio
