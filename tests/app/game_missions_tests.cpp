#include <g2t/platform/storage.hpp>
#include <g2t/progress/missions.hpp>
#include <g2t/save/saves.hpp>

#include "game_missions.hpp"
#include <doctest/doctest.h>
#include <support/shop_data.hpp>

#include <memory>
#include <string>

// The missions' link to the app (C31): the book read, the missions'
// screen showing the save, the daily challenge of the day.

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
