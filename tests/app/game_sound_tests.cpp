#include <g2t/audio/mixer.hpp>
#include <g2t/audio/sound_catalog.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/fixed_step.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/view/menu_style.hpp>
#include <g2t/world/world.hpp>

#include "game_flow.hpp"
#include "game_sound.hpp"
#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/world_data.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

// The sound's link to the game (C17 T4, T5): which sound plays for what,
// and the music's transitions, on a mixer without a sound card.

using namespace g2t;
using app::GameSound;
using app::SoundScene;
using view::GameScreen;

namespace {

constexpr u32 kEffectFrames = 2'000;
constexpr u32 kMusicFrames  = 44'100;

const audio::SoundCatalog& catalog() {
    static const audio::SoundCatalog parsed = [] {
        auto result = audio::SoundCatalog::parse(testing::read_source_file("assets/sounds.json"),
                                                 "sounds.json");
        REQUIRE(result.has_value());
        return *std::move(result);
    }();
    return parsed;
}

audio::Clip silent_clip(u32 channels, u32 frames) {
    return {
        .channels = channels,
        .frames   = frames,
        .samples  = std::vector<i16>(static_cast<usize>(channels) * frames, 0),
    };
}

// Gives the mixer a short clip for every sound of the catalog (`music`:
// the three music tracks too).
void load(audio::Mixer& mixer, bool music = true) {
    for (usize i = 0; i < catalog().entries().size(); ++i) {
        const audio::SoundEntry& entry = catalog().entries()[i];
        const audio::SoundId     id{static_cast<u16>(i)};
        const bool               is_music = entry.kind == audio::SoundKind::Music;
        if (mixer.has_clip(id) || (is_music && !music)) {
            continue;
        }
        mixer.set_clip(id, silent_clip(entry.channels, is_music ? kMusicFrames : kEffectFrames));
    }
}

void mix(audio::Mixer& mixer, u32 frames) {
    std::vector<f32> out(2 * static_cast<usize>(frames));
    mixer.mix(out);
}

SoundScene title() {
    return {.screen = GameScreen::Title};
}
SoundScene racing(bool jets = false) {
    return {
        .screen   = GameScreen::Flying,
        .previous = GameScreen::Departure,
        .phase    = rules::Phase::Flying,
        .jets     = jets,
        .speed    = 150.0f,
    };
}
SoundScene paused() {
    SoundScene scene = racing();
    scene.screen     = GameScreen::Pause;
    scene.previous   = GameScreen::Flying;
    return scene;
}

// A mixer with every sound, and the game's sound; without the engine unless
// asked (its voice would count among the effects).
struct Rig {
    audio::Mixer mixer;
    GameSound    sound;

    explicit Rig(bool music = true, f32 engine = 0.0f) : sound{mixer, {.engine = engine}} {
        load(mixer, music);
        sound.attach(catalog());
    }
};

// A game in one empty segment, looped (as tests/rules/events_tests.cpp).
class Course {
public:
    Course()
        : library_(testing::test_library({{"course", "+1.5  .. .. ..\n+1.0  .. .. .."}})),
          world_(library_, testing::game_shapes().table, kFlight, settings(library_)),
          game_(7, kFlight, world_, {.plane_box = testing::game_shapes().plane_box}, rules()) {}

    rules::Game& game() { return game_; }
    void         push(sim::Command command) {
        REQUIRE(game_.push({.command = command, .time = game_.state().time}));
    }

private:
    static constexpr sim::FlightSettings kFlight{.start_speed = 200.0f, .top_speed = 200.0f};
    static rules::RulesSettings          rules() {
        rules::RulesSettings settings;
        settings.takeoff_time = 0.0;
        return settings;
    }
    static world::WorldSettings settings(const world::SegmentLibrary& library) {
        world::WorldSettings settings;
        settings.forced_segment = library.find("course").value_or(0);
        return settings;
    }

    world::SegmentLibrary library_;
    world::World          world_;
    rules::Game           game_;
};

} // namespace

TEST_CASE("game sound: coins climb their row's scale, then stay at its top") {
    const std::array<i32, 8> steps{0, 2, 4, 5, 7, 9, 11, 12};
    CHECK(app::coin_pitch(steps, 0) == doctest::Approx(1.0f));
    CHECK(app::coin_pitch(steps, 4) == doctest::Approx(std::exp2(7.0f / 12.0f)));
    CHECK(app::coin_pitch(steps, 7) == doctest::Approx(2.0f));
    CHECK(app::coin_pitch(steps, 40) == doctest::Approx(2.0f));
    CHECK(app::coin_pitch({}, 3) == 1.0f);
}

TEST_CASE("game sound: a sound leans to the lane it came from, +x on the left") {
    const f32 lane = sim::kLanes.lane_spacing;
    CHECK(app::event_pan(0.0f, 0.0f, 0.6f) == 0.0f);
    CHECK(app::event_pan(lane, 0.0f, 0.6f) == doctest::Approx(-0.6f)); // on the left
    CHECK(app::event_pan(-lane, 0.0f, 0.6f) == doctest::Approx(0.6f));
    CHECK(app::event_pan(-lane, lane, 0.6f) == doctest::Approx(1.0f)); // two lanes: bounded
}

TEST_CASE("game sound: without a catalog, nothing happens") {
    audio::Mixer mixer;
    GameSound    sound{mixer};
    Course       course;
    course.push(sim::Command::Action);
    course.game().step(kStep);
    sound.step(course.game());
    sound.update(racing());
    sound.update({.screen = GameScreen::Title, .presses = 3});
    CHECK_FALSE(sound.attached());
    CHECK(mixer.playing_count() == 0);
}

TEST_CASE("game sound: effects switched off and on again") {
    Rig rig;
    rig.sound.set_effects_on(false);
    const usize playing = rig.mixer.playing_count();
    rig.sound.update({.screen = GameScreen::Title, .presses = 1});
    CHECK(rig.mixer.playing_count() == playing);
    mix(rig.mixer, 50'000);
    CHECK(rig.mixer.bus_gain(audio::Bus::Effects) == 0.0f);
    rig.sound.set_effects_on(true);
    rig.sound.update({.screen = GameScreen::Title, .presses = 1});
    CHECK(rig.mixer.playing_count() == playing + 1);
}

TEST_CASE("game sound: the menus click, the countdown counts 3, 2, 1, Go once each") {
    Rig rig;
    rig.sound.update({.screen = GameScreen::Title, .presses = 1});
    CHECK(rig.mixer.playing_count() == 1);
    rig.sound.update({.screen = GameScreen::Title, .presses = 9}); // at most two a frame
    CHECK(rig.mixer.playing_count() == 3);
    mix(rig.mixer, kEffectFrames + 1'000);
    CHECK(rig.mixer.playing_count() == 0);

    // Frame by frame through the countdown (1/60 s).
    SoundScene count = paused();
    count.screen     = GameScreen::Countdown;
    count.previous   = GameScreen::Pause;
    const f32 total =
        view::kMenuStyle.transition.leave.duration + (4.0f * view::kMenuStyle.countdown.step);
    std::vector<usize> started; // the frame of each new sound
    usize              before = 0;
    for (int frame = 0; static_cast<f32>(frame) / 60.0f < total + 0.2f; ++frame) {
        count.screen_time = static_cast<f32>(frame) / 60.0f;
        rig.sound.update(count);
        if (rig.mixer.playing_count() > before) {
            started.push_back(static_cast<usize>(frame));
        }
        before = rig.mixer.playing_count();
    }
    REQUIRE(started.size() == 4);
    const f32 step = view::kMenuStyle.countdown.step * 60.0f;
    CHECK(static_cast<f32>(started[1] - started[0]) == doctest::Approx(step).epsilon(0.05));
    CHECK(static_cast<f32>(started[3] - started[2]) == doctest::Approx(step).epsilon(0.05));

    // Not after another screen than the pause (the countdown is not drawn).
    Rig other;
    count.previous = GameScreen::Flying;
    for (int frame = 0; frame < 120; ++frame) {
        count.screen_time = static_cast<f32>(frame) / 60.0f;
        other.sound.update(count);
    }
    CHECK(other.mixer.playing_count() == 0);
}

TEST_CASE("game sound: the engine, one voice, started once") {
    Rig rig{true, app::GameSoundSettings{}.engine};
    rig.sound.update(title());
    const audio::VoiceId engine = rig.sound.engine();
    REQUIRE(rig.mixer.is_playing(engine));
    CHECK(rig.mixer.playing_count() == 1);
    for (int i = 0; i < 20; ++i) {
        rig.sound.update(i % 2 == 0 ? racing() : paused());
        mix(rig.mixer, 3'000);
    }
    CHECK(rig.sound.engine() == engine); // never started again
    CHECK(rig.mixer.playing_count() == 1);

    // --engine=0: no voice at all.
    audio::Mixer mixer;
    GameSound    silent{mixer, {.engine = 0.0f}};
    load(mixer);
    silent.attach(catalog());
    silent.update(racing());
    CHECK_FALSE(silent.engine().is_valid());
    CHECK(mixer.playing_count() == 0);
}

TEST_CASE("game sound: each step's events play, a lane change, a jump, a bump") {
    Rig    rig;
    Course course;
    course.push(sim::Command::Action);
    for (int i = 0; i < 30; ++i) {
        course.game().step(kStep);
        rig.sound.step(course.game());
    }
    const usize engine = rig.mixer.playing_count(); // none yet: no update
    course.push(sim::Command::Left);
    course.game().step(kStep);
    rig.sound.step(course.game());
    CHECK(rig.mixer.playing_count() == engine + 1);
    course.push(sim::Command::Up);
    course.game().step(kStep);
    rig.sound.step(course.game());
    CHECK(rig.mixer.playing_count() == engine + 2);
    for (int i = 0; i < 60; ++i) {
        course.game().step(kStep);
        rig.sound.step(course.game());
    }
    mix(rig.mixer, 44'100);
    // Into the wall: a bump and the jets, at the same step.
    course.push(sim::Command::Left);
    course.game().step(kStep);
    rig.sound.step(course.game());
    CHECK(rig.mixer.playing_count() == 2);
}

TEST_CASE("game sound: no allocation in a frame") {
    Rig    rig;
    Course course;
    course.push(sim::Command::Action);
    rig.sound.update(title());
    mix(rig.mixer, 1'000);
    const usize before = testing::allocation_count();
    for (int i = 0; i < 600; ++i) {
        if (i % 40 == 0) {
            course.push(i % 80 == 0 ? sim::Command::Left : sim::Command::Right);
        }
        course.game().step(kStep);
        rig.sound.step(course.game());
        rig.sound.update(i % 100 < 50 ? racing(i % 7 == 0) : paused());
    }
    CHECK(testing::allocation_count() == before);
}

TEST_CASE("game flow: the player's menu actions are counted, a focus loss is not") {
    Course        course;
    app::GameFlow flow{{}};
    rules::Game&  game = course.game();
    const auto    key  = [](input::Key k) {
        return input::Event{.type = input::EventType::KeyDown, .key = k};
    };
    // Space on the title: the game starts, a click.
    CHECK(flow.route(key(input::Key::Space), game.state().time, nullptr, game));
    CHECK(flow.take_presses() == 1);
    CHECK(flow.take_presses() == 0);
    for (int i = 0; i < 30; ++i) {
        flow.update(static_cast<f32>(kStep), game.state().time, game);
        game.step(kStep);
    }
    REQUIRE(flow.flow().screen() == GameScreen::Flying);
    // The window loses the focus: paused, silently.
    static_cast<void>(
        flow.route({.type = input::EventType::FocusLost}, game.state().time, nullptr, game));
    CHECK(flow.flow().screen() == GameScreen::Pause);
    CHECK(flow.take_presses() == 0);
    // P on the pause menu resumes, through the countdown: a click.
    static_cast<void>(flow.route(key(input::Key::P), game.state().time, nullptr, game));
    CHECK(flow.flow().screen() == GameScreen::Countdown);
    CHECK(flow.take_presses() == 1);
}
