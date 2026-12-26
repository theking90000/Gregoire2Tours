#include <g2t/platform/storage.hpp>
#include <g2t/progress/progress.hpp>
#include <g2t/progress/shop.hpp>
#include <g2t/save/saves.hpp>

#include "profile_sync.hpp"
#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/save_data.hpp>

#include <format>
#include <span>

namespace {
using namespace g2t;
using app::ProfileSync;

constexpr std::string_view kEmpty = R"({"revision":0,"profile":null})";

struct Device {
    std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    save::Saves                        saves{*storage, 42};
    ProfileSync                        sync;

    Device() { saves.load(); }

    std::string take(std::string_view method, Seconds now = 0) {
        const auto request = sync.next(saves, now);
        if (!request) {
            FAIL("Expected a sync request");
            return {};
        }
        const auto& value = *request;
        CHECK(value.method == method);
        CHECK(sync.pending());
        return value.body;
    }
};

TEST_CASE("sync: a racing purchase, a conflict and a lost acknowledgement preserve both devices") {
    Device a;
    // The same old, pre-account coin balance is present on both devices.
    auto& local = a.saves.change_profile();
    local.counters["coins_earned"].add(a.saves.device(), 200);
    a.saves.change_settings().set("sound", false);
    auto remote = local;
    a.saves.use_device("0123456789abcdef");
    a.saves.flush();
    a.take("GET");
    REQUIRE(progress::buy(a.saves.change_profile(), a.saves.device(), world::PowerUp::Magnet, 2) ==
            progress::Purchase::Bought);
    REQUIRE(progress::buy(remote, "fedcba9876543210", world::PowerUp::Shield, 2) ==
            progress::Purchase::Bought);
    a.saves.change_profile().sets["missions"].add("local");
    a.saves.flush();
    CHECK_FALSE(a.sync.receive(a.saves, 200, kEmpty, 0));
    const auto put = a.take("PUT");
    CHECK_FALSE(put.contains("sound"));
    CHECK(put.contains("local"));
    CHECK(put.contains(R"("revision":0)"));
    CHECK_FALSE(a.sync.receive(a.saves, 409, {}, 0));
    CHECK_FALSE(a.sync.next(a.saves, 0));
    a.take("GET", 1);
    remote.sets["missions"].add("other");
    const auto reply = std::format(R"({{"revision":7,"profile":{:?}}})",
                                   save::write_profile(remote, testing::sample_info()));
    REQUIRE(a.sync.receive(a.saves, 200, reply, 1));
    CHECK(a.saves.profile().has("missions", "local"));
    CHECK(a.saves.profile().has("missions", "other"));
    CHECK(a.saves.profile().total("coins_earned") == 200);
    CHECK(a.saves.profile().total("coins_spent") == 300);
    CHECK(progress::standing(a.saves.profile()).coins == 0);
    CHECK(progress::power_up_levels(a.saves.profile()).at(1) == 2);
    CHECK(progress::power_up_levels(a.saves.profile()).at(4) == 2);
    CHECK(a.take("PUT", 1).contains(R"("revision":7)"));
    const auto accepted = std::format(R"({{"revision":8,"profile":{:?}}})", a.saves.profile_text());
    a.saves.change_profile().counters["coins_earned"].add(a.saves.device(), 110);
    a.saves.flush();
    CHECK_FALSE(a.sync.receive(a.saves, 0, {}, 1));
    CHECK_FALSE(a.sync.next(a.saves, 1));
    a.take("GET", 30);
    CHECK_FALSE(a.sync.receive(a.saves, 200, accepted, 30));
    CHECK(progress::standing(a.saves.profile()).coins == 10);
    CHECK(a.take("PUT", 30).contains(R"("revision":8)"));
    a.saves.change_profile().best["best_score"].offer(120);
    a.saves.flush();
    CHECK_FALSE(a.sync.receive(a.saves, 200, R"({"revision":9})", 30));
    a.take("GET", 31);
    save::Saves restarted(*a.storage, 77);
    restarted.load();
    CHECK(restarted.device() == "0123456789abcdef");
    CHECK(restarted.profile() == a.saves.profile());
    CHECK_FALSE(restarted.settings().flag("sound", true));
}

TEST_CASE("sync: an equal profile is idle and a settings change never triggers upload") {
    Device device;
    device.saves.change_profile() = testing::sample_profile();
    device.saves.flush();
    device.take("GET");
    const auto reply =
        std::format(R"({{"revision":9,"profile":{:?}}})", device.saves.profile_text());
    CHECK_FALSE(device.sync.receive(device.saves, 200, reply, 0));
    device.saves.change_settings().set("sound", true);
    device.saves.flush();
    const auto before  = testing::allocation_count();
    auto       request = device.sync.next(device.saves, 90);
    CHECK(before == testing::allocation_count());
    CHECK_FALSE(request.has_value());
}

TEST_CASE("sync: damaged, unchecked and future remote profiles never overwrite either side") {
    Device device;
    device.saves.change_profile().best["best_score"].offer(42);
    device.saves.flush();
    const auto  original = device.saves.profile();
    std::string damaged(device.saves.profile_text());
    damaged.replace(damaged.find("42", damaged.find("best_score")), 2, "99");
    const auto future = save::write_document(save::new_document(
        {.name = "profile", .version = 2, .migrations = {}}, testing::sample_info()));
    for (const auto& reply :
         {std::string{"{}"}, std::string{R"({"revision":1,"profile":null})"},
          std::string{R"({"revision":1,"profile":"{\"document\":\"profile\",\"version\":1}"})"},
          std::format(R"({{"revision":1,"profile":{:?}}})", future),
          std::format(R"({{"revision":1,"profile":{:?}}})", damaged)}) {
        device.sync = {};
        device.take("GET");
        CHECK_FALSE(device.sync.receive(device.saves, 200, reply, 0));
        CHECK_FALSE(device.sync.next(device.saves, 60));
        CHECK(device.saves.profile() == original);
    }
    REQUIRE(device.storage->write(save::Saves::kProfile, std::as_bytes(std::span(future))));
    save::Saves protected_save(*device.storage, 77);
    protected_save.load();
    REQUIRE(protected_save.profile_read_only());
    CHECK_FALSE(ProfileSync{}.next(protected_save, 0));
}

TEST_CASE("sync: a trial profile stays local after restart") {
    Device device;
    device.saves.change_profile().best[std::string(app::kTrialProfile)].offer(1);
    device.saves.flush();
    save::Saves restarted(*device.storage, 77);
    restarted.load();
    CHECK_FALSE(device.sync.next(restarted, 0));
}
} // namespace
