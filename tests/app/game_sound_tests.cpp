#include <g2t/audio/mixer.hpp>
#include <g2t/audio/sound_bank.hpp>
#include <g2t/audio/sound_catalog.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/fixed_step.hpp>
#include <g2t/platform/file.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/view/menu_style.hpp>
#include <g2t/world/world.hpp>

#include "game_flow.hpp"
#include "game_sound.hpp"
#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/ui_data.hpp>
#include <support/world_data.hpp>
#include <view/menu_screens.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <span>
#include <string>
#include <utility>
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

// The game's side and the audio side of the mixer on one thread (C20 T6):
// each query of the audio side's state first hands over the orders given
// so far, as the end of a frame would.
class TestMixer : public audio::LiveMixer {
public:
    using LiveMixer::LiveMixer;

    void mix(std::span<f32> out) {
        send();
        render(out);
    }
    [[nodiscard]] audio::Mixer& synced() {
        mix({});
        return mixer();
    }
    [[nodiscard]] f32   bus_gain(audio::Bus bus) { return synced().bus_gain(bus); }
    [[nodiscard]] usize playing_count() { return synced().playing_count(); }
    [[nodiscard]] u64   music_frame() { return synced().music_frame(); }
    [[nodiscard]] f32   music_control(usize control) { return synced().music_control(control); }
    [[nodiscard]] f32   music_control_target(usize control) {
        return synced().music_control_target(control);
    }
    [[nodiscard]] f32 music_track_gain(usize track) { return synced().music_track_gain(track); }
    [[nodiscard]] f32 take_limiter_low() { return synced().take_limiter_low(); }
};

// Gives the mixer a short clip for every sound of the catalog (`music`:
// the three music tracks too), but `without`.
void load(TestMixer& mixer, bool music = true, std::string_view without = {}) {
    for (usize i = 0; i < catalog().entries().size(); ++i) {
        const audio::SoundEntry& entry = catalog().entries()[i];
        const audio::SoundId     id{static_cast<u16>(i)};
        const bool               is_music = entry.kind == audio::SoundKind::Music;
        if (mixer.has_clip(id) || (is_music && !music) || entry.id == asset_id(without)) {
            continue;
        }
        mixer.set_clip(id, silent_clip(entry.channels, is_music ? kMusicFrames : kEffectFrames));
    }
}

// Gives the mixer one music track (the bank decodes them one at a time).
void load_music(TestMixer& mixer, std::string_view name) {
    const audio::SoundId id = catalog().find(asset_id(name));
    REQUIRE(id.is_valid());
    mixer.set_clip(id, silent_clip(2, kMusicFrames));
}

void mix(TestMixer& mixer, u32 frames) {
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
// Flying with the afterburner: `soar`, at `share` of its height.
SoundScene soaring(sim::Soar soar, f32 share) {
    SoundScene scene = racing();
    scene.soar       = soar;
    scene.soar_share = share;
    return scene;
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
    TestMixer mixer;
    GameSound sound;

    explicit Rig(bool music = true, f32 engine = 0.0f) : sound{mixer, {.engine = engine}} {
        load(mixer, music);
        sound.attach(catalog());
    }
    [[nodiscard]] f32 x() { return mixer.music_control(app::kRaceControl); }
    [[nodiscard]] f32 j() { return mixer.music_control(app::kChaseControl); }
};

// A game in one empty segment, looped (as tests/rules/events_tests.cpp).
class Course {
public:
    // `bonus`: every game starts with it (rules::PowerUpRules::start).
    explicit Course(world::PowerUps bonus = 0)
        : library_(testing::test_library({{"course", "+1.5  .. .. ..\n+1.0  .. .. .."}})),
          world_(library_, testing::game_shapes().table, kFlight, settings(library_)),
          game_(7, kFlight, world_, {.plane_box = testing::game_shapes().plane_box}, rules(bonus)) {
    }

    rules::Game& game() { return game_; }
    void         push(sim::Command command) {
        REQUIRE(game_.push({.command = command, .time = game_.state().time}));
    }

private:
    static constexpr sim::FlightSettings kFlight{.start_speed = 200.0f, .top_speed = 200.0f};
    static rules::RulesSettings          rules(world::PowerUps bonus) {
        rules::RulesSettings settings;
        settings.takeoff_time    = 0.0;
        settings.power_ups.start = bonus;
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

// The scene of a game in flight, as sound_scene() reads it (the screens
// following the game: Flying while it flies).
SoundScene scene_of(const rules::Game& game) {
    const sim::Flight& flight = game.simulation().current().flight;
    SoundScene         scene  = racing();
    scene.phase               = game.state().phase;
    if (scene.phase != rules::Phase::Flying) {
        scene.screen = GameScreen::Over;
    }
    scene.soar       = flight.soar;
    scene.soar_share = flight.soar_share(game.simulation().settings());
    return scene;
}

} // namespace

TEST_CASE("game sound: the spec's music law") {
    std::array<f32, audio::kMusicTracks> gains{};
    const auto                           at = [&](f32 x, f32 j) {
        const std::array<f32, audio::kMusicControls> controls{x, j, 0.0f, 0.0f};
        app::music_law(controls, gains);
    };
    at(0.0f, 0.0f);
    CHECK(gains[app::kMenuTrack] == doctest::Approx(1.0f));
    CHECK(gains[app::kRaceTrack] == doctest::Approx(0.0f));
    CHECK(gains[app::kChaseTrack] == doctest::Approx(0.0f));
    at(1.0f, 0.0f);
    CHECK(gains[app::kMenuTrack] == doctest::Approx(0.0f).epsilon(1e-6));
    CHECK(gains[app::kRaceTrack] == doctest::Approx(1.0f));
    at(1.0f, 1.0f); // full chase: the backbeat at 72 %, the chase layer at 100 %
    CHECK(gains[app::kRaceTrack] == doctest::Approx(0.72f));
    CHECK(gains[app::kChaseTrack] == doctest::Approx(1.0f));
    at(0.5f, 0.0f); // the crossfade at constant power
    CHECK(gains[app::kMenuTrack] * gains[app::kMenuTrack] +
              gains[app::kRaceTrack] * gains[app::kRaceTrack] ==
          doctest::Approx(1.0f));
    CHECK(gains[3] == 0.0f);
}

TEST_CASE("game sound: one bar is 73 500 frames, two beats 36 750") {
    CHECK(std::lround(app::kRaceRamp * audio::kSampleRate) == 73'500);
    CHECK(std::lround(app::kChaseRamp * audio::kSampleRate) == 36'750);
}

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
    TestMixer mixer;
    GameSound sound{mixer};
    Course    course;
    course.push(sim::Command::Action);
    course.game().step(kStep);
    sound.step(course.game());
    sound.update(racing());
    sound.update({.screen = GameScreen::Title, .presses = 3});
    CHECK_FALSE(sound.attached());
    CHECK(mixer.playing_count() == 0);
    CHECK_FALSE(sound.music_started());
}

TEST_CASE("game sound: the menus' music starts alone, as soon as it is in") {
    Rig rig{false};
    rig.sound.update(title());
    mix(rig.mixer, 1'000);
    CHECK_FALSE(rig.sound.music_started());
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) == 0.0f);
    CHECK(rig.mixer.music_frame() == 1'000); // the clock runs, silent

    // The menus' track alone (decoded first, decision 37): no waiting for
    // the race's and the chase's.
    load_music(rig.mixer, "music.menu");
    rig.sound.update(title());
    REQUIRE(rig.sound.music_started());
    // From its start, at the menus' music.
    CHECK(rig.mixer.music_frame() == 0);
    mix(rig.mixer, audio::kLawBlock);
    CHECK(rig.mixer.music_track_gain(app::kMenuTrack) == doctest::Approx(1.0f));
    CHECK(rig.mixer.music_track_gain(app::kRaceTrack) == doctest::Approx(0.0f));
    // A fade in of 20 ms, against a click, no longer: at the music's planned
    // volume after 882 frames.
    const f32 level = catalog().entry(catalog().find(asset_id("music.race"))).volume;
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) > 0.0f);
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) < level);
    mix(rig.mixer, 882);
    rig.sound.update(title());
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) == doctest::Approx(level));

    // The others join on the same clock, never put it back to its start.
    load_music(rig.mixer, "music.race");
    load_music(rig.mixer, "music.jet-chase");
    for (int i = 0; i < 10; ++i) {
        const u64 before = rig.mixer.music_frame();
        rig.sound.update(i % 2 == 0 ? racing() : title());
        mix(rig.mixer, 500);
        CHECK(rig.mixer.music_frame() == before + 500);
    }
}

TEST_CASE(
    "game sound: a game started before the race's music keeps the menus' one, then crossfades") {
    Rig rig{false};
    load_music(rig.mixer, "music.menu");
    rig.sound.update(title());
    REQUIRE(rig.sound.music_started());
    mix(rig.mixer, 10'000);

    // The game starts, its music not decoded yet: the menus' music goes on
    // (no silence), with the jets too (no chase layer without its track).
    for (int i = 0; i < 20; ++i) {
        rig.sound.update(racing(true));
        mix(rig.mixer, 1'000);
        CHECK(rig.x() == 0.0f);
        CHECK(rig.j() == 0.0f);
        CHECK(rig.mixer.music_track_gain(app::kMenuTrack) == doctest::Approx(1.0f));
    }
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) > 0.0f);

    // It arrives: it joins in phase (the clock is not reset) and the usual
    // crossfade of one bar begins; the chase's, still missing, waits.
    const u64 clock = rig.mixer.music_frame();
    load_music(rig.mixer, "music.race");
    rig.sound.update(racing(true));
    mix(rig.mixer, app::kBarFrames / 2);
    CHECK(rig.mixer.music_frame() == clock + app::kBarFrames / 2);
    CHECK(rig.x() > 0.4f);
    CHECK(rig.x() < 0.6f);
    CHECK(rig.j() == 0.0f);
    rig.sound.update(racing(true));
    mix(rig.mixer, app::kBarFrames / 2);
    rig.sound.update(racing(true));
    CHECK(rig.x() == doctest::Approx(1.0f));

    // Then the chase's: the layer comes in over two beats.
    load_music(rig.mixer, "music.jet-chase");
    rig.sound.update(racing(true));
    mix(rig.mixer, 2 * app::kBeatFrames);
    rig.sound.update(racing(true));
    CHECK(rig.j() == doctest::Approx(1.0f));
}

TEST_CASE("game sound: menu to race over one bar, from the value of the instant") {
    Rig rig;
    rig.sound.update(title());
    mix(rig.mixer, 1'000);
    // A game starts: one bar, however often it is asked again.
    SoundScene departure = racing();
    departure.screen     = GameScreen::Departure;
    departure.phase      = rules::Phase::TakingOff;
    rig.sound.update(departure);
    mix(rig.mixer, 30'000);
    rig.sound.update(departure);
    rig.sound.update(racing());
    mix(rig.mixer, 43'499);
    CHECK(rig.x() < 1.0f);
    CHECK(rig.x() == doctest::Approx(73'499.0f / 73'500.0f).epsilon(1e-4));
    mix(rig.mixer, 1);
    CHECK(rig.x() == 1.0f);
    CHECK(rig.mixer.music_track_gain(app::kMenuTrack) < 0.01f);

    // Back to the menus halfway through a ramp: from there, never a jump.
    rig.sound.update(title());
    mix(rig.mixer, 36'750);
    const f32 halfway = rig.x();
    CHECK(halfway == doctest::Approx(0.5f).epsilon(1e-3));
    rig.sound.update(racing());
    mix(rig.mixer, 1);
    CHECK(std::abs(rig.x() - halfway) < 1e-4f);
    // A whole bar, from wherever it was (one frame mixed above).
    mix(rig.mixer, 73'498);
    CHECK(rig.x() == doctest::Approx(1.0f).epsilon(1e-4));
    CHECK(rig.x() < 1.0f);
    mix(rig.mixer, 1);
    CHECK(rig.x() == 1.0f);
}

TEST_CASE("game sound: rapid back and forth never jumps") {
    Rig rig;
    rig.sound.update(title());
    f32 last = rig.x();
    for (int i = 0; i < 200; ++i) {
        rig.sound.update(i % 3 == 0 ? title() : racing(i % 2 == 0));
        for (int k = 0; k < 4; ++k) {
            mix(rig.mixer, 256);
            // At most 256 frames of a one-bar ramp between two looks.
            CHECK(std::abs(rig.x() - last) <= 256.0f / 73'500.0f + 1e-5f);
            CHECK(rig.j() >= 0.0f);
            CHECK(rig.j() <= 1.0f);
            last = rig.x();
        }
    }
}

TEST_CASE("game sound: the chase layer follows the jets over two beats") {
    Rig rig;
    rig.sound.update(racing());
    mix(rig.mixer, 80'000);
    REQUIRE(rig.x() == 1.0f);
    rig.sound.update(racing(true));
    mix(rig.mixer, 36'749);
    CHECK(rig.j() < 1.0f);
    rig.sound.update(racing(true)); // the same state again: not restarted
    mix(rig.mixer, 1);
    CHECK(rig.j() == 1.0f);
    mix(rig.mixer, audio::kLawBlock);
    CHECK(rig.mixer.music_track_gain(app::kRaceTrack) == doctest::Approx(0.72f));
    CHECK(rig.mixer.music_track_gain(app::kChaseTrack) == doctest::Approx(1.0f));

    // Paused in the chase: the layer stays (the jets wait too).
    rig.sound.update(paused());
    SoundScene chase_paused = paused();
    chase_paused.jets       = true;
    rig.sound.update(chase_paused);
    mix(rig.mixer, 10'000);
    CHECK(rig.j() == 1.0f);

    // Back to the menu in the middle of the chase: j goes back to 0 with x.
    rig.sound.update({.screen = GameScreen::Title, .previous = GameScreen::Pause});
    mix(rig.mixer, 36'750);
    CHECK(rig.j() == 0.0f);
    CHECK(rig.x() == doctest::Approx(0.5f).epsilon(1e-3));
    mix(rig.mixer, 36'750);
    CHECK(rig.x() == 0.0f);
}

TEST_CASE("game sound: pause lowers the music, the crash too, the clock never stops") {
    Rig       rig;
    const f32 level = catalog().entry(catalog().find(asset_id("music.race"))).volume;
    rig.sound.update(racing());
    mix(rig.mixer, 10'000);
    rig.sound.update(racing());
    mix(rig.mixer, 60'000);
    REQUIRE(rig.mixer.bus_gain(audio::Bus::Music) == doctest::Approx(level));

    u64 clock = rig.mixer.music_frame();
    rig.sound.update(paused());
    mix(rig.mixer, 20'000);
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) ==
          doctest::Approx(level * app::GameSoundSettings{}.pause_music));
    CHECK(rig.mixer.music_frame() == clock + 20'000);
    CHECK(rig.x() == 1.0f); // still the race's music

    // The countdown brings it back up.
    SoundScene countdown = paused();
    countdown.screen     = GameScreen::Countdown;
    countdown.previous   = GameScreen::Pause;
    rig.sound.update(countdown);
    mix(rig.mixer, 50'000);
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) == doctest::Approx(level));

    // The crash: down, and back to the menus' music, without a restart.
    SoundScene crash = racing();
    crash.phase      = rules::Phase::Crashing;
    clock            = rig.mixer.music_frame();
    rig.sound.update(crash);
    mix(rig.mixer, 20'000);
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) ==
          doctest::Approx(level * app::GameSoundSettings{}.crash_music));
    CHECK(rig.mixer.music_control_target(app::kRaceControl) == 0.0f);
    SoundScene over = crash;
    over.screen     = GameScreen::Over;
    over.phase      = rules::Phase::Over;
    rig.sound.update(over);
    mix(rig.mixer, 60'000);
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) == doctest::Approx(level));
    // « Rejouer »: the race's music again, from where the clock is.
    SoundScene replay = racing();
    replay.screen     = GameScreen::Departure;
    replay.phase      = rules::Phase::TakingOff;
    rig.sound.update(replay);
    mix(rig.mixer, 1'000);
    CHECK(rig.mixer.music_frame() == clock + 81'000);
    CHECK(rig.mixer.music_control_target(app::kRaceControl) == 1.0f);
}

TEST_CASE("game sound: music and effects at level 0 and back to the top") {
    Rig       rig;
    const f32 level = catalog().entry(catalog().find(asset_id("music.race"))).volume;
    rig.sound.update(title());
    mix(rig.mixer, 50'000);
    rig.sound.set_music_level(0);
    rig.sound.update(title());
    mix(rig.mixer, 50'000);
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) == 0.0f);
    const u64 clock = rig.mixer.music_frame();
    rig.sound.update(racing(true)); // moves on, unheard
    mix(rig.mixer, 80'000);
    CHECK(rig.mixer.music_frame() == clock + 80'000);
    CHECK(rig.x() == 1.0f);
    rig.sound.set_music_level(app::kVolumeLevels - 1);
    rig.sound.update(racing(true));
    mix(rig.mixer, 50'000);
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) == doctest::Approx(level));

    rig.sound.set_effects_level(0);
    const usize playing = rig.mixer.playing_count();
    rig.sound.update({.screen = GameScreen::Title, .presses = 1});
    CHECK(rig.mixer.playing_count() == playing);
    mix(rig.mixer, 50'000);
    CHECK(rig.mixer.bus_gain(audio::Bus::Effects) == 0.0f);
    rig.sound.set_effects_level(app::kVolumeLevels - 1);
    rig.sound.update({.screen = GameScreen::Title, .presses = 1});
    CHECK(rig.mixer.playing_count() == playing + 1);
}

TEST_CASE("game sound: a level changed acts at once, a micro-ramp against the click") {
    Rig       rig;
    const f32 level = catalog().entry(catalog().find(asset_id("music.race"))).volume;
    rig.sound.update(racing(true)); // the race and the chase layer
    mix(rig.mixer, audio::kSampleRate);
    REQUIRE(rig.mixer.bus_gain(audio::Bus::Music) == doctest::Approx(level));
    // 30 ms (level_fade): 1 323 frames, then silent, the chase layer with it.
    const auto fade =
        static_cast<u32>(std::lround(app::GameSoundSettings{}.level_fade * audio::kSampleRate));
    rig.sound.set_music_level(0);
    rig.sound.set_music_level(0); // every frame: the same, nothing restarts
    rig.sound.update(racing(true));
    mix(rig.mixer, fade / 2);
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) > 0.0f);
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) < level);
    rig.sound.update(racing(true));
    mix(rig.mixer, fade);
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) == 0.0f);
    rig.sound.set_music_level(app::kVolumeLevels - 1);
    rig.sound.update(racing(true));
    mix(rig.mixer, fade + 1);
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) == doctest::Approx(level));

    rig.sound.set_effects_level(0);
    mix(rig.mixer, fade + 1);
    CHECK(rig.mixer.bus_gain(audio::Bus::Effects) == 0.0f);
    rig.sound.set_effects_level(app::kVolumeLevels - 1);
    mix(rig.mixer, fade + 1);
    CHECK(rig.mixer.bus_gain(audio::Bus::Effects) == 1.0f);
}

TEST_CASE("game sound: music at level 0 at launch, not a sample of it is heard") {
    TestMixer mixer;
    GameSound sound{mixer, {.music_level = 0}};
    load(mixer);
    sound.attach(catalog());
    std::vector<f32> out(usize{2} * 512);
    f32              loudest = 0.0f;
    for (int frame = 0; frame < 200; ++frame) {
        sound.update(frame < 100 ? title() : racing(true));
        mixer.mix(out);
        CHECK(mixer.bus_gain(audio::Bus::Music) == 0.0f);
        for (const f32 sample : out) {
            loudest = std::max(loudest, std::abs(sample));
        }
    }
    CHECK(sound.music_started()); // its clock runs, unheard
    CHECK(loudest == 0.0f);
    // Switched on: it comes in.
    sound.set_music_level(app::kVolumeLevels - 1);
    sound.update(racing(true));
    mix(mixer, audio::kSampleRate / 10);
    CHECK(mixer.bus_gain(audio::Bus::Music) > 0.0f);
}

TEST_CASE("game sound: effects at level 0 at launch: none plays, not even a click") {
    TestMixer mixer;
    GameSound sound{mixer, {.effects_level = 0}};
    load(mixer);
    sound.attach(catalog());
    CHECK(mixer.bus_gain(audio::Bus::Effects) == 0.0f); // from the start, no ramp
    sound.update({.screen = GameScreen::Title, .presses = 1});
    sound.update(soaring(sim::Soar::Cruise, 1.0f));
    CHECK(mixer.playing_count() == 0);
    sound.set_effects_level(app::kVolumeLevels - 1);
    sound.update({.screen = GameScreen::Title, .presses = 1});
    CHECK(mixer.playing_count() == 1);
}

TEST_CASE("game sound: each level is a gain on its bus, the table's (C32 decision 7)") {
    const app::GameSoundSettings settings;
    CHECK(app::level_gain(settings.level_gains, 0) == 0.0f);
    CHECK(app::level_gain(settings.level_gains, app::kVolumeLevels - 1) == 1.0f);
    CHECK(app::level_gain(settings.level_gains, 200) == 1.0f); // past the last: the last
    for (u8 level = 1; level < app::kVolumeLevels; ++level) {
        CHECK(app::level_gain(settings.level_gains, level) >
              app::level_gain(settings.level_gains, level - 1));
    }

    Rig       rig;
    const f32 music = catalog().entry(catalog().find(asset_id("music.race"))).volume;
    rig.sound.update(title());
    mix(rig.mixer, audio::kSampleRate);
    for (u8 level = 0; level < app::kVolumeLevels; ++level) {
        CAPTURE(level);
        rig.sound.set_music_level(level);
        rig.sound.set_effects_level(level);
        rig.sound.update(title());
        mix(rig.mixer, audio::kSampleRate / 10);
        CHECK(rig.mixer.bus_gain(audio::Bus::Music) ==
              doctest::Approx(music * settings.level_gains.at(level)));
        CHECK(rig.mixer.bus_gain(audio::Bus::Effects) ==
              doctest::Approx(settings.level_gains.at(level)));
    }
    // The pause lowers the music from its level, not from the top.
    rig.sound.set_music_level(2);
    rig.sound.update(paused());
    mix(rig.mixer, audio::kSampleRate);
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) ==
          doctest::Approx(music * settings.level_gains[2] * settings.pause_music));
}

TEST_CASE("game sound: the effects' trial plays one short sound, none at level 0") {
    Rig rig;
    rig.sound.update(title());
    const usize playing = rig.mixer.playing_count();
    rig.sound.set_effects_level(2);
    rig.sound.play_trial();
    CHECK(rig.mixer.playing_count() == playing + 1);
    mix(rig.mixer, audio::kSampleRate);
    rig.sound.set_effects_level(0);
    const usize after = rig.mixer.playing_count();
    rig.sound.play_trial();
    CHECK(rig.mixer.playing_count() == after);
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

TEST_CASE("game sound: the engine, off by default; asked for, one voice started once") {
    CHECK(app::GameSoundSettings{}.engine == 0.0f); // removed by the user (decision 27)
    Rig rig{true, 0.2f};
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
    TestMixer mixer;
    GameSound silent{mixer, {.engine = 0.0f}};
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
    std::vector<f32> out(2 * usize{735}); // a frame at 60 fps
    const usize      before = testing::allocation_count();
    for (int i = 0; i < 600; ++i) {
        if (i % 40 == 0) {
            course.push(i % 80 == 0 ? sim::Command::Left : sim::Command::Right);
        }
        course.game().step(kStep);
        rig.sound.step(course.game());
        // Racing, then soaring (the afterburner's loop on), then paused.
        if (i % 100 < 25) {
            rig.sound.update(racing(i % 7 == 0));
        } else if (i % 100 < 50) {
            rig.sound.update(soaring(sim::Soar::Cruise, 1.0f));
        } else {
            rig.sound.update(paused());
        }
        // The frame's sound, as Output::pump mixes it.
        rig.mixer.mix(std::span(out).first(2 * usize{735}));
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

TEST_CASE("game sound: the real music at its planned level never needs the limiter") {
    // C17 decision 36: the music bus's margin is its own; the limiter is for
    // the rare peaks of music and effects together.
    platform::FileLoader files{std::string(G2T_SOURCE_DIR) + "assets/"};
    TestMixer            mixer;
    audio::SoundBank     bank(files, mixer, {.decode_budget = 0.05});
    for (int frame = 0; frame < 10'000 && !bank.settled(); ++frame) {
        files.update();
        bank.update();
    }
    REQUIRE(bank.settled());
    GameSound sound{mixer};
    sound.attach(*bank.catalog());
    const f32 level = bank.catalog()->entry(bank.find(asset_id("music.race"))).volume;
    CHECK(level == doctest::Approx(0.65f));
    // The menus, the crossfade to the race, the race, the chase: 30 s.
    const std::array<SoundScene, 3> scenes{title(), racing(), racing(true)};
    for (const SoundScene& scene : scenes) {
        sound.update(scene);
        for (int second = 0; second < 10; ++second) {
            mix(mixer, audio::kSampleRate);
            sound.update(scene);
        }
    }
    CHECK(mixer.bus_gain(audio::Bus::Music) == doctest::Approx(level));
    CHECK(mixer.take_limiter_low() == 1.0f);
}

TEST_CASE("game sound: the afterburner's loop, from the ignition to the landing") {
    Rig rig;
    rig.sound.update(racing());
    CHECK_FALSE(rig.mixer.is_playing(rig.sound.afterburner()));

    // Lit: one voice, looping, never restarted while it climbs, cruises and
    // comes down.
    rig.sound.update(soaring(sim::Soar::Rise, 0.0f));
    const audio::VoiceId voice = rig.sound.afterburner();
    REQUIRE(rig.mixer.is_playing(voice));
    const usize      playing = rig.mixer.playing_count();
    const std::array moves{
        std::pair{sim::Soar::Rise, 0.5f},
        std::pair{sim::Soar::Cruise, 1.0f},
        std::pair{sim::Soar::Fall, 0.4f},
    };
    for (const auto& [soar, share] : moves) {
        for (int i = 0; i < 30; ++i) {
            rig.sound.update(soaring(soar, share));
            mix(rig.mixer, 735);
        }
        CHECK(rig.sound.afterburner() == voice);
        CHECK(rig.mixer.is_playing(voice));
    }
    CHECK(rig.mixer.playing_count() <= playing);

    // Landed: it fades out, then frees its voice.
    rig.sound.update(racing());
    mix(rig.mixer, audio::kSampleRate);
    CHECK_FALSE(rig.mixer.is_playing(voice));
}

TEST_CASE("game sound: the afterburner's loop stops at a pause, a crash, the menus; resumes after "
          "the pause") {
    Rig rig;
    rig.sound.update(soaring(sim::Soar::Cruise, 1.0f));
    REQUIRE(rig.mixer.is_playing(rig.sound.afterburner()));

    // Paused: out; the game back (after the countdown): in again.
    SoundScene pause = paused();
    pause.soar       = sim::Soar::Cruise;
    pause.soar_share = 1.0f;
    rig.sound.update(pause);
    mix(rig.mixer, audio::kSampleRate);
    CHECK(rig.mixer.playing_count() == 0);
    SoundScene countdown = pause;
    countdown.screen     = GameScreen::Countdown;
    countdown.previous   = GameScreen::Pause;
    rig.sound.update(countdown);
    mix(rig.mixer, 1'000);
    CHECK_FALSE(rig.mixer.is_playing(rig.sound.afterburner()));
    rig.sound.update(soaring(sim::Soar::Cruise, 1.0f));
    REQUIRE(rig.mixer.is_playing(rig.sound.afterburner()));

    // A crash up there (a debug one): out at once.
    SoundScene crash = soaring(sim::Soar::Cruise, 1.0f);
    crash.phase      = rules::Phase::Crashing;
    rig.sound.update(crash);
    mix(rig.mixer, audio::kSampleRate / 2);
    CHECK_FALSE(rig.mixer.is_playing(rig.sound.afterburner()));

    // Back to the menus in mid-flight (abandoned from the pause).
    rig.sound.update(soaring(sim::Soar::Rise, 0.3f));
    REQUIRE(rig.mixer.is_playing(rig.sound.afterburner()));
    SoundScene menus = title();
    menus.soar       = sim::Soar::Rise;
    rig.sound.update(menus);
    mix(rig.mixer, audio::kSampleRate);
    CHECK_FALSE(rig.mixer.is_playing(rig.sound.afterburner()));

    // The effects switched off: out too.
    rig.sound.update(soaring(sim::Soar::Cruise, 1.0f));
    REQUIRE(rig.mixer.is_playing(rig.sound.afterburner()));
    rig.sound.set_effects_level(0);
    rig.sound.update(soaring(sim::Soar::Cruise, 1.0f));
    mix(rig.mixer, audio::kSampleRate);
    CHECK_FALSE(rig.mixer.is_playing(rig.sound.afterburner()));
}

TEST_CASE("game sound: a real afterburner plays its loop for as long as it flies the plane") {
    Rig    rig;
    Course course{world::power_up_bit(world::PowerUp::Afterburner)};
    course.push(sim::Command::Action);
    bool heard  = false;
    bool landed = false;
    for (int i = 0; i < 60 * 40 && !landed; ++i) {
        course.game().step(kStep);
        rig.sound.step(course.game());
        const SoundScene scene = scene_of(course.game());
        rig.sound.update(scene);
        mix(rig.mixer, 735);
        const bool up = scene.soar != sim::Soar::None;
        heard         = heard || up;
        // Every frame it soars, the loop plays (from the first).
        CHECK(rig.mixer.is_playing(rig.sound.afterburner()) == up);
        landed = heard && !up;
    }
    CHECK(heard);
    CHECK(landed);
}

TEST_CASE("game sound: a super-jump plays its own sound, a plain jump the usual one") {
    // A mixer with every sound but one of the two jumps: a voice tells
    // which one the jump asked for.
    const auto jumps = [](world::PowerUps bonus, std::string_view without) {
        TestMixer mixer;
        GameSound sound{mixer};
        load(mixer, true, without);
        sound.attach(catalog());
        Course course{bonus};
        course.push(sim::Command::Action);
        for (int i = 0; i < 30; ++i) {
            course.game().step(kStep);
        }
        course.push(sim::Command::Up);
        course.game().step(kStep);
        REQUIRE(course.game().events().view().size() >= 1);
        sound.step(course.game());
        return mixer.playing_count();
    };
    const world::PowerUps super = world::power_up_bit(world::PowerUp::SuperJump);
    CHECK(jumps(0, "sfx.super-jump") == 1);
    CHECK(jumps(0, "sfx.jump") == 0);
    CHECK(jumps(super, "sfx.jump") == 1);
    CHECK(jumps(super, "sfx.super-jump") == 1); // the plain one, if its own failed
}

TEST_CASE("game flow: the settings open from the title; a slider set stays as left; the credits "
          "open from them") {
    Course         course;
    app::GameFlow  flow{{}};
    app::Interface interface;
    interface.create(testing::game_font().font);
    rules::Game&      game   = course.game();
    const ui::Screen& screen = testing::portrait;
    const auto        frame  = [&] {
        flow.update(1.0f / 60.0f, game.state().time, game);
        static_cast<void>(interface.build(flow.flow(), game, {}, 1.0f, screen, {}));
    };
    const auto tap = [&](Vec2 at) {
        static_cast<void>(flow.route(testing::touch(screen, input::EventType::PointerDown, at),
                                     game.state().time, &interface, game));
        static_cast<void>(flow.route(testing::touch(screen, input::EventType::PointerUp, at),
                                     game.state().time, &interface, game));
    };
    const auto escape = [&] {
        static_cast<void>(flow.route({.type = input::EventType::KeyDown, .key = input::Key::Escape},
                                     game.state().time, &interface, game));
    };
    frame();
    // The title's round button: the settings, a click.
    // (The layouts, from screens like the interface's: it does not show them.)
    view::TitleScreen title{testing::game_font().font};
    title.update(GameScreen::Title, GameScreen::Title, {}, 1.0f);
    title.build(screen);
    tap(title.layout().settings.center());
    CHECK(flow.flow().screen() == GameScreen::Settings);
    CHECK(flow.take_presses() == 1);
    CHECK(flow.shot(game) == view::CameraShot::Title);
    frame();
    frame();
    // The music's slider at its left end: level 0, no click (the level is
    // heard by itself); the effects' let go: a trial; the game did not start.
    view::SettingsScreen settings{testing::game_font().font};
    settings.update(GameScreen::Settings, GameScreen::Title, 1.0f);
    settings.build(screen);
    tap({settings.layout().notches[0].x, settings.layout().tracks[0].center().y});
    CHECK(interface.settings() == view::SettingsValues{.music = 0});
    CHECK(flow.take_presses() == 0);
    CHECK_FALSE(interface.take_trial());
    tap({settings.layout().notches[1].x, settings.layout().tracks[1].center().y});
    CHECK(interface.settings().effects == 0);
    CHECK(interface.take_trial());
    CHECK_FALSE(interface.take_trial()); // once
    CHECK(game.state().phase == rules::Phase::Ready);
    // « Crédits »: their screen, a click; Escape: back to the settings.
    tap(settings.layout().credits.center());
    CHECK(flow.flow().screen() == GameScreen::Credits);
    CHECK(flow.take_presses() == 1);
    CHECK(flow.shot(game) == view::CameraShot::Title); // the camera stays on the title's shot
    frame();
    escape();
    CHECK(flow.flow().screen() == GameScreen::Settings);
    frame();
    // Escape: back to the title, the levels as they were left.
    escape();
    CHECK(flow.flow().screen() == GameScreen::Title);
    CHECK(interface.settings() == view::SettingsValues{.music = 0, .effects = 0});
}

TEST_CASE("game sound: the celebrations' cues play their sounds; the music dips under a series' "
          "fanfare (C37)") {
    Rig rig;
    rig.sound.update(title());
    mix(rig.mixer, 60'000);
    const f32 level = rig.mixer.bus_gain(audio::Bus::Music);
    REQUIRE(level > 0.0f);

    // Each cheer, one sound each.
    const std::array<view::Cue, 6> cues{
        view::Cue{.cheer = view::Cheer::Tally, .pitch = 1.5f},
        view::Cue{.cheer = view::Cheer::Coin},
        view::Cue{.cheer = view::Cheer::Mission},
        view::Cue{.cheer = view::Cheer::Record},
        view::Cue{.cheer = view::Cheer::Reward},
        view::Cue{.cheer = view::Cheer::Series},
    };
    SoundScene over{
        .screen   = GameScreen::Over,
        .previous = GameScreen::Flying,
        .phase    = rules::Phase::Over,
    };
    over.screen_time   = 2.4f;
    over.cues          = cues;
    const usize before = rig.mixer.playing_count();
    rig.sound.update(over);
    CHECK(rig.mixer.playing_count() == before + cues.size());

    // The fanfare: the music dips, then comes back up.
    over.cues = {};
    over.screen_time += 0.5f;
    rig.sound.update(over);
    mix(rig.mixer, 20'000);
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) ==
          doctest::Approx(level * app::GameSoundSettings{}.series_music));
    over.screen_time += 1.0f;
    rig.sound.update(over);
    mix(rig.mixer, 60'000);
    CHECK(rig.mixer.bus_gain(audio::Bus::Music) == doctest::Approx(level));

    // At effects level 0, none plays.
    rig.sound.set_effects_level(0);
    mix(rig.mixer, 3 * audio::kSampleRate);
    const usize after = rig.mixer.playing_count();
    over.cues         = cues;
    rig.sound.update(over);
    CHECK(rig.mixer.playing_count() == after);
}
