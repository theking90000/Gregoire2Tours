#include <g2t/platform/storage.hpp>
#include <g2t/save/saves.hpp>

#include "support/allocations.hpp"
#include "support/save_data.hpp"
#include <doctest/doctest.h>

#include <cstring>
#include <memory>
#include <span>
#include <string>
#include <string_view>

using namespace g2t;
using platform::Storage;
using save::Saves;
using save::Source;

namespace {

i64 fixed_clock() noexcept {
    return testing::kSampleTime;
}

[[nodiscard]] std::span<const std::byte> bytes_of(std::string_view text) noexcept {
    return std::as_bytes(std::span(text.data(), text.size()));
}

// The memory storage, with writes that can be refused and counted.
class TestStorage final : public Storage {
public:
    [[nodiscard]] std::expected<platform::StorageData, platform::StorageError>
    read(std::string_view name) const override {
        if (name == unreadable) {
            return std::unexpected(platform::StorageError{
                .kind   = platform::StorageErrorKind::ReadFailed,
                .detail = "unreadable",
            });
        }
        return memory_->read(name);
    }
    [[nodiscard]] std::expected<void, platform::StorageError>
    write(std::string_view name, std::span<const std::byte> bytes) override {
        if (refuse_writes || name == refused) {
            return std::unexpected(platform::StorageError{
                .kind   = platform::StorageErrorKind::WriteFailed,
                .detail = "refused",
            });
        }
        ++writes;
        return memory_->write(name, bytes);
    }
    [[nodiscard]] std::expected<void, platform::StorageError>
    remove(std::string_view name) override {
        return memory_->remove(name);
    }
    [[nodiscard]] platform::StorageKind kind() const noexcept override {
        return platform::StorageKind::Memory;
    }
    [[nodiscard]] std::string location(std::string_view name) const override {
        return memory_->location(name);
    }

    void put(std::string_view name, std::string_view text) {
        REQUIRE(memory_->write(name, bytes_of(text)));
    }
    [[nodiscard]] std::string text(std::string_view name) const {
        const auto bytes = memory_->read(name);
        if (!bytes) {
            return {};
        }
        std::string text(bytes->size(), '\0');
        std::memcpy(text.data(), bytes->data(), bytes->size());
        return text;
    }
    [[nodiscard]] bool has(std::string_view name) const { return memory_->read(name).has_value(); }

    bool             refuse_writes = false;
    std::string_view refused;    // writes of this name only are refused
    std::string_view unreadable; // this name is there, but cannot be read
    int              writes = 0;

private:
    std::unique_ptr<Storage> memory_ = platform::make_memory_storage();
};

[[nodiscard]] std::string damaged(const std::string& text) {
    return text.substr(0, text.size() / 2); // a write cut short
}

} // namespace

TEST_CASE("saves: a first start has defaults and a new device id") {
    TestStorage storage;
    Saves       saves(storage, 42, fixed_clock);
    saves.load();
    CHECK(saves.source_of_settings() == Source::New);
    CHECK(saves.source_of_profile() == Source::New);
    CHECK(saves.settings() == save::Settings{});
    CHECK(saves.profile() == save::Profile{});
    CHECK(saves.device().size() == 16);
    CHECK_FALSE(saves.pending());
    saves.flush();
    CHECK(storage.writes == 0); // nothing changed, nothing written

    Saves other(storage, 43, fixed_clock);
    other.load();
    CHECK(other.device() != saves.device());
}

TEST_CASE("saves: what is written is read back by the next start") {
    TestStorage storage;
    std::string device;
    {
        Saves saves(storage, 42, fixed_clock);
        saves.load();
        device = saves.device();
        saves.change_settings().set("music", false);
        saves.change_profile().best["best_score"].offer(500);
        saves.flush();
        CHECK_FALSE(saves.pending());
    }
    CHECK(storage.text(Saves::kSettings).find("\"revision\": 1") != std::string::npos);
    CHECK_FALSE(storage.has(Saves::kSettingsBackup)); // there was nothing before

    Saves saves(storage, 99, fixed_clock);
    saves.load();
    CHECK(saves.device() == device); // kept, not drawn again
    CHECK(saves.source_of_settings() == Source::Primary);
    CHECK_FALSE(saves.settings().flag("music", true));
    CHECK(saves.profile().best_of("best_score") == 500);
}

TEST_CASE("saves: each write keeps the previous version as the backup") {
    TestStorage storage;
    Saves       saves(storage, 42, fixed_clock);
    saves.load();
    saves.change_profile().best["best_score"].offer(100);
    saves.flush();
    const std::string first = storage.text(Saves::kProfile);
    saves.change_profile().best["best_score"].offer(200);
    saves.flush();
    CHECK(storage.text(Saves::kProfileBackup) == first);
    CHECK(storage.text(Saves::kProfile).find("\"revision\": 2") != std::string::npos);
}

TEST_CASE("saves: a changed setting never rewrites the profile") {
    TestStorage storage;
    Saves       saves(storage, 42, fixed_clock);
    saves.load();
    saves.change_settings().set("effects", false);
    saves.flush();
    CHECK(storage.has(Saves::kSettings));
    CHECK_FALSE(storage.has(Saves::kProfile));
}

TEST_CASE("saves: a damaged document is set aside and its backup used") {
    TestStorage       storage;
    const std::string sample = testing::test_data("save/profile.v1.json");
    storage.put(Saves::kProfile, damaged(sample));
    storage.put(Saves::kProfileBackup, sample);

    Saves saves(storage, 42, fixed_clock);
    saves.load();
    CHECK(saves.source_of_profile() == Source::Backup);
    CHECK(saves.profile() == testing::sample_profile());
    CHECK(saves.device() == testing::kSampleDevice);
    CHECK(storage.text("profile.damaged.json") == damaged(sample)); // never lost

    // The document itself is put back at the next write.
    CHECK(saves.pending());
    saves.update(0.0);
    const auto read = save::read_profile(storage.text(Saves::kProfile));
    REQUIRE(read);
    CHECK(read->content == testing::sample_profile());
    CHECK(read->info.revision == 13);
}

TEST_CASE("saves: a damaged document and backup give the defaults, both set aside") {
    TestStorage       storage;
    const std::string sample = testing::test_data("save/settings.v1.json");
    storage.put(Saves::kSettings, damaged(sample));
    storage.put(Saves::kSettingsBackup, R"({"document": "settings")");

    Saves saves(storage, 42, fixed_clock);
    saves.load(); // no crash, no exception
    CHECK(saves.source_of_settings() == Source::New);
    CHECK(saves.settings() == save::Settings{});
    CHECK(storage.text("settings.damaged.json") == damaged(sample));
    CHECK(storage.text("settings.backup.damaged.json") == R"({"document": "settings")");

    saves.change_settings().set("music", true);
    saves.flush();
    CHECK(save::read_settings(storage.text(Saves::kSettings)));
}

TEST_CASE("saves: a missing document comes back from its backup") {
    TestStorage       storage;
    const std::string sample = testing::test_data("save/profile.v1.json");
    storage.put(Saves::kProfileBackup, sample);

    Saves saves(storage, 42, fixed_clock);
    saves.load();
    CHECK(saves.source_of_profile() == Source::Backup);
    CHECK(saves.profile() == testing::sample_profile());
    CHECK_FALSE(storage.has("profile.damaged.json")); // nothing damaged to set aside
    saves.flush();
    const auto read = save::read_profile(storage.text(Saves::kProfile));
    REQUIRE(read);
    CHECK(read->content == testing::sample_profile());
}

TEST_CASE("saves: a document that cannot be read is never written over") {
    // Something is there (a disk error, no permission), unlike a missing
    // one: writing the defaults or the backup over it could lose it all.
    TestStorage       storage;
    const std::string sample = testing::test_data("save/profile.v1.json");
    storage.put(Saves::kProfile, sample);
    storage.unreadable = Saves::kProfile;

    Saves saves(storage, 42, fixed_clock);
    saves.load();
    CHECK(saves.source_of_profile() == Source::New);
    CHECK(saves.profile_read_only());
    saves.change_profile().best["best_score"].offer(10);
    saves.flush();
    CHECK(storage.text(Saves::kProfile) == sample);
    CHECK_FALSE(storage.has(Saves::kProfileBackup));
    CHECK_FALSE(saves.pending());

    // Its backup is read, but the document is not replaced by it either.
    storage.put(Saves::kProfileBackup, sample);
    Saves from_backup(storage, 42, fixed_clock);
    from_backup.load();
    CHECK(from_backup.source_of_profile() == Source::Backup);
    CHECK(from_backup.profile_read_only());
    CHECK_FALSE(from_backup.pending());
    from_backup.flush();
    CHECK(storage.writes == 0);
}

TEST_CASE("saves: an unreadable backup is never written over either") {
    TestStorage       storage;
    const std::string sample = testing::test_data("save/settings.v1.json");
    storage.put(Saves::kSettingsBackup, sample);
    storage.unreadable = Saves::kSettingsBackup;

    Saves saves(storage, 42, fixed_clock);
    saves.load();
    CHECK(saves.source_of_settings() == Source::New);
    CHECK(saves.settings_read_only());
    saves.change_settings().set("music", false);
    saves.flush();
    CHECK(storage.writes == 0);
}

TEST_CASE("saves: a write cut between the backup and the document loses nothing") {
    TestStorage storage;
    {
        Saves saves(storage, 42, fixed_clock);
        saves.load();
        saves.change_profile().best["best_score"].offer(100);
        saves.flush();
        // The next write keeps the backup, then is cut before the document.
        storage.refused = Saves::kProfile;
        saves.change_profile().best["best_score"].offer(200);
        saves.flush();
        CHECK(saves.pending());
    }
    storage.refused         = {};
    const std::string first = storage.text(Saves::kProfile);
    CHECK(storage.text(Saves::kProfileBackup) == first); // both whole, the last write lost

    Saves saves(storage, 42, fixed_clock);
    saves.load();
    CHECK(saves.source_of_profile() == Source::Primary);
    CHECK(saves.profile().best_of("best_score") == 100);
}

TEST_CASE("saves: a newer backup is never written back") {
    TestStorage storage;
    std::string newer = testing::test_data("save/settings.v1.json");
    newer.replace(newer.find("\"version\": 1"), 12, "\"version\": 4");
    newer.erase(newer.find(",\n  \"checksum\""), std::string::npos);
    newer += "\n}\n";
    constexpr std::string_view kCut = R"({"document": "sett)";
    storage.put(Saves::kSettings, kCut);
    storage.put(Saves::kSettingsBackup, newer);

    Saves saves(storage, 42, fixed_clock);
    saves.load();
    CHECK(saves.source_of_settings() == Source::Backup);
    CHECK(saves.settings_read_only());
    CHECK_FALSE(saves.pending()); // the document is not put back from it
    saves.change_settings().set("music", false);
    saves.flush();
    CHECK(storage.text(Saves::kSettingsBackup) == newer);
    CHECK(storage.text(Saves::kSettings) == kCut);
}

TEST_CASE("saves: one damaged document is kept aside per kind, the latest") {
    TestStorage storage;
    storage.put(Saves::kSettings, "first damage");
    Saves(storage, 42, fixed_clock).load();
    storage.put(Saves::kSettings, "second damage");
    Saves(storage, 42, fixed_clock).load();
    CHECK(storage.text("settings.damaged.json") == "second damage");
}

TEST_CASE("saves: an altered value is caught by the checksum") {
    TestStorage storage;
    std::string altered = testing::test_data("save/profile.v1.json");
    altered.replace(altered.find("18250"), 5, "99999");
    storage.put(Saves::kProfile, altered);
    Saves saves(storage, 42, fixed_clock);
    saves.load();
    CHECK(saves.source_of_profile() == Source::New);
    CHECK(storage.has("profile.damaged.json"));
}

TEST_CASE("saves: a newer version is read but never written back") {
    TestStorage storage;
    std::string newer = testing::test_data("save/profile.v1.json");
    newer.replace(newer.find("\"version\": 1"), 12, "\"version\": 9");
    newer.erase(newer.find(",\n  \"checksum\""), std::string::npos);
    newer += "\n}\n";
    storage.put(Saves::kProfile, newer);

    Saves saves(storage, 42, fixed_clock);
    saves.load();
    CHECK(saves.profile_read_only());
    CHECK(saves.profile().best_of("best_score") == 18'250);
    saves.change_profile().best["best_score"].offer(20'000);
    saves.flush();
    CHECK(storage.text(Saves::kProfile) == newer);
    CHECK_FALSE(storage.has(Saves::kProfileBackup));
    CHECK_FALSE(saves.pending());
}

TEST_CASE("saves: writes are grouped, at most one per interval") {
    TestStorage storage;
    Saves       saves(storage, 42, fixed_clock, {.min_interval = 3.0});
    saves.load();
    saves.change_profile().best["best_score"].offer(1);
    saves.update(10.0);
    CHECK(storage.writes == 1); // the first change goes at once

    saves.change_profile().best["best_score"].offer(2);
    saves.update(11.0);
    saves.change_profile().best["best_score"].offer(3);
    saves.update(12.9);
    CHECK(storage.writes == 1);
    CHECK(saves.pending());
    saves.update(13.0);
    CHECK(storage.writes == 3); // backup and document, together
    CHECK_FALSE(saves.pending());
    CHECK(save::read_profile(storage.text(Saves::kProfile))->content.best_of("best_score") == 3);

    // Going to the background does not wait.
    saves.change_profile().best["best_score"].offer(4);
    saves.update(13.5);
    CHECK(saves.pending());
    saves.flush();
    CHECK_FALSE(saves.pending());
}

TEST_CASE("saves: a frame with nothing to write allocates nothing") {
    TestStorage storage;
    Saves       saves(storage, 42, fixed_clock);
    saves.load();
    saves.change_profile().best["best_score"].offer(1);
    saves.update(0.0);
    saves.change_profile().best["best_score"].offer(2); // waits for the interval

    const usize before = testing::allocation_count();
    for (int frame = 1; frame <= 120; ++frame) {
        saves.update(static_cast<Seconds>(frame) / 60.0);
    }
    CHECK(testing::allocation_count() == before);
    CHECK(saves.pending());
}

TEST_CASE("saves: a refused write is kept and tried again") {
    TestStorage storage;
    Saves       saves(storage, 42, fixed_clock, {.min_interval = 3.0});
    saves.load();
    storage.refuse_writes = true;
    saves.change_settings().set("music", false);
    saves.update(0.0);
    CHECK(saves.pending());
    saves.update(1.0); // not before the interval
    storage.refuse_writes = false;
    saves.update(2.0);
    CHECK(saves.pending());
    saves.update(3.0);
    CHECK_FALSE(saves.pending());
    CHECK(save::read_settings(storage.text(Saves::kSettings)));
}

TEST_CASE("saves: the dump logs what the storage holds") {
    TestStorage storage;
    storage.put(Saves::kSettings, testing::test_data("save/settings.v1.json"));
    save::log_dump(storage); // read only: changes nothing
    CHECK(storage.writes == 0);
}
