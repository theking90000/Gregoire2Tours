#include <g2t/core/fixed_step.hpp>
#include <g2t/platform/storage.hpp>
#include <g2t/progress/missions.hpp>
#include <g2t/progress/progress.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/save/saves.hpp>

#include "game_missions.hpp"
#include "game_shop.hpp"
#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/shop_data.hpp>
#include <support/world_data.hpp>

#include <cstring>
#include <memory>
#include <set>
#include <span>
#include <string>
#include <utility>
#include <vector>

// The missions' link to the app (C31): the book read, the missions'
// screen showing the save, the daily challenge of the day; in game (T5):
// the missions counted after each step, a series ended giving the next game
// its multiplier, the challenge's world and its coins once a day, the pause's
// and the end's lines, the banner's texts; a read-only profile counting in
// memory.

using namespace g2t;
using app::GameMissions;
namespace keys = progress::keys;

namespace {

[[nodiscard]] i64 fixed_clock() noexcept {
    return 1'797'271'407; // 2026-12-14T18:03:27Z
}

constexpr Day kDay{.year = 2026, .month = 12, .day = 19};

[[nodiscard]] const std::string& book_text() {
    static const std::string text = testing::game_asset("progress/missions.json");
    return text;
}

// A book whose first series a straight flight ends: two distances in flight,
// one game at its end; the second one out of reach.
constexpr std::string_view kEasyBook = R"({
  "version": 1, "multiplier_cap": 30, "coins_past_cap": 500,
  "drawn": {"from_series": 1, "step": 0.0, "most": 1.0},
  "series": [
    [{"id": "distance-100", "text": "Volez {n} en une partie", "count": "distance", "in": "game", "goal": 100},
     {"id": "clean-150", "text": "Volez {n} sans heurt", "count": "distance", "in": "game", "goal": 150, "clean": true},
     {"id": "games-1", "text": "Jouez {n}{e} partie{s}", "count": "games", "in": "total", "goal": 1}],
    [{"id": "coins-900", "text": "Ramassez {n} pièces en une partie", "count": "coins", "in": "game", "goal": 900},
     {"id": "jumps-90", "text": "Sautez {n} fois en une partie", "count": "jumps", "in": "game", "goal": 90},
     {"id": "games-50", "text": "Jouez {n} parties", "count": "games", "in": "total", "goal": 50}]
  ],
  "challenge": {"reward": 250, "goals": [
     {"id": "day-distance", "text": "Volez {n} en une partie", "count": "distance", "in": "game", "goal": 300}]}
})";

constexpr sim::FlightSettings kSteady{.start_speed = 200.0f, .top_speed = 200.0f};

[[nodiscard]] rules::RulesSettings without_takeoff() noexcept {
    rules::RulesSettings settings;
    settings.takeoff_time = 0.0;
    return settings;
}

// A game on flat ground without obstacles: it flies until crash_now().
[[nodiscard]] rules::Game flat_game() {
    return {3, kSteady, sim::Environment{}, sim::CollisionSettings{}, without_takeoff()};
}

// Steps `game` `steps` times, the missions after each.
void play(rules::Game& game, GameMissions& missions, int steps) {
    for (int i = 0; i < steps; ++i) {
        game.step(kStep);
        missions.step(game);
    }
}

void command(rules::Game& game, sim::Command command) {
    REQUIRE(game.push({.command = command, .time = game.state().time}));
}

// The game crashes; then « Rejouer » (the abandon and the take-off).
void crash(rules::Game& game, GameMissions& missions) {
    game.crash_now();
    play(game, missions, 1);
    REQUIRE(game.state().phase != rules::Phase::Flying);
}
void replay(rules::Game& game, GameMissions& missions) {
    command(game, sim::Command::Abandon);
    command(game, sim::Command::Action);
    play(game, missions, 1);
}

// The challenge's banners among the fresh ones (C37).
[[nodiscard]] usize challenge_banners(const GameMissions& missions) {
    usize count = 0;
    for (const view::BannerItem& item : missions.fresh()) {
        count += item.challenge ? 1u : 0u;
    }
    return count;
}

// What the pause shows now.
[[nodiscard]] view::PauseMissions paused(const GameMissions& missions) {
    const std::optional<view::PauseMissions> pause = missions.pause();
    REQUIRE(pause.has_value());
    return pause.value_or(view::PauseMissions{});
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

} // namespace

TEST_CASE("game missions: the screen shows the save's series, its missions and the day's "
          "challenge") {
    const std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    save::Saves                              saves(*storage, 42, fixed_clock);
    saves.load();
    GameMissions missions(saves, kDay);
    CHECK_FALSE(missions.frame().ready);
    CHECK(missions.multiplier() == 0);

    // Three series done, the first mission of the fourth too, its third (« au
    // total ») counted so far.
    const auto book = progress::MissionBook::parse(book_text(), "missions.json");
    REQUIRE(book.has_value());
    const progress::Series fourth  = book->series(4);
    save::Profile&         profile = saves.change_profile();
    for (const std::string_view series : {"1", "2", "3"}) {
        profile.sets[std::string(keys::kSeriesDone)].add(series);
    }
    profile.sets[std::string(keys::kMissionsDone)].add("4." + fourth.at(0).id);
    REQUIRE(fourth.at(2).scope == progress::Scope::Total);
    profile.counters[std::string(keys::kMissionCounter) + "4." + fourth.at(2).id].add(
        saves.device(), fourth.at(2).goal / 2);

    REQUIRE(missions.read(book_text()));
    const view::MissionsFrame frame = missions.frame();
    CHECK(frame.ready);
    CHECK(frame.series == 4);
    CHECK(frame.multiplier == 4);
    CHECK(missions.multiplier() == 4);
    CHECK(frame.cap == book->settings().multiplier_cap);
    CHECK(frame.coins_past_cap == book->settings().coins_past_cap);
    CHECK(frame.missions.at(0).done);
    CHECK(frame.missions.at(0).text == progress::describe(fourth.at(0)));
    CHECK_FALSE(frame.missions.at(1).done);
    CHECK(frame.missions.at(1).value == 0); // « en une partie »: from nothing between games
    CHECK(frame.missions.at(1).distance == (fourth.at(1).measure == progress::Measure::Distance));
    CHECK(frame.missions.at(2).value == fourth.at(2).goal / 2);
    CHECK(frame.missions.at(2).goal == fourth.at(2).goal);

    const progress::Challenge challenge = progress::challenge_of(*book, kDay);
    CHECK(missions.day() == kDay);
    CHECK(frame.challenge.day == kDay);
    CHECK(frame.challenge.text == challenge.text);
    CHECK(frame.challenge.reward == 250);
    CHECK_FALSE(frame.challenge.won);
    saves.change_profile().sets[std::string(keys::kChallengeDays)].add("2026-12-19");
    CHECK(missions.frame().challenge.won);
}

TEST_CASE("game missions: a book that cannot be read leaves the screen empty") {
    const std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    save::Saves                              saves(*storage, 42, fixed_clock);
    saves.load();
    GameMissions missions(saves, kDay);
    CHECK_FALSE(missions.read("{"));
    CHECK_FALSE(missions.ready());
    CHECK_FALSE(missions.frame().ready);
}

TEST_CASE("game missions: done in flight for the banner, a series ended gives the next game "
          "its multiplier (decision 7)") {
    const std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    save::Saves                              saves(*storage, 42, fixed_clock);
    saves.load();
    GameMissions missions(saves, kDay);
    REQUIRE(missions.read(kEasyBook));
    rules::Game game = flat_game();
    play(game, missions, 1);
    CHECK(game.state().score.multiplier == 1.0f);
    CHECK_FALSE(paused(missions).challenge.has_value()); // an ordinary game

    // 100 m, then 150 m: two missions done in flight, one at a time.
    command(game, sim::Command::Action);
    play(game, missions, 40); // 0.67 s at 200 m/s
    REQUIRE(missions.fresh().size() == 1);
    CHECK(missions.fresh()[0].text.view() == "Volez 100 m en une partie");
    missions.clear_fresh();
    play(game, missions, 30);
    REQUIRE(missions.fresh().size() == 1);
    CHECK(missions.fresh()[0].text.view() == "Volez 150 m sans heurt");
    missions.clear_fresh();
    const view::PauseMissions pause = paused(missions);
    CHECK(pause.series == 1);
    CHECK(pause.missions.at(0).done);
    CHECK(pause.missions.at(1).done);
    CHECK_FALSE(pause.missions.at(2).done);
    CHECK(pause.missions.at(2).value == 0);

    // No allocation while it flies.
    const usize allocations = testing::allocation_count();
    play(game, missions, 60);
    static_cast<void>(missions.pause());
    static_cast<void>(missions.over());
    CHECK(testing::allocation_count() == allocations);

    // The end: the third one, the series over; ×2 from the next game.
    crash(game, missions);
    CHECK(missions.fresh().empty()); // « au total »: done at the end, recalled by the end
    const view::OverMissions over = missions.over();
    CHECK(over.done_count == 3);
    CHECK(over.done.at(2) == "Jouez une partie");
    CHECK(over.series == 2);
    CHECK(over.coins == 0);
    CHECK(over.challenge == 0);
    CHECK(missions.multiplier() == 2);
    CHECK(missions.frame().series == 2);
    CHECK(game.state().score.multiplier == 1.0f); // the game ended keeps its
    replay(game, missions);
    CHECK(game.state().game == 1);
    CHECK(game.state().score.base == 2.0f);
    play(game, missions, 30);
    CHECK(game.state().score.multiplier == 2.0f);
    CHECK(game.state().score.points() ==
          doctest::Approx(game.state().score.distance * 0.1 * 2.0).epsilon(0.01));

    // An abandoned game is recorded too, as the next one begins.
    replay(game, missions);
    const view::OverMissions abandoned = missions.over();
    CHECK(abandoned.done_count == 0);
    CHECK(abandoned.series == 0);
    const save::Profile& profile = saves.profile();
    CHECK(profile.counters.contains(std::string(keys::kMissionCounter) + "2.games-50"));
}

TEST_CASE("game missions: the daily challenge plays the day's world and pays once a day") {
    const std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    save::Saves                              saves(*storage, 42, fixed_clock);
    saves.load();
    GameMissions missions(saves, kDay);
    REQUIRE(missions.read(kEasyBook));
    rules::Game game = flat_game();
    play(game, missions, 1);
    const u64 usual = game.state().seed;

    // « Jouer le défi »: the waiting game on the day's world.
    missions.launch(app::Launch::Challenge, game);
    CHECK(game.state().seed == progress::day_seed(kDay));
    CHECK(game.state().seed != usual);
    CHECK(game.state().game == 0);
    command(game, sim::Command::Action);
    play(game, missions, 30);
    CHECK(missions.challenge_game());
    REQUIRE(paused(missions).challenge.has_value());
    const view::MissionLine goal = paused(missions).challenge.value_or(view::MissionLine{});
    CHECK(goal.text == "Défi du jour : Volez 300 m en une partie");
    CHECK_FALSE(goal.done);
    CHECK(challenge_banners(missions) == 0);
    missions.clear_fresh();
    play(game, missions, 70);
    CHECK(paused(missions).challenge.value_or(view::MissionLine{}).done);
    // C37: its goal reached in flight, a banner of its own, once.
    REQUIRE(challenge_banners(missions) == 1);
    CHECK(missions.fresh().back().text.view() == "Volez 300 m en une partie");
    missions.clear_fresh();
    play(game, missions, 30);
    CHECK(challenge_banners(missions) == 0);
    const u64 before = progress::standing(saves.profile()).coins;
    crash(game, missions);
    CHECK(missions.over().challenge == 250);
    CHECK(progress::standing(saves.profile()).coins == before + 250);
    CHECK(progress::challenge_won(saves.profile(), kDay));
    CHECK(missions.frame().challenge.won);

    // « Rejouer » after it: the challenge again; won, it pays nothing more.
    missions.launch(app::Launch::Replay, game);
    replay(game, missions);
    CHECK(game.state().game == 1);
    CHECK(game.state().seed == progress::day_seed(kDay));
    CHECK(missions.challenge_game());
    missions.clear_fresh();
    play(game, missions, 120);
    CHECK(challenge_banners(missions) == 0); // won already: no banner, it pays nothing
    crash(game, missions);
    CHECK(missions.over().challenge == 0);
    CHECK(progress::standing(saves.profile()).coins == before + 250);

    // « Menu », then a tap on the title: an ordinary game, its usual world.
    command(game, sim::Command::Abandon);
    play(game, missions, 1);
    missions.launch(std::nullopt, game);
    CHECK(game.state().game == 2);
    CHECK(game.state().seed != progress::day_seed(kDay));
    CHECK_FALSE(missions.challenge_game());
    CHECK_FALSE(paused(missions).challenge.has_value());
    // An ordinary « Rejouer » changes nothing.
    command(game, sim::Command::Action);
    play(game, missions, 10);
    missions.launch(app::Launch::Replay, game);
    replay(game, missions);
    CHECK(game.state().game == 3);
    CHECK(game.state().seed != progress::day_seed(kDay));
}

TEST_CASE("game missions: a profile from a newer game is never written, the missions count in "
          "memory") {
    const std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    const std::string                        newer =
        R"({"document": "profile", "version": 99, "device": "0123456789abcdef",
        "revision": 3, "saved_at": "2026-12-14T18:03:27Z", "best": {"best_score": 500}})";
    REQUIRE(storage->write(save::Saves::kProfile, std::as_bytes(std::span(newer))));
    save::Saves saves(*storage, 42, fixed_clock);
    saves.load();
    REQUIRE(saves.profile_read_only());
    GameMissions missions(saves, kDay);
    REQUIRE(missions.read(kEasyBook));
    rules::Game game = flat_game();
    missions.launch(app::Launch::Challenge, game);
    command(game, sim::Command::Action);
    play(game, missions, 120);
    crash(game, missions);
    // The series ended and the challenge won, for this session.
    CHECK(missions.multiplier() == 2);
    CHECK(missions.over().series == 2);
    CHECK(missions.over().challenge == 250);
    replay(game, missions);
    CHECK(game.state().score.base == 2.0f);
    saves.flush();
    CHECK(stored(*storage, save::Saves::kProfile) == newer);
}

TEST_CASE("game missions: leaving in flight counts the game once") {
    const std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    save::Saves                              saves(*storage, 42, fixed_clock);
    saves.load();
    GameMissions missions(saves, kDay);
    REQUIRE(missions.read(kEasyBook));
    rules::Game game = flat_game();
    command(game, sim::Command::Action);
    play(game, missions, 60);
    missions.close(game);
    CHECK(missions.multiplier() == 2); // its three missions, the game counted
    missions.close(game);
    CHECK(missions.over().series == 2);
    // The game goes on after all (a page back from the cache): its end is
    // not counted again.
    crash(game, missions);
    CHECK(missions.over().series == 2);
    CHECK(missions.frame().series == 2);
}

namespace {

// Sample the actual planned route across the first crossing after a daily
// launch. Include segment choices, not just the initial runway.
using DailyRoute = std::vector<std::pair<usize, i32>>;

DailyRoute daily_route(world::World& route) {
    DailyRoute result;
    const auto until = route.planned_distance(120);
    u64        rank  = 0;
    for (f64 z = 0; z < until; z += 400) {
        route.advance(z);
        route.for_each_block([&](const world::Block& block) {
            if (block.rank == rank && block.start <= until) {
                result.emplace_back(block.biome, block.segment);
                ++rank;
            }
        });
    }
    REQUIRE_FALSE(result.empty());
    CHECK(result.front().first != result.back().first);
    return result;
}

} // namespace

TEST_CASE("game missions: both normal draws and the day's challenge select a playable biome") {
    const auto           library = testing::game_library();
    const auto&          shapes  = testing::game_shapes();
    world::WorldSettings settings;
    sim::FlightSettings  flight;
    REQUIRE(world::read_difficulty(testing::read_source_file("assets/world/difficulty.json"),
                                   "difficulty", flight, settings));
    settings.biomes = testing::playable_biomes(library);
    world::World route(library, shapes.table, flight, settings);
    const auto   storage = platform::make_memory_storage();
    save::Saves  saves(*storage, 42, fixed_clock);
    saves.load();
    // Adding another biome changes individual draws. Verify the real calendar,
    // from two different waiting games each day, without fixing a seed to a biome.
    std::set<usize> regular;
    std::set<usize> daily;
    for (u32 date = 1; date <= 31; ++date) {
        const Day    day{.year = 2026, .month = 12, .day = date};
        GameMissions missions(saves, day);
        REQUIRE(missions.read(book_text()));
        DailyRoute first;
        for (const auto seed : {date, date + 100}) {
            rules::Game game(seed, flight, route, {.plane_box = shapes.plane_box}, {});
            const usize usual = settings.starting_biome(seed);
            CHECK(route.runway().model == settings.biomes.at(usual).runway);
            regular.insert(usual);
            missions.launch(app::Launch::Challenge, game);
            const auto  planned   = progress::day_seed(day);
            const usize challenge = settings.starting_biome(planned);
            CHECK(game.state().seed == planned);
            CHECK(route.seed() == planned);
            CHECK(route.runway().model == settings.biomes.at(challenge).runway);
            const auto* start = route.block_at(0.0);
            REQUIRE(start != nullptr);
            CHECK(start->biome == challenge);
            daily.insert(challenge);
            if (first.empty()) {
                first = daily_route(route);
            } else {
                CHECK(daily_route(route) == first);
            }
        }
    }
    CHECK(regular.size() == settings.biomes.size());
    CHECK(daily.size() == settings.biomes.size());
}

TEST_CASE("shop: the saved offer matches a flight, a challenge and a replay (C43)") {
    const auto     storage   = platform::make_memory_storage();
    constexpr auto kBurn     = world::PowerUp::Afterburner;
    constexpr auto kBurnSlot = static_cast<usize>(kBurn);
    constexpr auto kMagnet   = world::PowerUp::Magnet;
    constexpr auto kSlot     = static_cast<usize>(kMagnet);
    {
        save::Saves saves(*storage, 42, fixed_clock);
        saves.load();
        progress::set_balance(saves.change_profile(), saves.device(), 900);
        app::GameShop shop(saves);
        CHECK(shop.frame().bonuses.at(kSlot).seconds == 20);
        CHECK(shop.frame().bonuses.at(kSlot).next_seconds == 22);
        shop.upgrade(kMagnet, 2);
        shop.upgrade(kMagnet, 2);
        CHECK(shop.frame().balance == 750);
        CHECK(shop.frame().bonuses.at(kSlot).price == 300);
        CHECK(shop.frame().bonuses.at(kSlot).next_seconds == 26);
        shop.upgrade(kMagnet, 3);
        CHECK(shop.frame().balance == 450);
        shop.upgrade(kBurn, 2);
        shop.upgrade(kBurn, 3);
        CHECK(shop.frame().balance == 0);
    }
    save::Saves saves(*storage, 42, fixed_clock);
    saves.load();
    const app::GameShop shop(saves);
    const auto          bonus = shop.frame().bonuses.at(kSlot);
    REQUIRE(bonus.level == 3);
    CHECK(bonus.seconds == 26);
    CHECK(bonus.next_seconds == 32);
    CHECK(shop.frame().balance == 0);
    const auto burn = shop.frame().bonuses.at(kBurnSlot);
    REQUIRE(burn.level == 3);
    CHECK(burn.seconds == 16);
    CHECK(burn.next_seconds == 18);
    CHECK(burn.price == 550);
    auto settings            = without_takeoff();
    settings.power_ups.start = world::power_up_bit(kMagnet) | world::power_up_bit(kBurn);
    rules::Game  game(3, kSteady, sim::Environment{}, sim::CollisionSettings{}, settings);
    GameMissions missions(saves, kDay);
    REQUIRE(missions.read(kEasyBook));
    for (auto launch : {app::Launch::Start, app::Launch::Challenge, app::Launch::Replay}) {
        game.set_power_up_levels(shop.levels());
        missions.launch(launch, game);
        if (launch == app::Launch::Replay) {
            replay(game, missions);
        } else {
            command(game, sim::Command::Action);
            play(game, missions, 1);
        }
        CHECK(missions.challenge_game() == (launch != app::Launch::Start));
        CHECK(game.settings().power_ups.duration(kMagnet) == bonus.seconds);
        CHECK(game.state().power_ups.at(kSlot) == doctest::Approx(bonus.seconds).epsilon(0.001));
        CHECK(game.settings().power_ups.duration(kBurn) == burn.seconds);
        CHECK(game.state().power_ups.at(kBurnSlot) == doctest::Approx(burn.seconds).epsilon(0.001));
        if (launch == app::Launch::Start) {
            command(game, sim::Command::Abandon);
            play(game, missions, 1);
        }
    }
}
