#include <g2t/audio/mixer.hpp>
#include <g2t/core/math/scalar.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <functional>
#include <numbers>
#include <span>
#include <vector>

using namespace g2t;
using namespace g2t::audio;

namespace {

// A clip whose sample is a function of its frame and channel.
Clip make_clip(u32 frames, u32 channels, const std::function<i16(u32, u32)>& sample) {
    Clip clip{.channels = channels, .frames = frames, .samples = {}};
    clip.samples.resize(static_cast<usize>(frames) * channels);
    for (u32 i = 0; i < frames; ++i) {
        for (u32 c = 0; c < channels; ++c) {
            clip.samples[static_cast<usize>(i) * channels + c] = sample(i, c);
        }
    }
    return clip;
}

// Mono, each sample its frame's number: the output says which frame was read.
Clip index_clip(u32 frames, u32 modulo = 25'000) {
    return make_clip(frames, 1, [=](u32 i, u32) { return static_cast<i16>(i % modulo); });
}

Clip dc_clip(f32 level, u32 frames) {
    return make_clip(frames, 1, [=](u32, u32) { return static_cast<i16>(level * 32768.0f); });
}

// Back from an output sample to the clip's integer sample.
i32 as_sample(f32 out) {
    return static_cast<i32>(std::lround(out * 32768.0f));
}

std::vector<f32> mix(Mixer& mixer, usize frames) {
    std::vector<f32> out(2 * frames);
    mixer.mix(out);
    return out;
}

// A music track heard at full level from the start: the controls' first
// block (a short smoothing even for a jump) is mixed and left out.
void play_track(Mixer& mixer, usize track, SoundId sound) {
    mixer.set_music_track(track, sound);
    mixer.set_music_control(track, 1.0f, 0.0);
}

} // namespace

TEST_CASE("mixer: music tracks read at n mod their length, across buffer ends") {
    for (const u32 length : {1000u, 300u, 64u, 65u}) {
        CAPTURE(length);
        Mixer mixer;
        mixer.set_clip({0}, index_clip(length));
        play_track(mixer, 0, {0});
        static_cast<void>(mix(mixer, kLawBlock));
        u64 n = kLawBlock;
        // Odd buffer sizes: loop ends land anywhere inside a buffer.
        for (const usize size : {37u, 129u, 1u, 250u, 513u, 64u, 999u, 7u}) {
            const auto out = mix(mixer, size);
            for (usize i = 0; i < size; ++i, ++n) {
                REQUIRE(as_sample(out[2 * i]) == static_cast<i32>(n % length));
                REQUIRE(out[2 * i + 1] == out[2 * i]);
            }
        }
        CHECK(mixer.music_frame() == n);
    }
}

TEST_CASE("mixer: two tracks of different lengths stay in phase turn after turn") {
    Mixer mixer;
    mixer.set_clip({0}, index_clip(3000));
    mixer.set_clip({1}, index_clip(1000));
    play_track(mixer, 0, {0});
    play_track(mixer, 1, {1});
    static_cast<void>(mix(mixer, kLawBlock));
    u64 n = kLawBlock;
    for (int buffer = 0; buffer < 100; ++buffer) { // ten turns of the long one
        const auto out = mix(mixer, 301);
        for (usize i = 0; i < 301; ++i, ++n) {
            REQUIRE(as_sample(out[2 * i]) == static_cast<i32>(n % 3000 + n % 1000));
        }
    }
}

TEST_CASE("mixer: the music's seams at 10, 20 and 30 s, and a second turn without drift") {
    // The real lengths (C17 decision 16): the race and its chase layer.
    Mixer mixer;
    mixer.set_clip({0}, index_clip(1'323'000, 20'000));
    mixer.set_clip({1}, index_clip(441'000, 20'000));
    play_track(mixer, 0, {0});
    static_cast<void>(mix(mixer, kLawBlock));
    u64        n              = kLawBlock;
    const auto expected_race  = [](u64 at) { return static_cast<i32>(at % 1'323'000 % 20'000); };
    const auto expected_chase = [](u64 at) { return static_cast<i32>(at % 441'000 % 20'000); };
    std::vector<f32> out(2 * usize{4096});
    u64              checked_seams = 0;
    while (n < 2 * 1'323'000 + 1000) {
        mixer.mix(out);
        for (usize i = 0; i < 4096; ++i, ++n) {
            const i32 race = as_sample(out[2 * i]);
            if (n % 441'000 < 2 || n % 441'000 > 440'998) {
                ++checked_seams; // right before and after each seam
            }
            REQUIRE(race == expected_race(n));
        }
    }
    CHECK(checked_seams >= 3 * 5); // 10, 20, 30, 40, 50 s
    CHECK(mixer.music_frame() == n);

    // The chase layer joins mid-turn: it starts where the clock is, in phase.
    play_track(mixer, 1, {1});
    static_cast<void>(mix(mixer, kLawBlock));
    n += kLawBlock;
    const auto both = mix(mixer, 1000);
    for (usize i = 0; i < 1000; ++i) {
        CHECK(as_sample(both[2 * i]) == expected_race(n + i) + expected_chase(n + i));
    }
}

TEST_CASE("mixer: the clock moves on while every track is silent, and only when mixing") {
    Mixer mixer;
    static_cast<void>(mix(mixer, 5000));
    CHECK(mixer.music_frame() == 5000);
    mixer.set_clip({0}, index_clip(1000));
    mixer.set_music_track(0, {0}); // on, but its control is 0: silent
    static_cast<void>(mix(mixer, 1234));
    CHECK(mixer.music_frame() == 6234);
    mixer.reset_music_clock();
    CHECK(mixer.music_frame() == 0);
}

TEST_CASE("mixer: music controls ramp in the audio domain, from where they are") {
    Mixer     mixer;
    const f64 second = 1.0;
    mixer.set_music_control(0, 1.0f, second);
    static_cast<void>(mix(mixer, 22'050));
    CHECK(mixer.music_control(0) == doctest::Approx(0.5f).epsilon(1e-4));
    // Asked again (every frame of the game would): not restarted.
    for (int i = 0; i < 30; ++i) {
        mixer.set_music_control(0, 1.0f, second);
        static_cast<void>(mix(mixer, 100));
    }
    CHECK(mixer.music_control(0) == doctest::Approx(0.5f + 3000.0f / 44'100.0f).epsilon(1e-4));
    // A quick change of mind: back down from this instant's value.
    const f32 now = mixer.music_control(0);
    mixer.set_music_control(0, 0.0f, 0.5);
    CHECK(mixer.music_control(0) == now);
    CHECK(mixer.music_control_target(0) == 0.0f);
    static_cast<void>(mix(mixer, 11'025));
    CHECK(mixer.music_control(0) == doctest::Approx(now * 0.5f).epsilon(1e-3));
    static_cast<void>(mix(mixer, 11'025));
    CHECK(mixer.music_control(0) == 0.0f);
    // Whatever the buffers' sizes: the same ramp mixed in other slices ends
    // at the same frame.
    Mixer other;
    other.set_music_control(0, 1.0f, 1.0);
    for (int i = 0; i < 441; ++i) {
        static_cast<void>(mix(other, 99));
    }
    CHECK(other.music_control(0) == doctest::Approx(43'659.0f / 44'100.0f).epsilon(1e-5));
}

TEST_CASE("mixer: the music law turns controls into track gains") {
    // The spec's law (C17 decision 16), as C17 T5 will give it.
    const MusicLaw law = [](std::span<const f32, kMusicControls> c,
                            std::span<f32, kMusicTracks>         gains) noexcept {
        const f32 race = std::sin(kPi * c[0] / 2.0f);
        gains[0]       = std::cos(kPi * c[0] / 2.0f);
        gains[1]       = race * (1.0f - 0.28f * c[1]);
        gains[2]       = race * c[1];
        gains[3]       = 0.0f;
    };
    Mixer mixer;
    mixer.set_music_law(law);
    static_cast<void>(mix(mixer, kLawBlock));
    CHECK(mixer.music_track_gain(0) == doctest::Approx(1.0f));
    CHECK(mixer.music_track_gain(1) == doctest::Approx(0.0f));
    mixer.set_music_control(0, 1.0f, 0.0);
    mixer.set_music_control(1, 1.0f, 0.0);
    static_cast<void>(mix(mixer, kLawBlock));
    CHECK(mixer.music_track_gain(0) == doctest::Approx(0.0f).epsilon(1e-6));
    CHECK(mixer.music_track_gain(1) == doctest::Approx(0.72f));
    CHECK(mixer.music_track_gain(2) == doctest::Approx(1.0f));
}

TEST_CASE("mixer: a voice plays its clip once, centred at unity, then frees itself") {
    Mixer mixer;
    mixer.set_clip({3}, dc_clip(0.25f, 100));
    const VoiceId voice = mixer.play({3});
    REQUIRE(voice.is_valid());
    CHECK(mixer.is_playing(voice));
    const auto out = mix(mixer, 200);
    CHECK(out[0] == doctest::Approx(0.25f));
    CHECK(out[1] == doctest::Approx(0.25f));
    CHECK(out[2 * usize{99}] == doctest::Approx(0.25f));
    CHECK(out[2 * usize{100}] == 0.0f);
    CHECK_FALSE(mixer.is_playing(voice));
    CHECK(mixer.playing_count() == 0);
    // A stale id does nothing, even once its voice is reused.
    const VoiceId again = mixer.play({3});
    CHECK(again.index == voice.index);
    CHECK(again.generation != voice.generation);
    mixer.stop(voice);
    CHECK(mixer.is_playing(again));
    // No clip, no voice.
    CHECK_FALSE(mixer.play({4}).is_valid());
}

TEST_CASE("mixer: constant-power pan, moved across a block without a jump") {
    Mixer mixer;
    mixer.set_clip({0}, dc_clip(0.25f, 10'000));
    const VoiceId voice = mixer.play({0}, {.pan = -1.0f});
    auto          out   = mix(mixer, kLawBlock);
    CHECK(out[0] == doctest::Approx(0.25f * std::numbers::sqrt2_v<f32>));
    CHECK(out[1] == doctest::Approx(0.0f).epsilon(1e-6));
    mixer.set_pan(voice, 0.0f);
    out = mix(mixer, kLawBlock);
    CHECK(out[0] == doctest::Approx(0.25f * std::numbers::sqrt2_v<f32>)); // from where it was
    for (usize i = 1; i < kLawBlock; ++i) {
        CHECK(std::abs(out[2 * i] - out[2 * (i - 1)]) < 0.01f);
    }
    out = mix(mixer, 1);
    CHECK(out[0] == doctest::Approx(0.25f));
    CHECK(out[1] == doctest::Approx(0.25f));
    const f32 power = out[0] * out[0] + out[1] * out[1];
    CHECK(power == doctest::Approx(2.0f * 0.25f * 0.25f));
}

TEST_CASE("mixer: stop, volume and pause fade instead of clicking") {
    Mixer      mixer;
    const auto declick = static_cast<usize>(std::lround(kDeclick * kSampleRate));
    mixer.set_clip({0}, dc_clip(0.5f, 50'000));
    const VoiceId voice = mixer.play({0});
    static_cast<void>(mix(mixer, 100));
    mixer.stop(voice);
    auto out = mix(mixer, declick + 10);
    CHECK(out[0] == doctest::Approx(0.5f));
    CHECK(out[2 * (declick / 2)] == doctest::Approx(0.25f).epsilon(0.02));
    CHECK(out[2 * (declick + 5)] == 0.0f);
    for (usize i = 1; i < declick; ++i) {
        CHECK(out[2 * (i - 1)] - out[2 * i] < 0.01f); // a slope, not a step
    }
    CHECK_FALSE(mixer.is_playing(voice));

    const VoiceId other = mixer.play({0});
    mixer.set_volume(other, 0.0f);
    out = mix(mixer, declick + 1);
    CHECK(out[0] == doctest::Approx(0.5f));
    CHECK(out[2 * declick] == 0.0f);
    CHECK(mixer.is_playing(other)); // silent, still there
}

TEST_CASE("mixer: pause holds every track and voice together, resume goes on from there") {
    Mixer mixer;
    mixer.set_clip({0}, index_clip(1000));
    mixer.set_clip({1}, dc_clip(0.25f, 100'000));
    play_track(mixer, 0, {0});
    static_cast<void>(mix(mixer, kLawBlock));
    const VoiceId voice = mixer.play({1});
    static_cast<void>(mix(mixer, 136)); // n = 200
    mixer.set_paused(true);
    static_cast<void>(mix(mixer, 1000)); // fades out, then holds
    CHECK(mixer.is_held());
    const u64 held_at = mixer.music_frame();
    CHECK(held_at < 200 + 2 * kLawBlock + 256);
    auto out = mix(mixer, 5000);
    CHECK(std::ranges::all_of(out, [](f32 x) { return x == 0.0f; }));
    CHECK(mixer.music_frame() == held_at);
    CHECK(mixer.is_playing(voice));

    mixer.set_paused(false);
    out = mix(mixer, 1000);
    CHECK_FALSE(mixer.is_held());
    CHECK(mixer.music_frame() == held_at + 1000);
    CHECK(std::abs(out[0]) < 0.01f); // fades back in
    const f32 last = out[2 * usize{999}];
    CHECK(as_sample(last - 0.25f) == static_cast<i32>((held_at + 999) % 1000));
}

TEST_CASE("mixer: the buses have their own gains; muting one leaves the other") {
    Mixer mixer;
    mixer.set_clip({0}, dc_clip(0.25f, 100'000));
    mixer.set_clip({1}, dc_clip(0.125f, 100'000));
    static_cast<void>(mixer.play({0}));
    static_cast<void>(mixer.play({1}, {.bus = Bus::Music}));
    auto out = mix(mixer, 10);
    CHECK(out[0] == doctest::Approx(0.375f));
    mixer.set_bus_gain(Bus::Effects, 0.0f);
    static_cast<void>(mix(mixer, 1000));
    CHECK(mixer.bus_gain(Bus::Effects) == 0.0f);
    out = mix(mixer, 10);
    CHECK(out[0] == doctest::Approx(0.125f));
    mixer.set_bus_gain(Bus::Effects, 1.0f);
    mixer.set_bus_gain(Bus::Music, 0.0f);
    static_cast<void>(mix(mixer, 1000));
    out = mix(mixer, 10);
    CHECK(out[0] == doctest::Approx(0.25f));
}

TEST_CASE("mixer: a full pool takes the quietest, oldest voice of the lowest priority") {
    Mixer mixer({.voices = 3});
    mixer.set_clip({0}, dc_clip(0.1f, 100'000));
    const VoiceId loud  = mixer.play({0}, {.volume = 1.0f});
    const VoiceId quiet = mixer.play({0}, {.volume = 0.2f});
    const VoiceId old   = mixer.play({0}, {.volume = 1.0f});
    static_cast<void>(mix(mixer, 10));
    const VoiceId fresh = mixer.play({0});
    REQUIRE(fresh.is_valid());
    CHECK(fresh.index == quiet.index);
    CHECK_FALSE(mixer.is_playing(quiet));
    CHECK(mixer.is_playing(loud));
    CHECK(mixer.is_playing(old));
    CHECK(mixer.stats().stolen == 1);
    // Equal level: the oldest goes.
    const VoiceId next = mixer.play({0});
    CHECK(next.index == loud.index);

    // The taken voices fade out on the side: no step in the output.
    Mixer      steal({.voices = 1});
    const auto declick = static_cast<usize>(std::lround(kDeclick * kSampleRate));
    steal.set_clip({0}, dc_clip(0.5f, 100'000));
    static_cast<void>(steal.play({0}));
    static_cast<void>(mix(steal, 10));
    static_cast<void>(steal.play({0}, {.volume = 0.0f}));
    const auto out = mix(steal, declick + 10);
    CHECK(out[0] == doctest::Approx(0.5f));
    CHECK(out[2 * (declick + 5)] == 0.0f);
    for (usize i = 1; i < declick; ++i) {
        CHECK(out[2 * (i - 1)] - out[2 * i] < 0.01f);
    }
}

TEST_CASE("mixer: a higher priority is never taken: the new sound is refused") {
    Mixer mixer({.voices = 2});
    mixer.set_clip({0}, dc_clip(0.1f, 100'000));
    const VoiceId engine = mixer.play({0}, {.loop = true, .priority = 5});
    const VoiceId music  = mixer.play({0}, {.priority = 5});
    CHECK_FALSE(mixer.play({0}, {.priority = 1}).is_valid());
    CHECK(mixer.stats().refused == 1);
    CHECK(mixer.is_playing(engine));
    CHECK(mixer.is_playing(music));
    CHECK(mixer.play({0}, {.priority = 5}).is_valid()); // equal: may take
}

TEST_CASE("mixer: loops and pitch") {
    Mixer mixer;
    mixer.set_clip({0}, index_clip(100));
    const VoiceId loop = mixer.play({0}, {.loop = true});
    auto          out  = mix(mixer, 250);
    for (usize i = 0; i < 250; ++i) {
        REQUIRE(as_sample(out[2 * i]) == static_cast<i32>(i % 100));
    }
    mixer.stop(loop, 0.0);
    // An octave up reads every other frame; ends twice as soon.
    const VoiceId up = mixer.play({0}, {.pitch = 2.0f});
    out              = mix(mixer, 60);
    CHECK(as_sample(out[2 * usize{10}]) == 20);
    CHECK(out[2 * usize{55}] == 0.0f);
    CHECK_FALSE(mixer.is_playing(up));
}

TEST_CASE("mixer: the limiter keeps the sum under -1 dBFS instead of clipping") {
    Mixer mixer;
    mixer.set_clip({0}, dc_clip(0.8f, 100'000));
    static_cast<void>(mixer.play({0}));
    static_cast<void>(mixer.play({0})); // 1.6 together
    const auto out = mix(mixer, 4096);
    CHECK(std::ranges::all_of(out, [](f32 x) { return std::abs(x) <= 0.8913f; }));
    CHECK(out.back() == doctest::Approx(0.8913f).epsilon(1e-3));
    CHECK(mixer.take_limiter_low() < 0.6f);
    CHECK(mixer.take_limiter_low() == 1.0f);
}

TEST_CASE("mixer: at 48 kHz the music is resampled smoothly, on the same clock") {
    Mixer mixer({.output_rate = 48'000});
    // 441 Hz: 100 frames a period, a whole number of periods in the clip.
    mixer.set_clip({0}, make_clip(44'100, 1, [](u32 i, u32) {
                       return static_cast<i16>(16'384.0 *
                                               std::sin(2.0 * std::numbers::pi * i / 100.0));
                   }));
    play_track(mixer, 0, {0});
    static_cast<void>(mix(mixer, kLawBlock));
    f64        worst = 0.0;
    const auto out   = mix(mixer, 48'000);
    for (usize i = 0; i < 48'000; ++i) {
        const f64 at       = static_cast<f64>(kLawBlock + i) * 44'100.0 / 48'000.0;
        const f64 expected = 0.5 * std::sin(2.0 * std::numbers::pi * at / 100.0);
        worst              = std::max(worst, std::abs(out[2 * i] - expected));
    }
    CHECK(worst < 2e-4); // -74 dB: interpolation and 16 bits
    // Ten seconds of output: the clock is at ten seconds of clips.
    for (int s = 0; s < 9; ++s) {
        static_cast<void>(mix(mixer, 48'000));
    }
    const f64 expected = (static_cast<f64>(kLawBlock) + 480'000.0) * 44'100.0 / 48'000.0;
    CHECK(std::abs(mixer.music_position() - expected) < 1e-3);
}

TEST_CASE("mixer: nothing allocates while mixing and playing") {
    // Both paths: the clips' rate, and resampled (a browser at 48 kHz); a
    // law of its own, stereo music on two tracks, voices stolen to the tails.
    for (const u32 rate : {44'100u, 48'000u}) {
        CAPTURE(rate);
        Mixer mixer({.output_rate = rate, .voices = 4});
        mixer.set_clip({0}, index_clip(1000));
        mixer.set_clip({1}, dc_clip(0.1f, 3000));
        mixer.set_clip({2},
                       make_clip(700, 2, [](u32 i, u32 c) { return static_cast<i16>(i + c); }));
        mixer.set_music_law([](std::span<const f32, kMusicControls> controls,
                               std::span<f32, kMusicTracks>         gains) noexcept {
            gains[0] = controls[0];
            gains[1] = std::sqrt(controls[1]);
            gains[2] = 0.0f;
            gains[3] = 0.0f;
        });
        play_track(mixer, 0, {0});
        mixer.set_music_track(1, {2});
        std::vector<f32> out(2 * usize{1024});
        mixer.mix(out);

        const usize before = testing::allocation_count();
        for (int frame = 0; frame < 200; ++frame) {
            const VoiceId voice =
                mixer.play({1}, {.pan = 0.3f, .pitch = 1.1f, .loop = frame % 4 == 0}); // steals
            mixer.set_volume(voice, 0.5f);
            mixer.set_pan(voice, -0.2f);
            mixer.set_pitch(voice, 0.9f);
            if (frame % 3 == 0) {
                mixer.stop(voice);
            }
            mixer.set_music_control(1, frame % 2 == 0 ? 1.0f : 0.0f, 0.1);
            mixer.set_bus_gain(Bus::Effects, 0.8f, 0.05);
            mixer.set_paused(frame % 50 == 25);
            mixer.mix(std::span(out).first(2 * static_cast<usize>(1 + frame * 5 % 1024)));
        }
        CHECK(testing::allocation_count() == before);
        CHECK(mixer.stats().stolen > 0);
    }
}

TEST_CASE("mixer: cost of a block, the game's worst case") {
    // Three stereo music tracks of the real lengths, all heard, and 24
    // effects at a pitch (the slow, interpolated path).
    for (const u32 rate : {44'100u, 48'000u}) {
        Mixer mixer({.output_rate = rate, .voices = 24});
        for (u16 t = 0; t < 3; ++t) {
            mixer.set_clip({t}, make_clip(t == 2 ? 441'000 : 1'323'000, 2, [](u32 i, u32 c) {
                               return static_cast<i16>((i * 7919u + c * 104'729u) % 20'000u);
                           }));
            play_track(mixer, t, {t});
        }
        mixer.set_clip({3}, dc_clip(0.01f, 100'000));
        for (int v = 0; v < 24; ++v) {
            static_cast<void>(mixer.play({3}, {.pan = 0.2f, .pitch = 1.06f, .loop = true}));
        }
        std::vector<f32> out(2 * usize{512});
        const auto       start = std::chrono::steady_clock::now();
        const usize      turns = rate / 512; // one second
        for (usize i = 0; i < turns; ++i) {
            mixer.mix(out);
        }
        const f64 seconds =
            std::chrono::duration<f64>(std::chrono::steady_clock::now() - start).count();
        MESSAGE("mixer at ", rate, " Hz: ", seconds * 1000.0, " ms for 1 s of sound (",
                seconds * 1e6 / static_cast<f64>(turns),
                " us per 512 frames; this build: ", "sanitizers, -O1)");
        CHECK(seconds < 1.0); // real time even here
    }
}
