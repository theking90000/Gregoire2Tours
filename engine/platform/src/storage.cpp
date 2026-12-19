#include <g2t/core/log.hpp>
#include <g2t/platform/storage.hpp>

#include "android/android.hpp"
#include "storage_error.hpp"
#include "web/bridge.hpp"

#include <algorithm>
#include <cstdlib>
#include <format>
#include <functional>
#include <map>
#include <system_error>
#include <utility>

namespace g2t::platform {

namespace {

using Fail = std::unexpected<StorageError>;

class MemoryStorage final : public Storage {
public:
    [[nodiscard]] std::expected<StorageData, StorageError>
    read(std::string_view name) const override {
        if (!is_valid_storage_name(name)) {
            return invalid_storage_name(name);
        }
        const auto found = blocks_.find(name);
        if (found == blocks_.end()) {
            return Fail({
                .kind   = StorageErrorKind::NotFound,
                .detail = location(name) + ": none",
            });
        }
        return found->second;
    }

    [[nodiscard]] std::expected<void, StorageError>
    write(std::string_view name, std::span<const std::byte> bytes) override {
        if (!is_valid_storage_name(name)) {
            return invalid_storage_name(name);
        }
        blocks_.insert_or_assign(std::string(name), StorageData(bytes.begin(), bytes.end()));
        return {};
    }

    [[nodiscard]] std::expected<void, StorageError> remove(std::string_view name) override {
        if (!is_valid_storage_name(name)) {
            return invalid_storage_name(name);
        }
        if (const auto found = blocks_.find(name); found != blocks_.end()) {
            blocks_.erase(found);
        }
        return {};
    }

    [[nodiscard]] StorageKind kind() const noexcept override { return StorageKind::Memory; }

    [[nodiscard]] std::string location(std::string_view name) const override {
        return std::format("memory:{}", name);
    }

private:
    std::map<std::string, StorageData, std::less<>> blocks_;
};

// localStorage, through the web bridge. Each byte is one character of the
// stored string: any bytes pass, and the JSON documents (ASCII) read as
// they are in the browser's developer tools.
class BrowserStorage final : public Storage {
public:
    explicit BrowserStorage(std::string prefix) : prefix_(std::move(prefix)) {}

    [[nodiscard]] std::expected<StorageData, StorageError>
    read(std::string_view name) const override {
        if (!is_valid_storage_name(name)) {
            return invalid_storage_name(name);
        }
        const std::string               key   = location(name);
        std::optional<web::StoredBytes> found = web::storage_read(key);
        if (!found) {
            return Fail(
                {.kind = StorageErrorKind::ReadFailed, .detail = key + ": could not be read"});
        }
        if (!found->present) {
            return Fail({
                .kind   = StorageErrorKind::NotFound,
                .detail = key + ": none",
            });
        }
        return std::move(found->bytes);
    }

    [[nodiscard]] std::expected<void, StorageError>
    write(std::string_view name, std::span<const std::byte> bytes) override {
        if (!is_valid_storage_name(name)) {
            return invalid_storage_name(name);
        }
        const std::string key = location(name);
        if (!web::storage_write(key, bytes)) {
            return Fail({
                .kind   = StorageErrorKind::WriteFailed,
                .detail = key + ": refused by the browser (quota, private browsing?)",
            });
        }
        return {};
    }

    [[nodiscard]] std::expected<void, StorageError> remove(std::string_view name) override {
        if (!is_valid_storage_name(name)) {
            return invalid_storage_name(name);
        }
        const std::string key = location(name);
        if (!web::storage_remove(key)) {
            return Fail(
                {.kind = StorageErrorKind::RemoveFailed, .detail = key + ": could not be removed"});
        }
        return {};
    }

    [[nodiscard]] StorageKind kind() const noexcept override { return StorageKind::Browser; }

    [[nodiscard]] std::string location(std::string_view name) const override {
        return prefix_ + std::string(name);
    }

private:
    std::string prefix_;
};

[[nodiscard]] constexpr bool is_name_character(char c) noexcept {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' ||
           c == '-' || c == '_';
}

#ifndef __ANDROID__ // Android has its own folder (default_data_folder())
[[nodiscard]] std::string environment(const char* variable) {
    // NOLINTNEXTLINE(concurrency-mt-unsafe): read once, at start-up, on the main thread
    const char* value = std::getenv(variable);
    return value == nullptr ? std::string() : std::string(value);
}

[[nodiscard]] constexpr HostSystem this_system() noexcept {
#ifdef __EMSCRIPTEN__
    return HostSystem::Other;
#elifdef __APPLE__
    return HostSystem::MacOS;
#elifdef _WIN32
    return HostSystem::Windows;
#elifdef __linux__
    return HostSystem::Linux;
#else
    return HostSystem::Other;
#endif
}
#endif

constexpr std::string_view kGameFolder = "Gregoire2Tours";

[[nodiscard]] std::unique_ptr<Storage> memory_fallback(std::string_view why) {
    log::warning("save: {}; this run keeps its save in memory only (lost when the game closes)",
                 why);
    return make_memory_storage();
}

[[nodiscard]] std::unique_ptr<Storage> open_browser_storage(const StorageOptions& options) {
    if (!web::storage_available()) {
        return memory_fallback("the browser refuses its storage (private browsing, or blocked)");
    }
    log::info("save: in the browser's localStorage, keys {}<name>", options.browser_prefix);
    // Asks the browser to keep the data; the answer is logged by the bridge
    // (Safari may still clear a site unvisited for 7 days, unless the game
    // is installed on the home screen: C30, risks).
    web::request_persistent_storage();
    return std::make_unique<BrowserStorage>(options.browser_prefix);
}

[[nodiscard]] std::unique_ptr<Storage> open_disk_storage(const StorageOptions& options) {
    std::filesystem::path folder = options.folder.empty() ? default_data_folder() : options.folder;
    if (folder.empty()) {
        return memory_fallback("no data folder (HOME is not set)");
    }
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    if (error || !std::filesystem::is_directory(folder, error)) {
        return memory_fallback(std::format("cannot create the folder {} ({})", folder.string(),
                                           error ? error.message() : "not a folder"));
    }
    log::info("save: in {}", folder.string());
    return make_disk_storage(std::move(folder));
}

} // namespace

std::unexpected<StorageError> invalid_storage_name(std::string_view name) {
    return std::unexpected<StorageError>({
        .kind   = StorageErrorKind::InvalidName,
        .detail = std::format("'{}': not a valid storage name", name),
    });
}

bool is_valid_storage_name(std::string_view name) noexcept {
    if (name.empty() || name.size() > kMaxStorageNameLength || name.front() == '.') {
        return false;
    }
    return std::ranges::all_of(name, is_name_character);
}

std::string_view name(StorageKind kind) noexcept {
    switch (kind) {
    case StorageKind::Disk: return "disk";
    case StorageKind::Browser: return "browser";
    case StorageKind::Memory: return "memory";
    }
    return "?";
}

std::unique_ptr<Storage> make_memory_storage() {
    return std::make_unique<MemoryStorage>();
}

std::filesystem::path data_folder(HostSystem system, const DataFolderEnvironment& environment) {
    const std::filesystem::path home(environment.home);
    switch (system) {
    case HostSystem::MacOS:
        return home.empty() ? std::filesystem::path()
                            : home / "Library" / "Application Support" / kGameFolder;
    case HostSystem::Linux:
        // XDG: a relative XDG_DATA_HOME is invalid and must be ignored.
        if (!environment.xdg_data_home.empty() && environment.xdg_data_home.front() == '/') {
            return std::filesystem::path(environment.xdg_data_home) / kGameFolder;
        }
        return home.empty() ? std::filesystem::path() : home / ".local" / "share" / kGameFolder;
    case HostSystem::Windows:
        return environment.app_data.empty()
                   ? std::filesystem::path()
                   : std::filesystem::path(environment.app_data) / kGameFolder;
    case HostSystem::Other: return {};
    }
    return {};
}

std::filesystem::path default_data_folder() {
#ifdef __ANDROID__
    // The app's private folder (C35): no HOME there. It outlives updates of
    // the app, and goes with it.
    return android::internal_data_path();
#else
    return data_folder(this_system(), {
                                          .home          = environment("HOME"),
                                          .xdg_data_home = environment("XDG_DATA_HOME"),
                                          .app_data      = environment("APPDATA"),
                                      });
#endif
}

std::unique_ptr<Storage> open_storage(const StorageOptions& options) {
    if (options.memory) {
        log::info("save: in memory only (--save=memory): nothing is written on the device");
        return make_memory_storage();
    }
    return web::is_browser() ? open_browser_storage(options) : open_disk_storage(options);
}

} // namespace g2t::platform
