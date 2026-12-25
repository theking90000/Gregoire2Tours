#include <g2t/audio/live_mixer.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <memory>
#include <numbers>
#include <span>
#include <thread>
#include <vector>

// The mixer on its own thread (C20 T6): orders from the game's side, through
// a lock-free queue, applied and mixed on the audio side.

using namespace g2t;
using namespace g2t::audio;

namespace {

constexpr SoundId kShort{0}; // 1 000 frames
constexpr SoundId kLong{1};  // 100 000 frames

Clip dc_clip(u32 frames, f32 level = 0.5f) {
    return {
        .channels = 1,
        .frames   = frames,
        .samples  = std::vector<i16>(frames, static_cast<i16>(level * 32768.0f)),
    };
}

std::unique_ptr<LiveMixer> loaded() {
    auto mixer = std::make_unique<LiveMixer>();
    mixer->set_clip(kShort, dc_clip(1'000));
    mixer->set_clip(kLong, dc_clip(100'000));
    return mixer;
}

// One frame of the game, then `frames` of the device, on this thread.
void frame(LiveMixer& mixer, u32 frames = 256) {
    std::vector<f32> out(usize{2} * frames);
    mixer.send();
    mixer.render(out);
}

// The audio side stops reading (a browser's suspended audio context): the
// queue between the threads fills, then the game's batch.
void fill_queue(LiveMixer& mixer) {
    // An order and its batch's stamp each time.
    for (usize i = 0; i < LiveMixer::kQueue / 2; ++i) {
        mixer.set_music_control(0, static_cast<f32>(i % 2), 0.0);
        mixer.send();
    }
    REQUIRE(mixer.waiting() == 0);
}

// Plays and their volumes until the batch has no room for them.
void fill_batch(LiveMixer& mixer) {
    for (int i = 0; i < 1'000; ++i) {
        const VoiceId voice = mixer.play(kShort, {.volume = 0.5f});
        mixer.set_volume(voice, 0.25f);
        mixer.send();
    }
    REQUIRE(mixer.waiting() == LiveMixer::kBatch - LiveMixer::kReserve);
}

} // namespace

TEST_CASE("live mixer: nothing reaches the audio side before send()") {
    auto                           mixer = loaded();
    const VoiceId                  voice = mixer->play(kLong);
    std::array<f32, usize{2} * 64> out{};
    mixer->render(out);
    CHECK(mixer->mixer().playing_count() == 0);
    CHECK(mixer->is_playing(voice)); // the game's side: at once
    mixer->send();
    mixer->render(out);
    CHECK(mixer->mixer().playing_count() == 1);
    CHECK(out.back() > 0.0f);
}

TEST_CASE("live mixer: a voice plays until the audio side says it ended, then its handle is free") {
    auto          mixer = loaded();
    const VoiceId voice = mixer->play(kShort);
    REQUIRE(voice.is_valid());
    frame(*mixer, 512);
    CHECK(mixer->is_playing(voice));
    frame(*mixer, 1'024); // played out
    CHECK_FALSE(mixer->is_playing(voice));
    // A stale id does nothing: no order for it.
    mixer->set_volume(voice, 0.2f);
    mixer->stop(voice);
    CHECK(mixer->waiting() == 0);
    // Every handle can be played again (the handles go round).
    for (u16 i = 0; i < kVoiceHandles; ++i) {
        const VoiceId again = mixer->play(kShort, {.volume = 0.0f});
        REQUIRE(again.is_valid());
        CHECK(again != voice);
        mixer->stop(again, 0.0);
        frame(*mixer, 64);
    }
    CHECK(mixer->dropped() == 0);
}

TEST_CASE("live mixer: a play the mixer refuses ends at once") {
    auto mixer = std::make_unique<LiveMixer>(MixerConfig{.voices = 1});
    mixer->set_clip(kLong, dc_clip(100'000));
    const VoiceId high = mixer->play(kLong, {.priority = 5});
    const VoiceId low  = mixer->play(kLong, {.priority = 1}); // no voice it may take
    frame(*mixer, 64);
    CHECK(mixer->is_playing(high));
    CHECK_FALSE(mixer->is_playing(low));
    CHECK(mixer->mixer().stats().refused == 1);
}

TEST_CASE("live mixer: a stolen voice ends for the game too") {
    auto mixer = std::make_unique<LiveMixer>(MixerConfig{.voices = 1});
    mixer->set_clip(kLong, dc_clip(100'000));
    const VoiceId first  = mixer->play(kLong);
    const VoiceId second = mixer->play(kLong); // takes the first's voice
    frame(*mixer, 64);
    CHECK_FALSE(mixer->is_playing(first));
    CHECK(mixer->is_playing(second));
}

TEST_CASE("live mixer: orders apply in order, a frame's batch together") {
    auto          mixer = loaded();
    const VoiceId voice = mixer->play(kLong, {.loop = true});
    mixer->set_volume(voice, 0.25f, 0.0);
    mixer->set_bus_gain(Bus::Music, 0.4f, 0.0);
    mixer->set_music_control(1, 0.75f, 0.0);
    frame(*mixer, 64);
    CHECK(mixer->mixer().bus_gain(Bus::Music) == doctest::Approx(0.4f));
    CHECK(mixer->mixer().music_control_target(1) == 0.75f);
    std::array<f32, usize{2} * 64> out{};
    mixer->render(out);
    CHECK(out.back() == doctest::Approx(0.5f * 0.25f).epsilon(0.01)); // the volume, then held
    mixer->stop(voice, 0.0);
    frame(*mixer, 64);
    CHECK_FALSE(mixer->is_playing(voice));
}

TEST_CASE("live mixer: the same value again sends nothing, so an unread queue does not fill") {
    auto          mixer = loaded();
    const VoiceId voice = mixer->play(kLong, {.volume = 0.5f, .loop = true});
    mixer->send();
    // A browser before its first touch: nothing is rendered, the game asks
    // for the same levels every frame for minutes.
    for (int i = 0; i < 10'000; ++i) {
        mixer->set_bus_gain(Bus::Music, 0.65f, 1.0);
        mixer->set_music_control(0, 1.0f, 1.0);
        mixer->set_volume(voice, 0.5f); // its level since play()
        mixer->set_pitch(voice, 1.0f);
        mixer->send();
    }
    CHECK(mixer->dropped() == 0);
    CHECK(mixer->waiting() == 0);
    frame(*mixer, 64);
    const f32 gain = mixer->mixer().bus_gain(Bus::Music); // from 1 to 0.65 over 1 s, once
    CHECK(gain < 1.0f);
    CHECK(gain > 0.65f);
    CHECK(mixer->mixer().music_control_target(0) == 1.0f);
}

TEST_CASE("live mixer: unread, orders wait whole on the game's side; past the batch, dropped") {
    auto mixer = loaded();
    fill_queue(*mixer);
    fill_batch(*mixer);
    CHECK(mixer->dropped() > 0); // plays without a handle or a place
    // A clip given meanwhile is never lost.
    mixer->set_clip(SoundId{2}, dc_clip(500));
    // The audio side reads again: everything waiting goes, in order.
    for (int i = 0; i < 8; ++i) {
        frame(*mixer, 64);
    }
    CHECK(mixer->waiting() == 0);
    CHECK(mixer->mixer().has_clip(SoundId{2}));
    // The next change goes again.
    mixer->set_music_control(0, 0.5f, 0.0);
    frame(*mixer, 64);
    CHECK(mixer->mixer().music_control_target(0) == 0.5f);
}

TEST_CASE("live mixer: past the batch, the last value of a thing replaces the one waiting") {
    auto mixer = loaded();
    fill_queue(*mixer);
    mixer->set_music_control(1, 0.5f, 0.0); // waiting, among the plays
    mixer->set_bus_gain(Bus::Effects, 0.5f, 0.0);
    fill_batch(*mixer);
    const u64 dropped = mixer->dropped();
    for (int i = 0; i < 100; ++i) {
        mixer->set_music_control(1, static_cast<f32>(i) / 100.0f, 0.0);
        mixer->set_bus_gain(Bus::Effects, static_cast<f32>(i) / 200.0f, 0.0);
        mixer->send();
    }
    CHECK(mixer->dropped() == dropped); // replaced, not dropped
    for (int i = 0; i < 8; ++i) {
        frame(*mixer, 1'024); // the plays end too: their handles come back
    }
    CHECK(mixer->mixer().music_control_target(1) == doctest::Approx(0.99f));
    CHECK(mixer->mixer().bus_gain(Bus::Effects) == doctest::Approx(0.495f));
    // A value with none waiting to replace is dropped; the game asks again
    // (the same target is resent until it got through) and it goes once
    // there is room.
    fill_queue(*mixer);
    fill_batch(*mixer);
    mixer->set_music_control(1, 0.25f, 0.0);
    CHECK(mixer->dropped() > dropped);
    for (int i = 0; i < 8; ++i) {
        mixer->set_music_control(1, 0.25f, 0.0);
        frame(*mixer, 64);
    }
    CHECK(mixer->mixer().music_control_target(1) == 0.25f);
}

// The afterburner's loop, stopped while the audio side was not reading (a
// suspended audio context on the web): its stop was dropped, the game
// forgot the voice, and the loop played for ever once the sound came back.
TEST_CASE("live mixer: a stop is never lost, a loop stopped while unread ends") {
    auto          mixer = loaded();
    const VoiceId loop  = mixer->play(kLong, {.loop = true}); // the afterburner's
    frame(*mixer, 64);
    REQUIRE(mixer->is_playing(loop));
    fill_queue(*mixer);
    fill_batch(*mixer);
    mixer->set_volume(loop, 0.1f); // no place left: replaced or dropped, never kept
    mixer->stop(loop, 0.0);        // the game then forgets the voice
    mixer->stop_all(0.5);
    mixer->stop_all(0.5); // asked again: one waits
    mixer->send();
    for (int i = 0; i < 16; ++i) {
        frame(*mixer, 1'024);
    }
    CHECK(mixer->waiting() == 0);
    CHECK_FALSE(mixer->is_playing(loop));
    CHECK(mixer->mixer().playing_count() == 0);
}

TEST_CASE("live mixer: a clip and a play of it in the same frame") {
    LiveMixer mixer;
    mixer.set_clip(kShort, dc_clip(1'000));
    CHECK(mixer.has_clip(kShort)); // the game's side, at once
    CHECK(mixer.clip_frames(kShort) == 1'000);
    const VoiceId voice = mixer.play(kShort);
    CHECK_FALSE(mixer.play(SoundId{7}).is_valid()); // no clip: no voice
    frame(mixer, 64);
    CHECK(mixer.is_playing(voice));
    CHECK(mixer.mixer().has_clip(kShort));
}

TEST_CASE("live mixer: the wait of the orders is measured") {
    auto mixer = loaded();
    CHECK(mixer->take_wait().count == 0);
    static_cast<void>(mixer->play(kShort));
    frame(*mixer);
    const OrderWait wait = mixer->take_wait();
    CHECK(wait.count == 1);
    CHECK(wait.last >= 0.0f);
    CHECK(wait.worst >= wait.last);
    CHECK(mixer->take_wait().worst == 0.0f); // reset by the read
}

TEST_CASE("live mixer: sending and rendering never allocate") {
    auto mixer = loaded();
    frame(*mixer);
    std::vector<f32> out(usize{2} * 256);
    const usize      before = testing::allocation_count();
    for (int i = 0; i < 200; ++i) {
        const VoiceId voice = mixer->play(i % 2 == 0 ? kShort : kLong, {.pan = 0.3f});
        mixer->set_volume(voice, 0.1f * static_cast<f32>(i % 10));
        mixer->set_pitch(voice, 1.0f + (0.01f * static_cast<f32>(i % 5)));
        mixer->set_bus_gain(Bus::Effects, static_cast<f32>(i % 3) / 3.0f);
        mixer->set_music_control(0, static_cast<f32>(i % 2), 0.5);
        static_cast<void>(mixer->is_playing(voice));
        mixer->send();
        mixer->render(out);
        static_cast<void>(mixer->take_wait());
    }
    CHECK(testing::allocation_count() == before);
}

// The real thing: the game on this thread, the device on another, rendering
// blocks as fast as it can while the game plays, changes and stops voices.
// Under ThreadSanitizer (`just test-threads`), any access to shared state
// outside the queue and the atomics is reported.
TEST_CASE("live mixer: the game and the device on two threads") {
    auto                   mixer = loaded();
    std::atomic<bool>      done{false};
    std::atomic<u64>       blocks{0};
    std::thread            device([&] {
        std::vector<f32> out(usize{2} * 256);
        while (!done.load(std::memory_order_acquire)) {
            mixer->render(out);
            blocks.fetch_add(1, std::memory_order_relaxed);
            std::this_thread::yield();
        }
        mixer->render(out); // the last orders
    });
    std::array<VoiceId, 8> loops{};
    u64                    ended_seen = 0;
    for (u32 i = 0; i < 3'000; ++i) {
        VoiceId& loop = loops.at(i % loops.size());
        if (!mixer->is_playing(loop)) {
            ++ended_seen;
            loop = mixer->play(kLong, {.volume = 0.1f, .loop = true});
        }
        mixer->set_volume(loop, 0.05f * static_cast<f32>(i % 4));
        mixer->set_pan(loop, i % 2 == 0 ? -0.5f : 0.5f);
        if (i % 7 == 0) {
            mixer->stop(loop, 0.0);
        }
        if (i % 3 == 0) {
            static_cast<void>(mixer->play(kShort, {.priority = 2}));
        }
        mixer->set_music_control(i % kMusicControls, static_cast<f32>(i % 5) / 4.0f, 0.01);
        mixer->send();
        // A frame lasts at least a device block, as in the game (the device
        // reads ~6 blocks per frame at 60 fps): without this, under the
        // sanitizers, the game's loop runs far ahead of the device.
        const u64 seen = blocks.load(std::memory_order_relaxed);
        while (blocks.load(std::memory_order_relaxed) == seen) {
            std::this_thread::yield();
        }
    }
    // The device reads everything still waiting.
    while (mixer->waiting() > 0) {
        mixer->send();
        std::this_thread::yield();
    }
    done.store(true, std::memory_order_release);
    device.join();
    CHECK(blocks.load() > 0);
    CHECK(ended_seen > loops.size()); // stopped loops came back as ended
    CHECK(mixer->dropped() == 0);
    CHECK(mixer->take_wait().count > 0);
}

TEST_CASE("live mixer: with a remote mixer, the orders and clips go over there") {
    struct Remote {
        std::vector<Order::Kind> kinds;
        std::vector<u16>         clips;
        std::vector<VoiceId>     ended;
        bool                     accept = true;
    } remote;
    LiveMixer mixer;
    mixer.use_remote({
        .user = &remote,
        .send =
            [](void* user, std::span<const Order> orders) noexcept {
                auto& r = *static_cast<Remote*>(user);
                if (!r.accept) {
                    return false;
                }
                for (const Order& order : orders) {
                    r.kinds.push_back(order.kind);
                }
                return true;
            },
        .clip =
            [](void* user, SoundId sound, const Clip& clip) noexcept {
                CHECK(clip.frames == 1'000);
                static_cast<Remote*>(user)->clips.push_back(sound.index);
            },
        .ended =
            [](void* user, std::span<VoiceId> out) noexcept {
                auto&       r     = *static_cast<Remote*>(user);
                const usize count = std::min(out.size(), r.ended.size());
                std::copy_n(r.ended.begin(), count, out.begin());
                r.ended.clear();
                return count;
            },
        .wait = [](void*) noexcept { return OrderWait{.last = 3.0f, .worst = 5.0f, .count = 1}; },
    });
    CHECK(mixer.is_remote());
    mixer.set_clip(kShort, dc_clip(1'000));
    const VoiceId voice = mixer.play(kShort);
    mixer.send();
    REQUIRE(remote.clips.size() == 1);
    CHECK(remote.kinds.size() == 3);
    CHECK(remote.kinds.at(0) == Order::Kind::SetClip);
    CHECK(remote.kinds.at(1) == Order::Kind::Play);
    CHECK(remote.kinds.at(2) == Order::Kind::Stamp);
    CHECK(mixer.is_playing(voice));
    remote.ended.push_back(voice); // over there, it played out
    mixer.send();
    CHECK_FALSE(mixer.is_playing(voice));
    CHECK(mixer.take_wait().worst == 5.0f);
    // Refused over there: kept, then sent whole.
    remote.accept = false;
    mixer.set_bus_gain(Bus::Music, 0.3f);
    mixer.send();
    CHECK(mixer.waiting() == 1);
    remote.accept = true;
    mixer.send();
    CHECK(mixer.waiting() == 0);
    CHECK(remote.kinds.back() == Order::Kind::Stamp);
}

namespace {

// A stereo tone at 440 Hz: any gap, repeat or reset shows as a jump.
Clip tone(u32 frames, u32 rate) {
    Clip clip{.channels = 2, .frames = frames, .samples = std::vector<i16>(usize{2} * frames)};
    for (u32 i = 0; i < frames; ++i) {
        const auto value = static_cast<i16>(
            12'000.0 * std::sin(2.0 * std::numbers::pi * 440.0 * i / static_cast<f64>(rate)));
        clip.samples.at(usize{2} * i)     = value;
        clip.samples.at(usize{2} * i + 1) = value;
    }
    return clip;
}

// The largest step between two neighbouring frames of the left channel.
f32 largest_step(std::span<const f32> out) {
    f32 step = 0.0f;
    for (usize i = 2; i < out.size(); i += 2) {
        step = std::max(step, std::abs(out[i] - out[i - 2]));
    }
    return step;
}

} // namespace

// The crackle hunt (C20 T6, 2026-12-15): the music mixed block by block on
// the device's side is the music the plain mixer makes at once, at every
// device block size, with the game's orders arriving between blocks.
TEST_CASE("live mixer: music mixed block by block is the plain mixer's, seamless") {
    constexpr u32     kRate   = 44'100;
    constexpr u32     kFrames = 1024 * 84; // two seconds: the music loops once
    constexpr SoundId kMusic{2};

    Mixer plain;
    plain.set_clip(kMusic, tone(kRate, kRate));
    plain.set_music_track(0, kMusic);
    plain.set_music_control(0, 1.0f, 0.0);
    plain.set_bus_gain(Bus::Music, 0.65f, 0.0);
    std::vector<f32> reference(usize{2} * kFrames);
    plain.mix(reference);
    const f32 smooth = largest_step(reference); // a 440 Hz tone's own step
    REQUIRE(smooth > 0.0f);

    for (const u32 block : {128U, 256U, 512U, 1024U}) {
        CAPTURE(block);
        LiveMixer live;
        live.set_clip(kMusic, tone(kRate, kRate));
        live.set_music_track(0, kMusic);
        live.set_music_control(0, 1.0f, 0.0);
        live.set_bus_gain(Bus::Music, 0.65f, 0.0);
        live.send();
        std::vector<f32> out(usize{2} * kFrames);
        // A game frame's orders every 735 frames (60 fps), whatever the
        // block: the same values again, as the game asks every frame.
        usize next_frame = 0;
        for (usize at = 0; at < kFrames; at += block) {
            if (at >= next_frame) {
                live.set_bus_gain(Bus::Music, 0.65f, 1.0);
                live.set_music_control(0, 1.0f, 0.5);
                live.send();
                next_frame += kRate / 60;
            }
            live.render(std::span(out).subspan(usize{2} * at, usize{2} * block));
        }
        CHECK(live.dropped() == 0);
        f32 largest_difference = 0.0f;
        for (usize i = 0; i < out.size(); ++i) {
            largest_difference = std::max(largest_difference, std::abs(out[i] - reference[i]));
        }
        CHECK(largest_difference < 1e-6f);
        CHECK(largest_step(out) <= smooth * 1.001f);
    }
}

TEST_CASE("live mixer: a retired music slot returns to the game before reuse") {
    LiveMixer mixer;
    for (int visit = 0; visit < 10; ++visit) {
        mixer.set_clip(kShort, dc_clip(1000));
        mixer.set_music_track(1, kShort);
        frame(mixer);
        REQUIRE(mixer.mixer().has_clip(kShort));
        CHECK_FALSE(mixer.clear_clip(kShort));
        CHECK_FALSE(mixer.has_clip(kShort));
        CHECK_FALSE(mixer.clear_clip(kShort));
        frame(mixer);
        REQUIRE(mixer.clear_clip(kShort));
        CHECK_FALSE(mixer.mixer().has_clip(kShort));
    }
}
