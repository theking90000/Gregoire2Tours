#include <g2t/platform/signed_client.hpp>
#include <g2t/platform/storage.hpp>
#include <g2t/progress/progress.hpp>

#include "leaderboard.hpp"
#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/test_storage.hpp>

#include <format>
#include <string>

namespace {
using namespace g2t;
constexpr std::string_view       kOwner = "abcdef01";
constexpr progress::FinishedGame kFirst{.score = 125, .distance = 1250};
constexpr progress::FinishedGame kSecond{.score = 450, .distance = 2000};

TEST_CASE("ranking: the best complete guest flight survives restart and stays local") {
    testing::TestStorage storage;
    const auto      slot = std::format("score-{}-guest", platform::SignedClient::account_slot());
    app::ScoreQueue guest;
    guest.identify(storage, {});
    guest.record(storage, kFirst, 6.1, 1);
    guest.record(storage, kSecond, 9.8127, 2);
    CHECK_FALSE(guest.next(0));
    const auto best = storage.text(slot);
    REQUIRE(best == R"({"score":450,"distance":2000,"duration_ms":9813,"multiplier":2})");

    app::ScoreQueue restarted;
    restarted.identify(storage, {});
    restarted.record(storage, kFirst, 6.1, 1);
    restarted.record(storage, {.score = 500, .distance = 5000, .abandoned = true}, 25, 1);
    CHECK(restarted.guest_score() == kSecond.score);
    CHECK_FALSE(restarted.next(0));
    restarted.identify(storage, kOwner);
    CHECK(restarted.guest_score() == 0);
    CHECK_FALSE(restarted.next(0));
    CHECK(storage.text(slot) == best);
}

TEST_CASE("ranking: interrupted signup keeps a durable copy until the account queue is ready") {
    testing::TestStorage storage;
    const auto           service = platform::SignedClient::account_slot();
    const auto           guest   = std::format("score-{}-guest", service);
    const auto           account = std::format("score-{}-{}", service, kOwner);
    app::ScoreQueue      queue;
    queue.identify(storage, {});
    queue.record(storage, kFirst, 6.1, 1);
    storage.refused = guest;
    queue.record(storage, kSecond, 9.8127, 2);
    CHECK_FALSE(queue.flush(storage));
    CHECK_FALSE(queue.next(0));
    storage.refused = {};
    REQUIRE(queue.flush(storage));
    const auto best = storage.text(guest);
    REQUIRE(best == R"({"score":450,"distance":2000,"duration_ms":9813,"multiplier":2})");

    queue.identify(storage, kOwner);
    storage.refused = account;
    CHECK_FALSE(queue.take_guest(storage));
    CHECK_FALSE(storage.has(account));
    CHECK(storage.text(guest) == best);
    storage.refused = {};
    app::ScoreQueue restarted;
    restarted.identify(storage, kOwner);
    REQUIRE(restarted.take_guest(storage));
    CHECK_FALSE(storage.has(guest));
    CHECK(storage.text(account) == best);
    CHECK(restarted.next(0) == best);
    restarted.receive(storage, 200, 1);
    CHECK_FALSE(storage.has(account));
    restarted.identify(storage, "88888888");
    REQUIRE(restarted.take_guest(storage));
    CHECK_FALSE(restarted.next(2));
}

TEST_CASE("ranking: a guest record never replaces a better pending flight") {
    testing::TestStorage storage;
    app::ScoreQueue      queue;
    queue.identify(storage, {});
    queue.record(storage, kFirst, 6.1, 1);
    queue.identify(storage, kOwner);
    queue.record(storage, kSecond, 9.8127, 2);
    app::ScoreQueue restarted;
    restarted.identify(storage, kOwner);
    REQUIRE(restarted.take_guest(storage));
    CHECK(restarted.next(0) ==
          R"({"score":450,"distance":2000,"duration_ms":9813,"multiplier":2})");
}

TEST_CASE("ranking: a better score survives an older reply and a restart") {
    auto            storage = platform::make_memory_storage();
    app::ScoreQueue queue;
    queue.identify(*storage, kOwner);
    queue.record(*storage, kFirst, 6.1, 1);
    CHECK(queue.next(0) == R"({"score":125,"distance":1250,"duration_ms":6100,"multiplier":1})");
    queue.record(*storage, kSecond, 9.8127, 2);
    CHECK_FALSE(queue.next(0));
    queue.receive(*storage, 200, 1);
    queue.record(*storage, kFirst, 6.1, 1);
    const auto body = queue.next(1);
    CHECK(body == R"({"score":450,"distance":2000,"duration_ms":9813,"multiplier":2})");
    queue.receive(*storage, 0, 2);
    CHECK_FALSE(queue.next(3));
    CHECK(queue.next(23) == body);
    queue.receive(*storage, 429, 23);
    CHECK_FALSE(queue.next(82));

    app::ScoreQueue restarted;
    restarted.identify(*storage, kOwner);
    CHECK(restarted.next(0) == body);
    restarted.receive(*storage, 200, 0);
    app::ScoreQueue clean;
    clean.identify(*storage, kOwner);
    const auto count = testing::allocation_count();
    CHECK_FALSE(clean.next(0));
    CHECK(count == testing::allocation_count());
}

TEST_CASE("ranking: an abandon, a rejected result and a revoked device cannot publish later") {
    auto            storage = platform::make_memory_storage();
    app::ScoreQueue queue;
    queue.record(*storage, kFirst, 6.1, 1);
    queue.identify(*storage, kOwner);
    auto abandoned      = kFirst;
    abandoned.abandoned = true;
    queue.record(*storage, abandoned, 6.1, 1);
    CHECK_FALSE(queue.next(0));

    queue.record(*storage, kSecond, 1, 1);
    REQUIRE(queue.next(0));
    queue.receive(*storage, 422, 1);
    CHECK_FALSE(queue.next(60));
    queue.record(*storage, kFirst, 6.1, 1);
    REQUIRE(queue.next(61));
    queue.identify(*storage, {});
    queue.identify(*storage, "88888888");
    CHECK_FALSE(queue.next(100));
    queue.identify(*storage, kOwner);
    CHECK_FALSE(queue.next(100));
}

TEST_CASE("ranking: ordered top ten, ties, personal rank and inconsistent responses") {
    std::string json = R"({"me":{"name":"abcdef01","rank":22,"score":100},"top":[)";
    for (int i = 1; i <= 10; ++i) {
        if (i > 1) {
            json += ',';
        }
        json += std::format(R"({{"name":"{:08x}","rank":{},"score":200}})", i, i);
    }
    json += "]}";
    const auto board = app::read_ranking(json, kOwner);
    CHECK((board && board->top.size() == 10 && board->me.rank == 22 &&
           board->top.back().name == "0000000a"));
    CHECK_FALSE(app::read_ranking(json, "00000001"));
    json.replace(json.find("00000001"), 8, "99999999");
    CHECK_FALSE(app::read_ranking(json, kOwner));
    CHECK_FALSE(app::read_ranking("{}", kOwner));
    CHECK_FALSE(app::read_ranking("broken", kOwner));
    CHECK(app::read_ranking(R"({"me":{"name":"abcdef01","rank":0,"score":0},"top":[]})", kOwner));
    CHECK_FALSE(app::read_ranking(
        R"({"me":{"name":"abcdef01","rank":1,"score":10},"top":[{"name":"abcdef01","rank":1,"score":11}]})",
        kOwner));
}

TEST_CASE(
    "ranking: public responses omit the personal entry and display names keep their tie order") {
    const auto public_board = app::read_ranking(
        R"({"top":[{"name":"00000001","username":"Zulu-7","rank":1,"score":15},{"name":"00000002","username":"Ace","rank":2,"score":15},{"name":"00000003","rank":3,"score":8}]})",
        "");
    const auto board = public_board.value_or(view::Ranking{});
    REQUIRE(board.top.size() == 3);
    CHECK(board.me.name.empty());
    CHECK(board.top[0].label() == "Zulu-7");
    CHECK(board.top[1].label() == "Ace");
    CHECK(board.top[2].label() == "00000003");
    CHECK_FALSE(app::read_ranking(R"({"top":[]})", kOwner));
    CHECK_FALSE(app::read_ranking(R"({"top":[],"me":{"name":"abcdef01","rank":0,"score":0}})", ""));
    CHECK_FALSE(app::read_ranking(
        R"({"top":[{"name":"00000001","username":"A B","rank":1,"score":15}]})", ""));
    CHECK(view::valid_username("aZ0"));
    CHECK(view::valid_username("Le-Pilote_123456"));
    CHECK_FALSE(view::valid_username("Le-Pilote_1234567"));
    CHECK_FALSE(view::valid_username("AA"));
}
} // namespace
