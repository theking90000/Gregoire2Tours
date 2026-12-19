#include <g2t/core/fixed_step.hpp>
#include <g2t/progress/progress.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/save/documents.hpp>
#include <g2t/world/world.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/save_data.hpp>
#include <support/world_data.hpp>

#include <cmath>
#include <limits>
#include <optional>
#include <string>

// The player's progression (C14 T1): a finished game and its changes to the
// profile, what the profile shows, the sound switches of the settings.

using namespace g2t;
using progress::FinishedGame;
namespace keys = progress::keys;
using rules::Ending;
using rules::Phase;

namespace {

constexpr std::string_view kDevice = "0123456789abcdef";
constexpr std::string_view kOther  = "fedcba9876543210";

[[nodiscard]] rules::GameState flying(u32 game = 0) {
    rules::GameState state;
    state.game  = game;
    state.phase = Phase::Flying;
    return state;
}

[[nodiscard]] rules::GameState with(rules::GameState state, f64 distance, f64 points, u32 coins,
                                    world::ObstacleTypes met = 0) {
    state.score.distance = distance;
    state.score.earned   = points;
    state.coins          = coins;
    state.met            = met;
    return state;
}

// The game found, or a failed test.
[[nodiscard]] FinishedGame found(const std::optional<FinishedGame>& game) {
    REQUIRE(game.has_value());
    return game.value_or(FinishedGame{});
}

constexpr world::ObstacleTypes kCraneAndMast =
    world::type_bit(world::ObstacleType::Crane) | world::type_bit(world::ObstacleType::Mast);

// A game without take-off, nothing to run into: crash_now() ends it.
[[nodiscard]] rules::RulesSettings without_takeoff() noexcept {
    rules::RulesSettings settings;
    settings.takeoff_time = 0.0;
    return settings;
}

} // namespace

TEST_CASE("a crash finishes the game once, with what it holds after the step") {
    const rules::GameState before = with(flying(), 1200.4, 120.04, 9, kCraneAndMast);
    rules::GameState       after  = before;
    after.phase                   = Phase::Crashing;
    after.ending                  = Ending::Crash;
    after.coins                   = 10; // taken in the step that crashed

    const FinishedGame game = found(progress::finished(before, after));
    CHECK(game.score == 120);
    CHECK(game.distance == 1200);
    CHECK(game.coins == 10);
    CHECK_FALSE(game.abandoned);
    CHECK(game.met == kCraneAndMast);

    // The crash plays out, the game is over, played again: counted already.
    const rules::GameState crashing = after;
    rules::GameState       over     = after;
    over.phase                      = Phase::Over;
    CHECK_FALSE(progress::finished(crashing, crashing));
    CHECK_FALSE(progress::finished(crashing, over));
    rules::GameState next;
    next.game = 1;
    CHECK_FALSE(progress::finished(over, next));
    // The jets' capture ends it just as well.
    rules::GameState captured = after;
    captured.ending           = Ending::Bumps;
    CHECK(progress::finished(before, captured));
}

TEST_CASE("an abandoned game counts, unless it never flew or had ended") {
    rules::GameState next;
    next.game = 1;

    const rules::GameState flown = with(flying(), 800.0, 80.0, 4);
    const FinishedGame     game  = found(progress::finished(flown, next));
    CHECK(game.abandoned);
    CHECK(game.distance == 800);
    CHECK(game.coins == 4);

    rules::GameState paused_in_crash = flown;
    paused_in_crash.phase            = Phase::Crashing;
    paused_in_crash.ending           = Ending::Crash; // counted at the crash
    CHECK_FALSE(progress::finished(paused_in_crash, next));

    rules::GameState taking_off = flown;
    taking_off.phase            = Phase::TakingOff;
    CHECK_FALSE(progress::finished(taking_off, next));
    const rules::GameState ready;
    CHECK_FALSE(progress::finished(ready, next));
}

TEST_CASE("a real game: its crash, then an abandoned one") {
    rules::Game game(3, {.start_speed = 200.0f, .top_speed = 200.0f}, sim::Environment{},
                     sim::CollisionSettings{}, without_takeoff());
    std::optional<FinishedGame> last;
    const auto                  step = [&] {
        game.step(kStep);
        if (const auto finished = progress::finished(game.previous(), game.state())) {
            CHECK_FALSE(last); // once
            last = finished;
        }
    };
    REQUIRE(game.push({.command = sim::Command::Action, .time = game.state().time}));
    for (int i = 0; i < 120; ++i) {
        step();
    }
    CHECK_FALSE(last);
    game.crash_now();
    step();
    const FinishedGame crashed = found(last);
    CHECK_FALSE(crashed.abandoned);
    CHECK(crashed.distance > 300); // 2 s at 200 m/s
    CHECK(crashed.score == static_cast<u64>(std::round(game.state().score.points())));
    for (int i = 0; i < 200; ++i) { // the crash, the end screen
        step();
    }
    CHECK(game.state().phase == Phase::Over);
    last.reset();

    REQUIRE(game.push({.command = sim::Command::Action, .time = game.state().time}));
    step(); // a new game, ready
    REQUIRE(game.push({.command = sim::Command::Action, .time = game.state().time}));
    for (int i = 0; i < 60; ++i) {
        step();
    }
    CHECK_FALSE(last);
    REQUIRE(game.push({.command = sim::Command::Abandon, .time = game.state().time}));
    step();
    const FinishedGame abandoned = found(last);
    CHECK(abandoned.abandoned);
    CHECK(abandoned.distance > 150);
}

TEST_CASE("finishing a game never allocates") {
    const rules::GameState before = with(flying(), 1000.0, 100.0, 3);
    rules::GameState       after  = before;
    after.ending                  = Ending::Crash;
    const usize allocations       = testing::allocation_count();
    bool        any               = false;
    for (int i = 0; i < 100; ++i) {
        any = any || progress::finished(before, after).has_value();
    }
    CHECK(testing::allocation_count() == allocations);
    CHECK(any);
}

TEST_CASE("a finished game changes the records, the coins, the statistics and the types met") {
    save::Profile profile;
    CHECK(progress::standing(profile).best_score == 0);
    CHECK(progress::standing(profile).coins == 0);

    const progress::Outcome first = progress::record(
        profile, kDevice,
        {.score = 1825, .distance = 18250, .coins = 42, .abandoned = false, .met = kCraneAndMast});
    CHECK(first.first_game);
    CHECK(first.new_best);
    CHECK(first.previous_best == 0);

    const progress::Outcome second = progress::record(
        profile, kDevice, {.score = 900, .distance = 9000, .coins = 8, .abandoned = true});
    CHECK_FALSE(second.first_game);
    CHECK_FALSE(second.new_best);
    CHECK(second.previous_best == 1825);

    const progress::Outcome third =
        progress::record(profile, kDevice, {.score = 2000, .distance = 15000, .coins = 0});
    CHECK(third.new_best);
    CHECK(third.previous_best == 1825);

    CHECK(profile.best_of(keys::kBestScore) == 2000);
    CHECK(profile.best_of(keys::kBestDistance) == 18250);
    CHECK(profile.total(keys::kCoinsEarned) == 50);
    CHECK(profile.total(keys::kCoinsTaken) == 50);
    CHECK(profile.total(keys::kGames) == 3);
    CHECK(profile.total(keys::kDistance) == 42250);
    CHECK(profile.total(keys::kCrashes) == 2); // the abandoned one is not
    CHECK(profile.has(keys::kMetObstacles, "crane"));
    CHECK(profile.has(keys::kMetObstacles, "mast"));
    CHECK(progress::met_types(profile) == kCraneAndMast);

    const progress::Standing standing = progress::standing(profile);
    CHECK(standing.best_score == 2000);
    CHECK(standing.best_distance == 18250);
    CHECK(standing.coins == 50);
    CHECK(standing.games == 3);

    // Equal to the record is no new one; nothing scored never is.
    CHECK_FALSE(progress::record(profile, kDevice, {.score = 2000}).new_best);
    save::Profile empty;
    CHECK_FALSE(progress::record(empty, kDevice, {.score = 0}).new_best);
}

TEST_CASE("the sample save shows its record and its balance") {
    const auto loaded = save::read_profile(testing::test_data("save/profile.v1.json"));
    REQUIRE(loaded);
    const progress::Standing standing = progress::standing(loaded->content);
    CHECK(standing.best_score == 18250);
    CHECK(standing.best_distance == 5320);
    CHECK(standing.coins == 700); // 1500 earned, 800 spent
    CHECK(progress::met_types(loaded->content) == 0);

    // A game on top of it: its record stands, the coins add up.
    save::Profile           profile = loaded->content;
    const progress::Outcome outcome =
        progress::record(profile, testing::kSampleDevice, {.score = 1000, .coins = 25});
    CHECK_FALSE(outcome.new_best);
    CHECK(outcome.previous_best == 18250);
    CHECK(progress::standing(profile).coins == 725);
    // Written and read back, the same.
    const auto again = save::read_profile(save::write_profile(profile, testing::sample_info()));
    REQUIRE(again);
    CHECK(again->content == profile);
}

TEST_CASE("the balance never goes below zero, and types of a newer game are left out") {
    const auto loaded = save::read_profile(R"({
        "document": "profile", "version": 1, "device": "0123456789abcdef",
        "revision": 1, "saved_at": "2026-12-14T18:03:27Z",
        "counters": { "coins_earned": { "0123456789abcdef": 5 },
                      "coins_spent": { "0123456789abcdef": 9 } },
        "sets": { "met_obstacles": [ "crane", "future-blimp" ] }
    })");
    REQUIRE(loaded);
    CHECK(progress::standing(loaded->content).coins == 0);
    CHECK(progress::met_types(loaded->content) == world::type_bit(world::ObstacleType::Crane));
    CHECK(loaded->content.has(keys::kMetObstacles, "future-blimp")); // kept, merged later
}

TEST_CASE("two devices' profiles merge without losing a game") {
    save::Profile here;
    save::Profile there;
    static_cast<void>(progress::record(here, kDevice,
                                       {
                                           .score    = 500,
                                           .distance = 5000,
                                           .coins    = 10,
                                           .met      = world::type_bit(world::ObstacleType::Crane),
                                       }));
    static_cast<void>(progress::record(there, kOther,
                                       {
                                           .score    = 700,
                                           .distance = 4000,
                                           .coins    = 6,
                                           .met      = world::type_bit(world::ObstacleType::Mast),
                                       }));
    static_cast<void>(progress::record(there, kOther, {.score = 100, .distance = 900, .coins = 1}));
    there.counters[std::string(keys::kCoinsSpent)].add(kOther, 4);

    const save::Profile merged = save::merge(here, there);
    CHECK(merged == save::merge(there, here));
    const progress::Standing standing = progress::standing(merged);
    CHECK(standing.best_score == 700);
    CHECK(standing.best_distance == 5000);
    CHECK(standing.coins == 13); // 17 earned, 4 spent
    CHECK(standing.games == 3);
    CHECK(merged.total(keys::kDistance) == 9900);
    CHECK(progress::met_types(merged) == kCraneAndMast);
    // Merged again with either side: nothing counted twice.
    CHECK(save::merge(merged, there) == merged);
}

TEST_CASE("the settings: the top volumes and Auto when absent, changed only when they differ") {
    using progress::PlayerSettings;
    using progress::QualityChoice;
    save::Settings settings;
    CHECK(progress::player_settings(settings) == PlayerSettings{});
    CHECK(PlayerSettings{}.music == progress::kTopVolume);
    CHECK(PlayerSettings{}.quality == QualityChoice::Auto);
    CHECK_FALSE(progress::settings_differ(settings, {}));
    CHECK_FALSE(progress::set_player_settings(settings, {}));
    CHECK(settings.values.empty()); // nothing to write

    const PlayerSettings mine{.music = 2, .effects = 0, .quality = QualityChoice::Medium};
    CHECK(progress::settings_differ(settings, mine));
    CHECK(progress::set_player_settings(settings, mine));
    CHECK(progress::player_settings(settings) == mine);
    CHECK_FALSE(progress::settings_differ(settings, mine));
    CHECK_FALSE(progress::set_player_settings(settings, mine));
    CHECK(settings.number(keys::kMusicLevel) == 2);
    CHECK(settings.number(keys::kEffectsLevel) == 0);
    CHECK(settings.word(keys::kQuality) == "medium");

    // Through the document's text and back (a relaunch).
    const auto read = save::read_settings(save::write_settings(settings, testing::sample_info()));
    REQUIRE(read);
    CHECK(progress::player_settings(read->content) == mine);
}

TEST_CASE("the settings: the old switches become levels, and go once the levels are written") {
    using progress::PlayerSettings;
    // The sample of C14: music on, effects off, quality "high".
    save::Settings       settings = testing::sample_settings();
    const PlayerSettings old      = progress::player_settings(settings);
    CHECK(old == PlayerSettings{.music   = progress::kTopVolume,
                                .effects = 0,
                                .quality = progress::QualityChoice::High});
    // Nothing changed by the player, yet the old keys must go.
    CHECK(progress::settings_differ(settings, old));
    CHECK(progress::set_player_settings(settings, old));
    CHECK_FALSE(settings.has(keys::kMusic));
    CHECK_FALSE(settings.has(keys::kEffects));
    CHECK(settings.number(keys::kMusicLevel) == progress::kTopVolume);
    CHECK(settings.number(keys::kEffectsLevel) == 0);
    CHECK(progress::player_settings(settings) == old);
    CHECK_FALSE(progress::settings_differ(settings, old));

    // The levels win over a switch left beside them.
    settings.set(keys::kMusic, false);
    CHECK(progress::player_settings(settings).music == progress::kTopVolume);
}

TEST_CASE("the settings: a broken value is the old switch's, or the default") {
    save::Settings settings;
    settings.set(keys::kMusicLevel, i64{9});                // out of bounds
    settings.set(keys::kEffectsLevel, std::string("loud")); // not a number
    settings.set(keys::kQuality, std::string("ultra"));     // not a known word
    CHECK(progress::player_settings(settings) == progress::PlayerSettings{});
    settings.set(keys::kMusicLevel, i64{-1});
    settings.set(keys::kMusic, false);
    settings.set(keys::kEffectsLevel, 2.5);           // not whole
    settings.set(keys::kEffects, std::string("off")); // not a switch: the top
    const progress::PlayerSettings read = progress::player_settings(settings);
    CHECK(read.music == 0);
    CHECK(read.effects == progress::kTopVolume);
    CHECK(read.quality == progress::QualityChoice::Auto);
    for (const auto quality : progress::kQualityChoices) {
        CHECK(progress::parse_quality_choice(progress::name(quality)) == quality);
    }
}

TEST_CASE("the types a game met are known to the next games (decision 5)") {
    const world::SegmentLibrary library = testing::game_library();
    const sim::FlightSettings   flight{.start_speed = 200.0f, .top_speed = 200.0f};
    world::World world(library, testing::game_shapes().table, flight, world::WorldSettings{});
    const auto   crane = world::type_bit(world::ObstacleType::Crane);
    world.set_known_types(crane); // from the save
    rules::RulesSettings settings = without_takeoff();
    settings.invincible           = true; // flies through all
    rules::Game game(5, flight, world, {.plane_box = testing::game_shapes().plane_box}, settings);
    CHECK(world.known_types() == crane);

    REQUIRE(game.push({.command = sim::Command::Action, .time = game.state().time}));
    for (int i = 0; i < 1200 && game.state().met == 0; ++i) {
        game.step(kStep);
    }
    const world::ObstacleTypes met = game.state().met;
    REQUIRE(met != 0);
    CHECK(met == world.met_types());
    REQUIRE(game.push({.command = sim::Command::Abandon, .time = game.state().time}));
    game.step(kStep);
    CHECK(game.previous().met == met); // for the progression
    CHECK(game.state().met == 0);
    CHECK(world.known_types() == (crane | met));
}

TEST_CASE("leaving the game counts the game under way, once it has taken off") {
    const FinishedGame game = found(progress::left(with(flying(), 640.0, 64.0, 5)));
    CHECK(game.abandoned);
    CHECK(game.distance == 640);
    CHECK(game.coins == 5);

    rules::GameState taking_off = flying();
    taking_off.phase            = Phase::TakingOff;
    CHECK_FALSE(progress::left(taking_off));
    CHECK_FALSE(progress::left(rules::GameState{})); // on the runway
    rules::GameState ended = flying();
    ended.phase            = Phase::Crashing;
    ended.ending           = Ending::Crash; // counted at the crash
    CHECK_FALSE(progress::left(ended));
    ended.phase = Phase::Over;
    CHECK_FALSE(progress::left(ended));
}

TEST_CASE("numbers far too large are kept at the largest record, never wrapped") {
    save::Profile           profile;
    constexpr u64           kHuge = std::numeric_limits<u64>::max();
    constexpr u64           kTop  = static_cast<u64>(std::numeric_limits<i64>::max());
    const FinishedGame      game{.score = kHuge, .distance = kHuge, .coins = 3};
    const progress::Outcome outcome = progress::record(profile, kDevice, game);
    CHECK(outcome.new_best);
    CHECK(profile.best_of(keys::kBestScore) == std::numeric_limits<i64>::max());
    const progress::Standing standing = progress::standing(profile);
    CHECK(standing.best_score == kTop);
    CHECK(standing.best_distance == kTop);
    // As high again: not a new record (the record is not above itself).
    const progress::Outcome again = progress::record(profile, kDevice, game);
    CHECK_FALSE(again.new_best);
    CHECK(again.previous_best == kTop);
    CHECK(progress::standing(profile).coins == 6);
    CHECK(progress::standing(profile).games == 2);
    CHECK(profile.total(keys::kDistance) == kHuge); // the statistics stop there too
}

TEST_CASE("progress: --coins= sets the balance, up or down, whatever was earned and spent") {
    save::Profile profile;
    progress::set_balance(profile, "a", 5000);
    CHECK(progress::standing(profile).coins == 5000);
    progress::set_balance(profile, "a", 1200);
    CHECK(progress::standing(profile).coins == 1200);
    CHECK(profile.total(progress::keys::kCoinsEarned) == 5000);
    progress::set_balance(profile, "a", 1200); // nothing to change
    CHECK(profile.total(progress::keys::kCoinsSpent) == 3800);
    // More spent than earned (two devices merged): still exactly.
    profile.counters[std::string(progress::keys::kCoinsSpent)].add("b", 9000);
    REQUIRE(progress::standing(profile).coins == 0);
    progress::set_balance(profile, "a", 700);
    CHECK(progress::standing(profile).coins == 700);
    progress::set_balance(profile, "a", 0);
    CHECK(progress::standing(profile).coins == 0);
}
