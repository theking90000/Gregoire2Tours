#include <g2t/save/documents.hpp>
#include <g2t/save/mergeable.hpp>

#include <doctest/doctest.h>

#include <limits>

using namespace g2t;
using save::DeviceCounter;
using save::Highest;
using save::IdSet;
using save::Latest;
using save::Profile;

TEST_CASE("mergeable: the highest value wins") {
    Highest best;
    best.offer(120);
    best.offer(80);
    CHECK(best.value == 120);
    CHECK(save::merge(Highest{120}, Highest{300}).value == 300);
    CHECK(save::merge(Highest{300}, Highest{120}) == save::merge(Highest{120}, Highest{300}));
}

TEST_CASE("mergeable: a set keeps every id of both") {
    IdSet a;
    a.add("plane.airliner");
    a.add("plane.jet");
    IdSet b;
    b.add("plane.airliner");
    b.add("livery.sunset");
    const IdSet both = save::merge(a, b);
    CHECK(both.ids.size() == 3);
    CHECK(both.contains("plane.jet"));
    CHECK(both.contains("livery.sunset"));
    CHECK(save::merge(b, a) == both);
    CHECK(save::merge(both, a) == both); // idempotent
}

TEST_CASE("mergeable: a counter adds per device and never counts twice") {
    DeviceCounter here;
    here.add("aaaa", 100);
    here.add("aaaa", 20);
    CHECK(here.total() == 120);

    // The other device started from the same profile, then went on alone.
    DeviceCounter there = here;
    there.add("bbbb", 50);
    here.add("aaaa", 5);

    const DeviceCounter both = save::merge(here, there);
    CHECK(both.total() == 175); // 125 here, 50 there
    CHECK(save::merge(there, here) == both);
    CHECK(save::merge(both, both) == both);
    CHECK(save::merge(both, here).total() == 175); // merged again: the same
}

TEST_CASE("mergeable: a counter stops at the largest number, never wraps round") {
    constexpr u64 kMost = std::numeric_limits<u64>::max();
    DeviceCounter counter;
    counter.add("aaaa", kMost - 1);
    counter.add("aaaa", 5);
    CHECK(counter.total() == kMost);
    counter.add("bbbb", 7);
    CHECK(counter.total() == kMost); // the sum of the devices too
}

TEST_CASE("mergeable: the latest choice wins, the device breaking ties") {
    Latest plane;
    plane.set("plane.airliner", 100, "aaaa");
    plane.set("plane.jet", 90, "bbbb"); // older: ignored
    CHECK(plane.value == "plane.airliner");
    plane.set("plane.jet", 100, "bbbb"); // same time, larger device
    CHECK(plane.value == "plane.jet");

    const Latest early{"plane.airliner", 100, "aaaa"};
    const Latest late{"plane.jet", 200, "aaaa"};
    CHECK(save::merge(early, late).value == "plane.jet");
    CHECK(save::merge(late, early).value == "plane.jet");
    const Latest tie_a{"x", 100, "aaaa"};
    const Latest tie_b{"y", 100, "bbbb"};
    CHECK(save::merge(tie_a, tie_b) == save::merge(tie_b, tie_a));
    const Latest same_a{"x", 100, "aaaa"};
    const Latest same_b{"y", 100, "aaaa"};
    CHECK(save::merge(same_a, same_b) == save::merge(same_b, same_a));
}

TEST_CASE("profile: two profiles that went their own ways merge without loss") {
    Profile common;
    common.best["best_score"].offer(1000);
    common.sets["planes"].add("plane.airliner");
    common.counters["coins_earned"].add("aaaa", 300);
    common.latest["plane"].set("plane.airliner", 10, "aaaa");

    // On the phone: a better score, a new plane, more coins.
    Profile phone = common;
    phone.best["best_score"].offer(1500);
    phone.sets["planes"].add("plane.jet");
    phone.counters["coins_earned"].add("aaaa", 200);
    phone.latest["plane"].set("plane.jet", 20, "aaaa");
    // On the computer: a longer flight, a mission, other coins, another plane later.
    Profile computer = common;
    computer.best["best_distance"].offer(5000);
    computer.sets["missions"].add("mission.first-flight");
    computer.counters["coins_earned"].add("bbbb", 80);
    computer.latest["plane"].set("plane.airliner", 30, "bbbb");

    const Profile both = save::merge(phone, computer);
    CHECK(both.best_of("best_score") == 1500);
    CHECK(both.best_of("best_distance") == 5000);
    CHECK(both.has("planes", "plane.airliner"));
    CHECK(both.has("planes", "plane.jet"));
    CHECK(both.has("missions", "mission.first-flight"));
    CHECK(both.total("coins_earned") == 580);           // 500 on aaaa, 80 on bbbb
    CHECK(both.latest_of("plane") == "plane.airliner"); // chosen last, at 30

    CHECK(save::merge(computer, phone) == both);
    CHECK(save::merge(both, phone) == both);
    CHECK(save::merge(both, both) == both);
}

TEST_CASE("profile: absent keys read as nothing") {
    const Profile profile;
    CHECK(profile.best_of("best_score") == 0);
    CHECK_FALSE(profile.has("planes", "plane.jet"));
    CHECK(profile.total("coins_earned") == 0);
    CHECK(profile.latest_of("plane").empty());
}
