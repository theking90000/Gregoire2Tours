#include <g2t/audio/output.hpp>
#include <g2t/core/random.hpp>

#include <doctest/doctest.h>

#include <algorithm>
#include <span>
#include <vector>

using namespace g2t;
using namespace g2t::audio;

namespace {

constexpr u32 kNativeBuffer  = 512;
constexpr u32 kBrowserBuffer = 1024;

// The device and the game, played on one timeline: the device reads a whole
// buffer every buffer's duration (sokol_audio: all of it, or silence when
// the queue has less), the game pumps at the end of each display frame.
struct Run {
    u32     underruns = 0; // device reads that found too little
    u32     reads     = 0;
    u32     deepest   = 0; // most frames queued right after a pump
    Seconds latency   = 0; // the same, in seconds
};

Run play(u32 buffer, std::span<const Seconds> frames, Seconds phase = 0.0) {
    const OutputConfig config;
    QueueFill          fill{config, kSampleRate, buffer};
    const Seconds      period   = static_cast<Seconds>(buffer) / kSampleRate;
    const u32          capacity = config.packet_frames * config.packets;
    Run                run;
    u32                queued    = 0;
    Seconds            now       = 0.0;
    Seconds            next_read = phase;
    bool               pumped    = false;
    for (const Seconds frame : frames) {
        now += frame;
        while (next_read <= now) {
            next_read += period;
            ++run.reads;
            if (queued >= buffer) {
                queued -= buffer;
            } else if (pumped) { // reads before the first pump find nothing
                ++run.underruns;
            }
        }
        queued += fill.frames_to_add(queued, capacity - queued, frame);
        pumped      = true;
        run.deepest = std::max(run.deepest, queued);
    }
    run.latency = static_cast<Seconds>(run.deepest) / kSampleRate;
    return run;
}

// `count` frames of `frame` seconds, give or take `jitter` (seeded).
std::vector<Seconds> frames_of(Seconds frame, usize count, Seconds jitter = 0.0, u64 seed = 7) {
    Random               random{seed};
    std::vector<Seconds> frames(count, frame);
    for (Seconds& f : frames) {
        f += jitter * ((2.0 * random.unit()) - 1.0);
    }
    return frames;
}

} // namespace

TEST_CASE("queue fill: the latency kept at 60 and 120 fps (C17 decision 18)") {
    const OutputConfig config;
    const QueueFill    native{config, kSampleRate, kNativeBuffer};
    const QueueFill    browser{config, kSampleRate, kBrowserBuffer};
    // One device read, then 1.5 frames (at least 15 ms), in whole packets.
    CHECK(native.target_at(1.0 / 60.0) == 1664);   // 37.7 ms
    CHECK(native.target_at(1.0 / 120.0) == 1280);  // 29.0 ms
    CHECK(browser.target_at(1.0 / 60.0) == 2176);  // 49.3 ms
    CHECK(browser.target_at(1.0 / 120.0) == 1792); // 40.6 ms
    // Never past the queue.
    CHECK(native.target_at(10.0) == config.packet_frames * config.packets);
}

TEST_CASE("queue fill: steady frames, with jitter, never starve the device") {
    for (const u32 buffer : {kNativeBuffer, kBrowserBuffer}) {
        for (const Seconds frame : {1.0 / 120.0, 1.0 / 60.0, 1.0 / 30.0}) {
            for (const Seconds phase : {0.0, 0.003, 0.007}) {
                CAPTURE(buffer);
                CAPTURE(frame);
                CAPTURE(phase);
                const Run run = play(buffer, frames_of(frame, 2000, frame * 0.2), phase);
                CHECK(run.underruns == 0);
                CHECK(run.reads > 100);
            }
        }
    }
}

TEST_CASE("queue fill: one slow frame among fast ones is played through") {
    for (const u32 buffer : {kNativeBuffer, kBrowserBuffer}) {
        for (const Seconds frame : {1.0 / 120.0, 1.0 / 60.0}) {
            for (const Seconds phase : {0.0, 0.004, 0.009}) {
                CAPTURE(buffer);
                CAPTURE(frame);
                CAPTURE(phase);
                // Steady, then one frame twice as long, steady again.
                std::vector<Seconds> frames = frames_of(frame, 600);
                frames[300]                 = 2.0 * frame;
                CHECK(play(buffer, frames, phase).underruns == 0);
            }
        }
    }
}

TEST_CASE("queue fill: after a hitch, the queue stays deeper, then comes back") {
    const OutputConfig config;
    QueueFill          fill{config, kSampleRate, kNativeBuffer};
    for (int i = 0; i < 120; ++i) {
        static_cast<void>(fill.frames_to_add(0, 8192, 1.0 / 60.0));
    }
    const u32 steady = fill.target();
    static_cast<void>(fill.frames_to_add(0, 8192, 0.05)); // a 50 ms frame
    CHECK(fill.target() > steady);
    CHECK(fill.held_frame_time() == doctest::Approx(0.05));
    // Half a second later: still deeper than steady.
    for (int i = 0; i < 30; ++i) {
        static_cast<void>(fill.frames_to_add(0, 8192, 1.0 / 60.0));
    }
    CHECK(fill.target() > steady);
    // Three seconds later: back.
    for (int i = 0; i < 150; ++i) {
        static_cast<void>(fill.frames_to_add(0, 8192, 1.0 / 60.0));
    }
    CHECK(fill.target() <= steady + config.packet_frames);
    // A frame far too long (a hidden tab) is bounded.
    static_cast<void>(fill.frames_to_add(0, 8192, 5.0));
    CHECK(fill.held_frame_time() == doctest::Approx(0.1));
}

TEST_CASE("queue fill: only what the queue lacks, in whole packets") {
    const OutputConfig config;
    QueueFill          fill{config, kSampleRate, kNativeBuffer};
    const u32          goal = fill.target_at(1.0 / 60.0);
    // Full enough: nothing.
    CHECK(fill.frames_to_add(goal, 8192 - goal, 1.0 / 60.0) == 0);
    // Some missing: exactly up to the target, a whole number of packets.
    const u32 add = fill.frames_to_add(300, 8192 - 300, 1.0 / 60.0);
    CHECK(add + 300 == fill.target());
    // Little room: what fits, in whole packets.
    CHECK(fill.frames_to_add(0, 200, 1.0 / 60.0) == 128);
}

TEST_CASE("output: held in the background, even before it opens (C30)") {
    Output output; // never opened: no device in the tests
    CHECK_FALSE(output.is_held());
    output.hold(true);
    CHECK(output.is_held());
    CHECK_FALSE(output.is_suspended()); // closed: nothing to suspend
    output.hold(false);
    CHECK_FALSE(output.is_held());
}
