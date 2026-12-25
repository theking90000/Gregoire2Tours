#include <g2t/platform/storage.hpp>

#include <doctest/doctest.h>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <memory>
#include <random>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

using namespace g2t;
using platform::DataFolderEnvironment;
using platform::HostSystem;
using platform::Storage;
using platform::StorageData;
using platform::StorageErrorKind;
using platform::StorageKind;

namespace {

[[nodiscard]] std::span<const std::byte> bytes_of(std::string_view text) noexcept {
    return std::as_bytes(std::span(text.data(), text.size()));
}

[[nodiscard]] std::string text_of(const StorageData& data) {
    std::string text(data.size(), '\0');
    if (!data.empty()) {
        std::memcpy(text.data(), data.data(), data.size());
    }
    return text;
}

[[nodiscard]] std::string read_text(const Storage& storage, std::string_view name) {
    const auto read = storage.read(name);
    REQUIRE(read.has_value());
    return read ? text_of(*read) : std::string();
}

// A fresh folder of its own under the system's temporary folder, removed
// at the end of the test (tests run in parallel processes).
class TemporaryFolder {
public:
    explicit TemporaryFolder(std::string_view test)
        : path_(std::filesystem::temp_directory_path() /
                std::format("g2t-storage-{}-{}", test, std::random_device{}())) {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }
    ~TemporaryFolder() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }
    TemporaryFolder(const TemporaryFolder&)            = delete;
    TemporaryFolder& operator=(const TemporaryFolder&) = delete;
    TemporaryFolder(TemporaryFolder&&)                 = delete;
    TemporaryFolder& operator=(TemporaryFolder&&)      = delete;

    [[nodiscard]] const std::filesystem::path& path() const noexcept { return path_; }

private:
    std::filesystem::path path_;
};

void write_file(const std::filesystem::path& path, std::string_view text) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file.write(text.data(), static_cast<std::streamsize>(text.size()));
}

// What every storage must do, whatever it keeps its blocks in.
void check_blocks(Storage& storage) {
    CHECK(storage.read("profile.json").error().kind == StorageErrorKind::NotFound);

    REQUIRE(storage.write("profile.json", bytes_of("{\"a\":1}")));
    CHECK(read_text(storage, "profile.json") == "{\"a\":1}");

    REQUIRE(storage.write("profile.json", bytes_of("{}")));
    CHECK(read_text(storage, "profile.json") == "{}");

    // Any byte passes, zeros and high bytes included.
    const std::string binary("\0\x01\xff\x80z", 5);
    REQUIRE(storage.write("blob", bytes_of(binary)));
    CHECK(read_text(storage, "blob") == binary);

    REQUIRE(storage.write("empty", {}));
    CHECK(read_text(storage, "empty").empty());

    REQUIRE(storage.remove("profile.json"));
    CHECK(storage.read("profile.json").error().kind == StorageErrorKind::NotFound);
    CHECK(storage.remove("profile.json")); // nothing to remove is fine
    CHECK(read_text(storage, "blob") == binary);

    CHECK(storage.write("../escape", bytes_of("x")).error().kind == StorageErrorKind::InvalidName);
    CHECK(storage.read("a/b").error().kind == StorageErrorKind::InvalidName);
    CHECK(storage.remove("").error().kind == StorageErrorKind::InvalidName);
}

[[nodiscard]] platform::StorageOptions memory_options() {
    platform::StorageOptions options;
    options.memory = true;
    return options;
}

[[nodiscard]] platform::StorageOptions folder_options(std::filesystem::path folder) {
    platform::StorageOptions options;
    options.folder = std::move(folder);
    return options;
}

} // namespace

TEST_CASE("storage: valid names") {
    CHECK(platform::is_valid_storage_name("profile.json"));
    CHECK(platform::is_valid_storage_name("profile.backup.json"));
    CHECK(platform::is_valid_storage_name("A-b_9"));
    CHECK_FALSE(platform::is_valid_storage_name(""));
    CHECK_FALSE(platform::is_valid_storage_name(".hidden"));
    CHECK_FALSE(platform::is_valid_storage_name("a/b"));
    CHECK_FALSE(platform::is_valid_storage_name("a\\b"));
    CHECK_FALSE(platform::is_valid_storage_name(".."));
    CHECK_FALSE(platform::is_valid_storage_name("é"));
    CHECK_FALSE(
        platform::is_valid_storage_name(std::string(platform::kMaxStorageNameLength + 1, 'a')));
    CHECK(platform::is_valid_storage_name(std::string(platform::kMaxStorageNameLength, 'a')));
}

TEST_CASE("storage: memory keeps blocks until the program ends") {
    const std::unique_ptr<Storage> storage = platform::make_memory_storage();
    CHECK(storage->kind() == StorageKind::Memory);
    CHECK(storage->location("profile.json") == "memory:profile.json");
    check_blocks(*storage);
}

TEST_CASE("storage: disk keeps blocks as files of a folder") {
    const TemporaryFolder          folder("disk");
    const std::unique_ptr<Storage> storage = platform::make_disk_storage(folder.path() / "nested");
    REQUIRE(storage);
    CHECK(storage->kind() == StorageKind::Disk);
    CHECK(std::filesystem::is_directory(folder.path() / "nested"));
    check_blocks(*storage);
    CHECK(storage->location("blob") == (folder.path() / "nested" / "blob").string());

    // Nothing left behind but the blocks themselves.
    usize files = 0;
    for (const auto& entry : std::filesystem::directory_iterator(folder.path() / "nested")) {
        CHECK(entry.path().filename().string().find(".tmp") == std::string::npos);
        ++files;
    }
    CHECK(files == 2); // blob, empty
}

TEST_CASE("storage: disk blocks outlive the storage") {
    const TemporaryFolder folder("reopen");
    {
        const std::unique_ptr<Storage> storage = platform::make_disk_storage(folder.path());
        REQUIRE(storage->write("settings.json", bytes_of("kept")));
    }
    const std::unique_ptr<Storage> storage = platform::make_disk_storage(folder.path());
    CHECK(read_text(*storage, "settings.json") == "kept");
}

TEST_CASE("storage: a write cut in the middle leaves the previous bytes") {
    const TemporaryFolder          folder("cut");
    const std::unique_ptr<Storage> storage = platform::make_disk_storage(folder.path());
    REQUIRE(storage->write("profile.json", bytes_of("{\"coins\":12}")));

    // A power cut during the next write: the bytes went to the temporary
    // file, half of them, and the rename never happened.
    write_file(folder.path() / ".profile.json.tmp", "{\"coi");
    CHECK(read_text(*storage, "profile.json") == "{\"coins\":12}");

    // The next write goes through, over the leftover.
    REQUIRE(storage->write("profile.json", bytes_of("{\"coins\":13}")));
    CHECK(read_text(*storage, "profile.json") == "{\"coins\":13}");
    CHECK_FALSE(std::filesystem::exists(folder.path() / ".profile.json.tmp"));
}

TEST_CASE("storage: a write that fails changes nothing") {
    const TemporaryFolder          folder("fail");
    const std::unique_ptr<Storage> storage = platform::make_disk_storage(folder.path());
    REQUIRE(storage->write("profile.json", bytes_of("old")));

    // The temporary file cannot be created: a folder stands in its way.
    std::filesystem::create_directory(folder.path() / ".profile.json.tmp");
    const auto written = storage->write("profile.json", bytes_of("new"));
    REQUIRE_FALSE(written);
    CHECK(written.error().kind == StorageErrorKind::WriteFailed);
    CHECK(written.error().detail.find("profile.json") != std::string::npos);
    CHECK(read_text(*storage, "profile.json") == "old");
}

TEST_CASE("storage: a block that cannot be read is not mistaken for none") {
    const TemporaryFolder          folder("unreadable");
    const std::unique_ptr<Storage> storage = platform::make_disk_storage(folder.path());
    std::filesystem::create_directory(folder.path() / "profile.json");
    const auto read = storage->read("profile.json");
    REQUIRE_FALSE(read);
    CHECK(read.error().kind == StorageErrorKind::ReadFailed);
}

TEST_CASE("storage: the data folder of each system") {
    const DataFolderEnvironment environment{
        .home          = "/home/ada",
        .xdg_data_home = "/data/ada",
        .app_data      = R"(C:\Users\ada\AppData\Roaming)",
    };
    CHECK(platform::data_folder(HostSystem::MacOS, environment) ==
          std::filesystem::path("/home/ada/Library/Application Support/Gregoire2Tours"));
    CHECK(platform::data_folder(HostSystem::Linux, environment) ==
          std::filesystem::path("/data/ada/Gregoire2Tours"));
    CHECK(platform::data_folder(
              HostSystem::Linux,
              DataFolderEnvironment{.home = "/home/ada", .xdg_data_home = "", .app_data = ""}) ==
          std::filesystem::path("/home/ada/.local/share/Gregoire2Tours"));
    // A relative XDG_DATA_HOME is invalid: ignored.
    CHECK(platform::data_folder(HostSystem::Linux, DataFolderEnvironment{.home = "/home/ada",
                                                                         .xdg_data_home = "data",
                                                                         .app_data      = ""}) ==
          std::filesystem::path("/home/ada/.local/share/Gregoire2Tours"));
    CHECK(platform::data_folder(HostSystem::Windows, environment) ==
          std::filesystem::path(R"(C:\Users\ada\AppData\Roaming)") / "Gregoire2Tours");
    CHECK(platform::data_folder(HostSystem::MacOS, {}).empty());
    CHECK(platform::data_folder(
              HostSystem::Windows,
              DataFolderEnvironment{.home = "/home/ada", .xdg_data_home = "", .app_data = ""})
              .empty());
    CHECK(platform::data_folder(HostSystem::Other, environment).empty());
}

TEST_CASE("storage: open_storage picks memory, a folder, or falls back to memory") {
    CHECK(platform::open_storage(memory_options())->kind() == StorageKind::Memory);

    const TemporaryFolder folder("open");
    const auto            disk = platform::open_storage(folder_options(folder.path() / "save"));
    CHECK(disk->kind() == StorageKind::Disk);
    CHECK(std::filesystem::is_directory(folder.path() / "save"));

    // A file where the folder should be: the game still runs, in memory.
    write_file(folder.path() / "taken", "x");
    CHECK(platform::open_storage(folder_options(folder.path() / "taken"))->kind() ==
          StorageKind::Memory);
}
