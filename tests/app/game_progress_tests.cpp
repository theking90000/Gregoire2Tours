#include <g2t/core/fixed_step.hpp>
#include <g2t/platform/storage.hpp>
#include <g2t/progress/progress.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/save/saves.hpp>
#include <g2t/world/world.hpp>

#include "game_progress.hpp"
#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/world_data.hpp>

#include <cstring>
#include <memory>
#include <span>
#include <string>

// The progression's link to the app (C14 T2): the switches kept, the games
// recorded, the types met given to the world, on a save in memory.

using namespace g2t;
using app::GameProgress;
namespace keys = progress::keys;

namespace {

[[nodiscard]] i64 fixed_clock() noexcept {
    return 1'797'271'407; // 2026-12-14T18:03:27Z
}

constexpr sim::FlightSettings kSteady{.start_speed = 200.0f, .top_speed = 200.0f};

[[nodiscard]] rules::RulesSettings without_takeoff() noexcept {
    rules::RulesSettings settings;
    settings.takeoff_time = 0.0;
    return settings;
}

// The document as the device holds it.
[[nodiscard]] std::string stored(const platform::Storage& storage, std::string_view name) {
    const auto bytes = storage.read(name);
    if (!bytes) {
        return {};
    }
    std::string text(bytes->size(), '\0');
    std::memcpy(text.data(), bytes->data(), bytes->size());
    return text;
}

// Steps `game` `steps` times, the progression after each.
void play(rules::Game& game, GameProgress& progress, int steps) {
    for (int i = 0; i < steps; ++i) {
        game.step(kStep);
        progress.step(game);
    }
}

void command(rules::Game& game, sim::Command command) {
    REQUIRE(game.push({.command = command, .time = game.state().time}));
}

} // namespace

TEST_CASE("the settings are read at start-up and written when changed") {
    const std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    {
        save::Saves saves(*storage, 42, fixed_clock);
        saves.load();
        GameProgress progress(saves);
        CHECK(progress.settings() == progress::PlayerSettings{});

        // Nothing changed: nothing to write, nothing allocated.
        const usize allocations = testing::allocation_count();
        for (int frame = 0; frame < 60; ++frame) {
            progress.keep_settings({});
        }
        CHECK(testing::allocation_count() == allocations);
        CHECK_FALSE(saves.pending());

        progress.keep_settings({.music = 0, .effects = 3});
        CHECK(saves.pending());
        saves.flush();
        CHECK_FALSE(saves.pending());
        CHECK(stored(*storage, save::Saves::kProfile).empty()); // the profile untouched
    }
    save::Saves saves(*storage, 7, fixed_clock); // a relaunch
    saves.load();
    const GameProgress progress(saves);
    CHECK(progress.settings() == progress::PlayerSettings{.music = 0, .effects = 3});
}

TEST_CASE("C17's switches are taken over, then written as levels once") {
    const std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    const std::string                        old =
        R"({"document": "settings", "version": 1, "device": "0123456789abcdef",
        "revision": 3, "saved_at": "2026-12-14T18:03:27Z", "values": {"music": false}})";
    REQUIRE(storage->write(save::Saves::kSettings, std::as_bytes(std::span(old))));
    {
        save::Saves saves(*storage, 42, fixed_clock);
        saves.load();
        GameProgress                   progress(saves);
        const progress::PlayerSettings settings = progress.settings();
        CHECK(settings == progress::PlayerSettings{.music = 0});
        progress.keep_settings(settings); // the first frame: the levels replace the switch
        CHECK(saves.pending());
        saves.flush();
        progress.keep_settings(settings);
        CHECK_FALSE(saves.pending());
    }
    const std::string text = stored(*storage, save::Saves::kSettings);
    CHECK(text.find("\"music_level\": 0") != std::string::npos);
    CHECK(text.find("\"music\"") == std::string::npos);
    save::Saves saves(*storage, 7, fixed_clock); // a relaunch
    saves.load();
    CHECK(GameProgress(saves).settings() == progress::PlayerSettings{.music = 0});
}

TEST_CASE("two simulated games end up in the profile, shown by --save-dump") {
    const std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    save::Saves                              saves(*storage, 42, fixed_clock);
    saves.load();
    GameProgress progress(saves);

    const world::SegmentLibrary library = testing::game_library();
    world::WorldSettings        settings;
    settings.presentations.enabled = true;
    settings.presentations.known   = world::type_bit(world::ObstacleType::Tower);
    world::World world(library, testing::game_shapes().table, kSteady, settings);
    progress.prepare(world);
    CHECK(world.known_types() == 0);
    rules::RulesSettings rules = without_takeoff();
    rules.invincible           = true; // ends by crash_now() or an abandon only
    rules::Game game(11, kSteady, world, {.plane_box = testing::game_shapes().plane_box}, rules);

    // The first: 20 s of flight, then a crash.
    command(game, sim::Command::Action);
    play(game, progress, 1200);
    CHECK_FALSE(progress.last());
    CHECK_FALSE(saves.pending());
    game.crash_now();
    play(game, progress, 1);
    REQUIRE(progress.last());
    const progress::Outcome first = progress.last().value_or(progress::Outcome{});
    CHECK(first.first_game);
    CHECK(first.new_best);
    CHECK(first.score > 0);
    CHECK(saves.pending());
    const world::ObstacleTypes met = game.state().met;
    CHECK(met != 0);

    // The crash, the end screen: nothing more recorded.
    play(game, progress, 200);
    CHECK(progress.standing().games == 1);

    // The second: played again, abandoned from the pause after 5 s.
    command(game, sim::Command::Action);
    play(game, progress, 1);
    command(game, sim::Command::Action);
    play(game, progress, 300);
    command(game, sim::Command::Pause);
    play(game, progress, 10);
    command(game, sim::Command::Abandon);
    play(game, progress, 1);
    const progress::Outcome second = progress.last().value_or(progress::Outcome{});
    CHECK_FALSE(second.first_game);
    CHECK_FALSE(second.new_best); // 5 s against 20 s
    CHECK(second.previous_best == first.score);

    const progress::Standing standing = progress.standing();
    CHECK(standing.games == 2);
    CHECK(standing.best_score == first.score);
    const save::Profile& profile = saves.profile();
    CHECK(profile.total(keys::kCrashes) == 1);
    CHECK(profile.total(keys::kDistance) > 4000);
    CHECK(standing.coins == profile.total(keys::kCoinsTaken));
    CHECK((progress::met_types(profile) & met) == met);

    // Written, and as --save-dump shows it (the log): the values are there.
    saves.flush();
    const std::string text = stored(*storage, save::Saves::kProfile);
    CHECK(text.find("\"best_score\": " + std::to_string(first.score)) != std::string::npos);
    CHECK(text.find("\"games\"") != std::string::npos);
    CHECK(text.find("\"met_obstacles\"") != std::string::npos);
    save::log_dump(*storage);

    // A relaunch: the types met go to the new world.
    save::Saves again(*storage, 42, fixed_clock);
    again.load();
    world::World next(library, testing::game_shapes().table, kSteady, settings);
    GameProgress(again).prepare(next);
    CHECK((next.known_types() & met) == met);
}

TEST_CASE("a profile from a newer game is never written over, the games still count") {
    const std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    const std::string                        newer =
        R"({"document": "profile", "version": 99, "device": "0123456789abcdef",
        "revision": 3, "saved_at": "2026-12-14T18:03:27Z", "best": {"best_score": 500}})";
    REQUIRE(storage->write(save::Saves::kProfile, std::as_bytes(std::span(newer))));
    save::Saves saves(*storage, 42, fixed_clock);
    saves.load();
    REQUIRE(saves.profile_read_only());
    GameProgress progress(saves);
    CHECK(progress.standing().best_score == 500);

    rules::Game game(3, kSteady, sim::Environment{}, sim::CollisionSettings{}, without_takeoff());
    command(game, sim::Command::Action);
    play(game, progress, 600);
    game.crash_now();
    play(game, progress, 1);
    CHECK(progress.standing().games == 1); // in memory, for this run
    saves.flush();
    CHECK(stored(*storage, save::Saves::kProfile) == newer);
}

TEST_CASE("leaving the game in flight counts it once; on the runway or in the background, not") {
    const std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    save::Saves                              saves(*storage, 42, fixed_clock);
    saves.load();
    GameProgress progress(saves);
    rules::Game  game(3, kSteady, sim::Environment{}, sim::CollisionSettings{}, without_takeoff());

    // On the runway: nothing flown, nothing counted.
    progress.close(game);
    CHECK_FALSE(progress.last());
    CHECK_FALSE(saves.pending());

    // In flight: abandoned, written at once; again (the signal twice), not.
    command(game, sim::Command::Action);
    play(game, progress, 300);
    progress.close(game);
    REQUIRE(progress.last());
    CHECK(progress.standing().games == 1);
    CHECK(saves.profile().total(keys::kCrashes) == 0);
    CHECK(saves.profile().total(keys::kDistance) > 900);
    saves.flush();
    CHECK(stored(*storage, save::Saves::kProfile).find("\"games\"") != std::string::npos);
    progress.close(game);
    CHECK(progress.standing().games == 1);

    // Back after all (the browser's cache): the same game flies on, its crash
    // is not counted again, nor allocates a frame that has nothing to count.
    play(game, progress, 60);
    const usize allocations = testing::allocation_count();
    play(game, progress, 60);
    progress.keep_settings(progress.settings());
    CHECK(testing::allocation_count() == allocations);
    game.crash_now();
    play(game, progress, 200);
    CHECK(progress.standing().games == 1);

    // The next game counts as usual.
    command(game, sim::Command::Action);
    play(game, progress, 1);
    command(game, sim::Command::Action);
    play(game, progress, 120);
    game.crash_now();
    play(game, progress, 1);
    CHECK(progress.standing().games == 2);
}

TEST_CASE("going to the background and back counts nothing: the game flies on") {
    const std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    save::Saves                              saves(*storage, 42, fixed_clock);
    saves.load();
    GameProgress progress(saves);
    rules::Game  game(3, kSteady, sim::Environment{}, sim::CollisionSettings{}, without_takeoff());
    command(game, sim::Command::Action);
    play(game, progress, 120);
    // Hidden: the app pauses (a focus loss) and flushes; nothing to count.
    command(game, sim::Command::Pause);
    play(game, progress, 30);
    saves.flush();
    CHECK_FALSE(progress.last());
    command(game, sim::Command::Resume);
    play(game, progress, 120);
    game.crash_now();
    play(game, progress, 1);
    CHECK(progress.standing().games == 1); // the crash, once
}

TEST_CASE("settings from a newer game: a setting changed holds for the run, never written") {
    const std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    const std::string                        newer =
        R"({"document": "settings", "version": 99, "device": "0123456789abcdef",
        "revision": 3, "saved_at": "2026-12-14T18:03:27Z", "values": {"music": false}})";
    REQUIRE(storage->write(save::Saves::kSettings, std::as_bytes(std::span(newer))));
    save::Saves saves(*storage, 42, fixed_clock);
    saves.load();
    REQUIRE(saves.settings_read_only());
    GameProgress progress(saves);
    CHECK(progress.settings() == progress::PlayerSettings{.music = 0});

    // Changed: kept in memory; the frames after it write nothing more.
    progress.keep_settings({});
    saves.update(10.0);
    CHECK_FALSE(saves.pending());
    const usize allocations = testing::allocation_count();
    for (int frame = 0; frame < 60; ++frame) {
        progress.keep_settings({});
    }
    CHECK(testing::allocation_count() == allocations);
    CHECK_FALSE(saves.pending());
    CHECK(progress.settings() == progress::PlayerSettings{});
    saves.flush();
    CHECK(stored(*storage, save::Saves::kSettings) == newer);
}

TEST_CASE("a damaged profile: set aside, the next game is a first game, written anew") {
    const std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    const std::string                        damaged = R"({"document": "profile", "vers)";
    REQUIRE(storage->write(save::Saves::kProfile, std::as_bytes(std::span(damaged))));
    save::Saves saves(*storage, 42, fixed_clock);
    saves.load();
    CHECK_FALSE(saves.profile_read_only());
    GameProgress progress(saves);
    CHECK(progress.standing().games == 0);

    rules::Game game(3, kSteady, sim::Environment{}, sim::CollisionSettings{}, without_takeoff());
    command(game, sim::Command::Action);
    play(game, progress, 300);
    game.crash_now();
    play(game, progress, 1);
    const progress::Outcome outcome = progress.last().value_or(progress::Outcome{});
    CHECK(outcome.first_game);
    CHECK(outcome.new_best);
    saves.flush();
    CHECK(stored(*storage, "profile.damaged.json") == damaged);
    CHECK(stored(*storage, save::Saves::kProfile).find("\"games\"") != std::string::npos);
}

TEST_CASE("ranking: only the step ending an unassisted flight returns a score") {
    const auto  storage = platform::make_memory_storage();
    save::Saves saves(*storage, 42, fixed_clock);
    saves.load();
    GameProgress progress(saves);
    rules::Game  game(3, kSteady, sim::Environment{}, sim::CollisionSettings{}, without_takeoff());
    game.set_score_base(2);
    command(game, sim::Command::Action);
    play(game, progress, 60);
    command(game, sim::Command::Pause);
    play(game, progress, 30);
    CHECK(game.simulation().current().play_time == doctest::Approx(1.0));
    SUBCASE("assisted") {
        progress.assisted();
        command(game, sim::Command::Resume);
        game.crash_now();
        game.step(kStep);
        CHECK_FALSE(progress.step(game));
    }
    SUBCASE("abandoned") {
        command(game, sim::Command::Abandon);
        game.step(kStep);
        CHECK_FALSE(progress.step(game));
    }
    SUBCASE("ended") {
        command(game, sim::Command::Resume);
        game.crash_now();
        game.step(kStep);
        const auto result = progress.step(game);
        CHECK((result && result->score == 41 && result->distance == 203));
        CHECK(game.state().score.base == 2);
        game.step(kStep);
        CHECK_FALSE(progress.step(game));
    }
    CHECK(progress.standing().games == 1);
}
