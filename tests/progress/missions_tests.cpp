#include <g2t/core/fixed_step.hpp>
#include <g2t/progress/missions.hpp>
#include <g2t/progress/progress.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/save/documents.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/save_data.hpp>
#include <support/shop_data.hpp>

#include <cmath>
#include <cstdlib>
#include <format>
#include <map>
#include <optional>
#include <set>
#include <string>

// The missions and the daily challenge (C31): the book of missions, a
// game's tally from the rules' events, the series and the multiplier kept in
// the profile, the day's world and goal.

using namespace g2t;
using progress::GameTally;
using progress::Measure;
using progress::Mission;
using progress::MissionBook;
using progress::MissionRun;
namespace keys = progress::keys;
using rules::Ending;
using rules::EventKind;
using rules::Phase;

namespace {

constexpr std::string_view kDevice = "0123456789abcdef";
constexpr std::string_view kOther  = "fedcba9876543210";

// A small book: three series, the hard ones from the second.
constexpr std::string_view kBook = R"({
  "version": 1, "multiplier_cap": 4, "coins_past_cap": 500,
  "drawn": {"from_series": 2, "step": 0.25, "most": 1.5},
  "series": [
    [{"id": "coins-30", "text": "Ramassez {n} pièces en une partie", "count": "coins", "in": "game", "goal": 30},
     {"id": "distance-3k", "text": "Volez {n} en une partie", "count": "distance", "in": "game", "goal": 3000},
     {"id": "games-3", "text": "Jouez {n} parties", "count": "games", "in": "total", "goal": 3}],
    [{"id": "jumps-4", "text": "Sautez {n} fois en une partie", "count": "jumps", "in": "game", "goal": 4},
     {"id": "magnet-1", "text": "Prenez {n} aimant{s}", "count": "power-ups", "in": "game", "goal": 1, "power_up": "magnet"},
     {"id": "coins-total-100", "text": "Ramassez {n} pièces au total", "count": "coins", "in": "total", "goal": 100}],
    [{"id": "clean-2k", "text": "Volez {n} sans heurt", "count": "distance", "in": "game", "goal": 2000, "clean": true},
     {"id": "escapes-1", "text": "Semez les chasseurs {n} fois", "count": "escapes", "in": "game", "goal": 1},
     {"id": "ducks-5", "text": "Baissez-vous {n} fois", "count": "ducks", "in": "game", "goal": 5}]
  ],
  "challenge": {"reward": 250, "goals": [
     {"id": "day-coins", "text": "Ramassez {n} pièces en une partie", "count": "coins", "in": "game", "goal": 50},
     {"id": "day-distance", "text": "Volez {n} en une partie", "count": "distance", "in": "game", "goal": 8000}]}
})";

[[nodiscard]] MissionBook book_of(std::string_view json) {
    auto book = MissionBook::parse(json, "missions.json");
    REQUIRE_MESSAGE(book.has_value(), (book ? std::string{} : book.error()));
    if (!book) {
        std::abort();
    }
    return std::move(*book);
}

[[nodiscard]] const MissionBook& small_book() {
    static const MissionBook book = book_of(kBook);
    return book;
}

[[nodiscard]] Mission mission_of(std::string_view text, Measure measure, u64 goal) {
    Mission mission;
    mission.text    = std::string(text);
    mission.measure = measure;
    mission.goal    = goal;
    return mission;
}

[[nodiscard]] std::string error_of(std::string_view json) {
    const auto book = MissionBook::parse(json, "missions.json");
    REQUIRE_FALSE(book.has_value());
    return book ? std::string{} : book.error();
}

// A game as the app plays it (T5): the rules' state and events after each
// step go to the run; a finished game is recorded in the profile, then the
// next missions are read.
struct Player {
    save::Profile                           profile;
    const MissionBook*                      book = &small_book();
    MissionRun                              run;
    rules::GameState                        state;
    rules::GameState                        previous;
    rules::Events                           events;
    std::optional<progress::MissionOutcome> last;
    progress::MissionSlots                  announced = 0;

    Player() { run.begin(progress::current_missions(profile, *book)); }

    // The last game's outcome, or a failed test.
    [[nodiscard]] progress::MissionOutcome outcome() const {
        REQUIRE(last.has_value());
        return last.value_or(progress::MissionOutcome{});
    }

    void record(const progress::FinishedGame& game) {
        const GameTally tally = progress::finished_tally(run.tally(), game);
        last = progress::record_missions(profile, kDevice, run.missions(), tally, book->settings());
        run.begin(progress::current_missions(profile, *book));
    }

    // One step: `change` the state, events added to the step.
    template <typename Change>
    void step(Change change) {
        previous = state;
        events.clear();
        change(state, events);
        const auto finished = progress::finished(previous, state);
        if (finished && finished->abandoned) {
            record(*finished);
        }
        announced |= run.step(state, events);
        if (finished && !finished->abandoned) {
            record(*finished);
        }
    }

    void take_off() {
        step([](rules::GameState& s, rules::Events&) { s.phase = Phase::Flying; });
    }
    void fly(f64 metres, u32 coins = 0) {
        step([&](rules::GameState& s, rules::Events&) {
            s.score.distance += metres;
            s.coins += coins;
        });
    }
    void event(EventKind kind, world::PowerUp power_up = world::PowerUp::Magnet) {
        step([&](rules::GameState&, rules::Events& e) {
            e.add({.kind = kind, .power_up = power_up});
        });
    }
    void bump() {
        step([](rules::GameState& s, rules::Events& e) {
            ++s.bumps;
            e.add({.kind = EventKind::Bump});
        });
    }
    void crash() {
        step([](rules::GameState& s, rules::Events& e) {
            s.phase  = Phase::Crashing;
            s.ending = Ending::Crash;
            e.add({.kind = EventKind::Crash, .ending = Ending::Crash});
        });
    }
    // The next game (« Rejouer », or an abandon when the game flies).
    void again() {
        step([](rules::GameState& s, rules::Events&) {
            const u32 next = s.game + 1;
            s              = rules::GameState{};
            s.game         = next;
        });
    }
};

} // namespace

TEST_CASE("missions: the game's book reads, its series in order") {
    const MissionBook book = book_of(testing::game_asset("progress/missions.json"));
    CHECK(book.settings().multiplier_cap == 30);
    CHECK(book.settings().coins_past_cap == 500);
    CHECK(book.settings().challenge_reward == 250);
    REQUIRE(book.written().size() >= 3);
    CHECK(progress::describe(book.written()[0][0]) == "Ramassez 30 pièces en une partie");
    CHECK(progress::describe(book.written()[2][2]) == "Prenez un aimant en une partie");
    CHECK(progress::describe(book.written()[4][1]) == "Semez les chasseurs une fois en une partie");
    CHECK(progress::describe(book.written()[5][1]) == "Prenez une postcombustion en une partie");
    std::set<std::string> ids;
    for (const progress::Series& series : book.written()) {
        for (const Mission& mission : series) {
            CHECK(ids.insert(mission.id).second);
        }
    }
    CHECK_FALSE(book.challenges().empty());
}

TEST_CASE("missions: a goal reads in the text, distances in m or km, plurals") {
    Mission mission = mission_of("Volez {n} en une partie", Measure::Distance, 800);
    CHECK(progress::describe(mission) == "Volez 800 m en une partie");
    mission.goal = 1500;
    CHECK(progress::describe(mission) == "Volez 1,5 km en une partie");
    mission.goal = 20'000;
    CHECK(progress::describe(mission) == "Volez 20 km en une partie");
    mission.goal = 1250;
    CHECK(progress::describe(mission) == "Volez 1,25 km en une partie");
    mission.goal = 1'200'000;
    CHECK(progress::describe(mission) == "Volez 1 200 km en une partie");
    Mission magnets = mission_of("Prenez {n} aimant{s}", Measure::PowerUps, 1);
    CHECK(progress::describe(magnets) == "Prenez un aimant");
    magnets.goal = 2;
    CHECK(progress::describe(magnets) == "Prenez 2 aimants");
    Mission escapes = mission_of("Semez les chasseurs {n}{e} fois", Measure::Escapes, 1);
    CHECK(progress::describe(escapes) == "Semez les chasseurs une fois");
    escapes.goal = 3;
    CHECK(progress::describe(escapes) == "Semez les chasseurs 3 fois");
    const Mission metre = mission_of("Volez {n}{e}", Measure::Distance, 1);
    CHECK(progress::describe(metre) == "Volez 1 m");
    const Mission coins = mission_of("{n} pièces", Measure::Coins, 12'500);
    CHECK(progress::describe(coins) == "12 500 pièces");
}

TEST_CASE("missions: a new profile is at series 1, ×1, nothing done") {
    const progress::Missions missions = progress::current_missions({}, small_book());
    CHECK(missions.series == 1);
    CHECK(missions.multiplier == 1);
    CHECK(missions.tasks[0].done_id == "1.coins-30");
    CHECK(missions.tasks[0].counter.empty());
    CHECK(missions.tasks[2].counter == "mission.1.games-3");
    CHECK(missions.tasks[1].text == "Volez 3 km en une partie");
    for (const progress::Task& task : missions.tasks) {
        CHECK_FALSE(task.done);
    }
}

TEST_CASE("missions: simulated games finish a series, and the multiplier survives the save") {
    Player player;
    player.take_off();
    player.fly(1000.0, 20);
    CHECK(player.announced == 0);
    CHECK(player.run.progress(0) == 20);
    player.fly(500.0, 10); // 30 coins: done in flight, at once (decision 7)
    CHECK(player.announced == 0b001);
    player.fly(1600.0); // 3,1 km
    CHECK(player.announced == 0b011);
    CHECK(player.run.progress(1) == 3000); // at most its goal
    player.fly(1000.0, 40);
    CHECK(player.announced == 0b011); // each announced once
    player.crash();
    REQUIRE(player.last.has_value());
    CHECK(player.outcome().done == 0b011);
    CHECK_FALSE(player.outcome().series_done);
    CHECK(player.outcome().multiplier == 1);
    CHECK(player.profile.has(keys::kMissionsDone, "1.coins-30"));
    CHECK(player.profile.has(keys::kMissionsDone, "1.distance-3k"));
    CHECK(player.profile.total("mission.1.games-3") == 1);

    // Two more games: « Jouez 3 parties » is done at the end of the third.
    for (int i = 0; i < 2; ++i) {
        player.again();
        player.announced = 0;
        player.take_off();
        player.fly(800.0, 50); // the series' first mission is not counted again
        CHECK(player.announced == 0);
        CHECK(player.run.progress(0) == 30);
        CHECK(player.run.done(0));
        player.crash();
    }
    CHECK(player.outcome().done == 0b100);
    CHECK(player.outcome().series_done);
    CHECK(player.outcome().multiplier == 2);
    CHECK(progress::series_done(player.profile) == 1);
    CHECK(player.run.missions().series == 2);
    CHECK(player.run.missions().multiplier == 2);

    // The save written and read again: the same series, the same multiplier.
    const std::string text = save::write_profile(player.profile, testing::sample_info());
    const auto        read = save::read_profile(text);
    REQUIRE(read.has_value());
    const save::Profile& again = read->content;
    CHECK(progress::multiplier(again, small_book().settings()) == 2);
    const progress::Missions missions = progress::current_missions(again, small_book());
    CHECK(missions.series == 2);
    CHECK(missions.tasks[0].done_id == "2.jumps-4");
}

TEST_CASE("missions: the next multiplier waits for the next game (decision 7)") {
    Player player;
    // Series 1 done at the end of the third game: its crash plays out,
    // nothing more is counted in it for the new series.
    for (int i = 0; i < 3; ++i) {
        if (i > 0) {
            player.again();
        }
        player.take_off();
        player.fly(3000.0, 30);
        player.crash();
    }
    CHECK(player.run.missions().series == 2);
    CHECK(player.run.missions().multiplier == 2);
    player.step([](rules::GameState& s, rules::Events& e) {
        s.phase  = Phase::Crashing;
        s.ending = Ending::Crash;
        e.add({.kind = EventKind::Jump});
    });
    CHECK(player.run.done_now() == 0);
}

TEST_CASE("missions: an abandoned game counts, with what it held") {
    Player player;
    player.take_off();
    player.fly(3200.0, 10);
    CHECK(player.announced == 0b010);
    player.again(); // abandoned from the pause: the next game begins
    REQUIRE(player.last.has_value());
    CHECK(player.outcome().done == 0b010);
    CHECK(player.profile.total("mission.1.games-3") == 1);
    CHECK(player.run.tally().all.distance == 0); // the new game's
    CHECK(player.run.progress(0) == 0);
    CHECK(player.run.progress(1) == 3000);
}

TEST_CASE("missions: « au total » adds up over games, from when it is current") {
    Player player;
    // Series 1 first (its coins do not count for series 2's total).
    for (int i = 0; i < 3; ++i) {
        player.take_off();
        player.fly(3000.0, 40);
        player.crash();
        player.again();
    }
    REQUIRE(player.run.missions().series == 2);
    CHECK(player.run.progress(2) == 0);
    player.take_off();
    player.fly(100.0, 60);
    CHECK(player.run.progress(2) == 60);
    player.crash();
    player.again();
    CHECK(player.profile.total("mission.2.coins-total-100") == 60);
    CHECK(player.run.progress(2) == 60);
    player.announced = 0;
    player.take_off();
    player.fly(100.0, 39);
    CHECK(player.announced == 0);
    player.fly(100.0, 1); // 100 in all: done in flight
    CHECK(player.announced == 0b100);
    player.crash();
    CHECK(player.profile.has(keys::kMissionsDone, "2.coins-total-100"));
}

TEST_CASE("missions: jumps, a given power-up, escapes and « sans heurt »") {
    Player player;
    for (int i = 0; i < 3; ++i) { // series 1
        player.take_off();
        player.fly(3000.0, 40);
        player.crash();
        player.again();
    }
    player.announced = 0;
    player.take_off();
    for (int i = 0; i < 3; ++i) {
        player.event(EventKind::Jump);
    }
    player.event(EventKind::PowerUp, world::PowerUp::Shield); // not a magnet
    CHECK(player.announced == 0);
    player.event(EventKind::Jump);
    player.event(EventKind::PowerUp, world::PowerUp::Magnet);
    CHECK(player.announced == 0b011);
    CHECK(player.run.tally().all.power_ups == 2);

    // Series 3: before the first bump only; the jets shaken off.
    player.fly(0.0, 100);
    player.crash();
    REQUIRE(player.run.missions().series == 3);
    player.again();
    player.announced = 0;
    player.take_off();
    player.fly(1500.0);
    player.bump();
    player.fly(1500.0);
    CHECK(player.run.progress(0) == 1500);
    player.event(EventKind::JetsLeave);
    CHECK(player.announced == 0b010);
    player.crash();
    CHECK(player.outcome().done == 0b010);

    player.again();
    player.announced = 0;
    player.take_off();
    player.fly(2100.0);
    CHECK(player.announced == 0b001);
    // The jets leaving because the game ends is no escape.
    player.step([](rules::GameState& s, rules::Events& e) {
        s.phase  = Phase::Crashing;
        s.ending = Ending::Crash;
        e.add({.kind = EventKind::JetsLeave});
    });
    CHECK(player.run.tally().all.escapes == 0);
}

TEST_CASE("missions: past the written series, drawn ones, harder, the same for a number") {
    const MissionBook& book = small_book();
    const auto         four = book.series(4);
    CHECK(four == book.series(4));
    std::set<Measure> measures;
    for (const Mission& mission : four) {
        measures.insert(mission.measure);
        // From the hard series (2 and 3), raised by 25 % (two digits).
        bool found = false;
        for (usize s = 1; s < 3; ++s) {
            for (const Mission& written : book.written()[s]) {
                if (written.id == mission.id) {
                    found = true;
                    CHECK(mission.goal >= written.goal);
                    CHECK(mission.goal <= written.goal * 3 / 2);
                }
            }
        }
        CHECK(found);
    }
    CHECK(measures.size() == 3);
    // At most × 1.5: 2 000 m → 3 000 m.
    for (u32 number = 6; number < 40; ++number) {
        for (const Mission& mission : book.series(number)) {
            if (mission.id == "clean-2k") {
                CHECK(mission.goal == 3000);
            }
        }
    }
    bool differs = false;
    for (u32 number = 5; number < 12; ++number) {
        differs = differs || book.series(number)[0].id != four[0].id;
    }
    CHECK(differs);
    // Their ids carry the series' number.
    save::Profile profile;
    for (u32 n = 1; n <= 3; ++n) {
        profile.sets[std::string(keys::kSeriesDone)].add(std::to_string(n));
    }
    const progress::Missions missions = progress::current_missions(profile, book);
    CHECK(missions.series == 4);
    CHECK(missions.tasks[0].done_id == std::format("4.{}", four[0].id));
}

TEST_CASE("missions: the multiplier stops at the cap, a series past it pays coins") {
    // The small book's cap: ×4.
    Player         player;
    save::Profile& profile = player.profile;
    for (u32 n = 1; n <= 2; ++n) {
        profile.sets[std::string(keys::kSeriesDone)].add(std::to_string(n));
    }
    CHECK(progress::multiplier(profile, small_book().settings()) == 3);
    profile.sets[std::string(keys::kSeriesDone)].add("4"); // a gap: not in a row
    CHECK(progress::series_done(profile) == 2);
    profile.sets[std::string(keys::kSeriesDone)].add("3");
    CHECK(progress::multiplier(profile, small_book().settings()) == 4);
    profile.sets[std::string(keys::kSeriesDone)].add("5");
    CHECK(progress::series_done(profile) == 5);
    CHECK(progress::multiplier(profile, small_book().settings()) == 4);

    // Series 6, done: coins instead of a notch.
    player.run.begin(progress::current_missions(profile, small_book()));
    REQUIRE(player.run.missions().series == 6);
    const progress::Missions& missions = player.run.missions();
    for (const progress::Task& task : missions.tasks) {
        profile.sets[std::string(keys::kMissionsDone)].add(task.done_id);
    }
    player.run.begin(progress::current_missions(profile, small_book()));
    player.take_off();
    player.crash();
    REQUIRE(player.last.has_value());
    CHECK(player.outcome().series_done);
    CHECK(player.outcome().coins == 500);
    CHECK(player.outcome().multiplier == 4);
    CHECK(progress::standing(profile).coins == 500);
}

TEST_CASE("missions: two devices' missions merge, a series done on one is done on both") {
    Player a;
    Player b;
    for (int i = 0; i < 3; ++i) {
        a.take_off();
        a.fly(3000.0, 30);
        a.crash();
        a.again();
    }
    b.take_off();
    b.fly(10.0, 5);
    b.crash();
    // b's device is another: its counters are its own.
    save::Profile b_profile;
    for (auto& [key, counter] : b.profile.counters) {
        b_profile.counters[key].add(kOther, counter.total());
    }
    const save::Profile merged = save::merge(a.profile, b_profile);
    CHECK(progress::series_done(merged) == 1);
    CHECK(progress::multiplier(merged, small_book().settings()) == 2);
    CHECK(merged.total("mission.1.games-3") == 4);
}

TEST_CASE("missions: counting a step never allocates") {
    Player player;
    player.take_off();
    rules::GameState state = player.state;
    rules::Events    events;
    events.add({.kind = EventKind::Jump});
    events.add({.kind = EventKind::PowerUp, .power_up = world::PowerUp::Double});
    const usize            allocations = testing::allocation_count();
    progress::MissionSlots done        = 0;
    for (int i = 0; i < 200; ++i) {
        state.score.distance += 20.0;
        state.coins += 1;
        done |= player.run.step(state, events);
        done |= player.run.progress(0) > 0 ? 0u : 1u;
    }
    CHECK(testing::allocation_count() == allocations);
    CHECK(done == 0b011);
}

TEST_CASE("missions: the book's mistakes are refused, with where") {
    CHECK(error_of("{").starts_with("missions.json: invalid JSON"));
    CHECK(error_of(R"({"version": 2})") == "missions.json: version: expected 1");
    std::string text(kBook);
    const auto  replaced = [&](std::string_view from, std::string_view to) {
        std::string copy = text;
        const usize at   = copy.find(from);
        REQUIRE(at != std::string::npos);
        copy.replace(at, from.size(), to);
        return copy;
    };
    CHECK(error_of(replaced(R"("goal": 4})", R"("goal": 0})")) ==
          R"(missions.json: series[1][0] "jumps-4": goal: expected a whole number above 0)");
    CHECK(error_of(replaced(R"("count": "jumps")", R"("count": "loops")")) ==
          R"(missions.json: series[1][0] "jumps-4": count: expected coins, distance, )"
          R"(power-ups, jumps, ducks, escapes or games)");
    CHECK(error_of(replaced(R"("id": "magnet-1")", R"("id": "jumps-4")")) ==
          R"(missions.json: series[1][1] "jumps-4": id: listed twice)");
    CHECK(error_of(replaced(R"(Sautez {n} fois)", R"(Sautez)")) ==
          R"(missions.json: series[1][0] "jumps-4": text: expected a text with {n} for the goal)");
    CHECK(error_of(replaced(R"("in": "total", "goal": 3})", R"("in": "game", "goal": 3})")) ==
          R"(missions.json: series[0][2] "games-3": count: games only in total)");
    CHECK(error_of(replaced(R"("goal": 2000, "clean": true)",
                            R"("goal": 2000, "clean": true, "colour": 1)")) ==
          R"(missions.json: series[2][0] "clean-2k": unknown field "colour")");
    CHECK(error_of(replaced(R"("power_up": "magnet")", R"("power_up": "rocket")")) ==
          R"(missions.json: series[1][1] "magnet-1": power_up: expected a power-up's name )"
          R"((magnet, shield…))");
    CHECK(error_of(replaced(R"("from_series": 2)", R"("from_series": 4)")) ==
          "missions.json: drawn: from_series: expected a written series (1 to 3)");
    CHECK(error_of(replaced(R"("in": "game", "goal": 50)", R"("in": "total", "goal": 50)"))
              .contains("challenge: goals[0]"));
}

TEST_CASE("missions: the daily challenge, the same world and goal for a day") {
    const MissionBook&        book = small_book();
    constexpr Day             kDay{.year = 2026, .month = 12, .day = 19};
    constexpr Day             kNext{.year = 2026, .month = 12, .day = 20};
    const progress::Challenge today = progress::challenge_of(book, kDay);
    const progress::Challenge again = progress::challenge_of(book, kDay);
    CHECK(today.seed == again.seed);
    CHECK(today.goal.id == again.goal.id);
    CHECK(today.text == again.text);
    CHECK(today.reward == 250);
    CHECK(progress::challenge_of(book, kNext).seed != today.seed);
    // Over a month, both goals come up.
    std::set<std::string> goals;
    for (u32 day = 1; day <= 31; ++day) {
        goals.insert(progress::challenge_of(book, {.year = 2027, .month = 1, .day = day}).goal.id);
    }
    CHECK(goals.size() == 2);
}

TEST_CASE("missions: the daily challenge pays once a day") {
    const MissionBook& book = small_book();
    // A day whose goal is the coins'.
    Day day{.year = 2026, .month = 12, .day = 1};
    while (progress::challenge_of(book, day).goal.id != "day-coins") {
        ++day.day;
        REQUIRE(day.day <= 31);
    }
    const progress::Challenge challenge = progress::challenge_of(book, day);
    save::Profile             profile;
    GameTally                 tally;
    tally.all.coins = 49;
    CHECK_FALSE(progress::meets(challenge, tally));
    CHECK_FALSE(progress::record_challenge(profile, kDevice, challenge, tally));
    tally.all.coins = 50;
    CHECK(progress::meets(challenge, tally));
    CHECK(progress::record_challenge(profile, kDevice, challenge, tally));
    CHECK(progress::challenge_won(profile, day));
    CHECK(profile.has(keys::kChallengeDays, format_day(day).view()));
    CHECK(progress::standing(profile).coins == 250);
    CHECK_FALSE(progress::record_challenge(profile, kDevice, challenge, tally)); // once a day
    CHECK(progress::standing(profile).coins == 250);
    ++day.day;
    CHECK_FALSE(progress::challenge_won(profile, day));
}

TEST_CASE("missions: a real game's events are counted") {
    rules::RulesSettings settings;
    settings.takeoff_time = 0.0;
    rules::Game game(3, {.start_speed = 200.0f, .top_speed = 200.0f}, sim::Environment{},
                     sim::CollisionSettings{}, settings);
    MissionRun  run;
    run.begin(progress::current_missions({}, small_book()));
    REQUIRE(game.push({.command = sim::Command::Action, .time = game.state().time}));
    for (int i = 0; i < 30; ++i) {
        game.step(kStep);
        (void)run.step(game.state(), game.events());
    }
    REQUIRE(game.push({.command = sim::Command::Up, .time = game.state().time}));
    for (int i = 0; i < 120; ++i) {
        game.step(kStep);
        (void)run.step(game.state(), game.events());
    }
    CHECK(run.tally().all.jumps == 1);
    CHECK(run.tally().all.distance > 300);
    CHECK(run.tally().all.distance == static_cast<u64>(std::round(game.state().score.distance)));
}

TEST_CASE("missions: the game's ten series get harder, measure by measure") {
    const MissionBook book = book_of(testing::game_asset("progress/missions.json"));
    CHECK(book.written().size() == 10);
    // The same kind of mission asks for more in a later series.
    std::map<std::string, u64> last;
    for (const progress::Series& series : book.written()) {
        for (const Mission& mission : series) {
            const std::string kind = std::format(
                "{} {} {} {}", progress::name(mission.measure), static_cast<int>(mission.scope),
                mission.clean, mission.power_up ? world::name(*mission.power_up) : "");
            CHECK_MESSAGE(mission.goal >= last[kind], mission.id);
            last[kind] = mission.goal;
        }
    }
    // Past the tenth, drawn ones: three measures each, never easier than the
    // missions they come from.
    for (u32 number = 11; number <= 40; ++number) {
        std::set<Measure> measures;
        for (const Mission& mission : book.series(number)) {
            measures.insert(mission.measure);
        }
        CHECK(measures.size() == 3);
    }
}

TEST_CASE("missions: a year of days, a world each, the same for a day") {
    const MissionBook     book = book_of(testing::game_asset("progress/missions.json"));
    std::set<u64>         seeds;
    std::set<std::string> goals;
    for (u32 month = 1; month <= 12; ++month) {
        for (u32 date = 1; date <= 31; ++date) {
            const Day day{.year = 2027, .month = month, .day = date};
            if (!is_valid(day)) {
                continue;
            }
            const progress::Challenge challenge = progress::challenge_of(book, day);
            CHECK(challenge.seed == progress::challenge_of(book, day).seed);
            CHECK(challenge.text == progress::challenge_of(book, day).text);
            seeds.insert(challenge.seed);
            goals.insert(challenge.goal.id);
        }
    }
    CHECK(seeds.size() == 365);
    CHECK(goals.size() == book.challenges().size());
}
