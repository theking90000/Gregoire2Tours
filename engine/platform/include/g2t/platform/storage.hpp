#pragma once

#include <g2t/core/types.hpp>

#include <cstddef>
#include <expected>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace g2t::platform {

// Named blocks of bytes kept on the device (C30, decision 1): files in the
// user's data folder natively, localStorage in the browser, or memory (tests,
// and the fallback when the device refuses). The storage knows nothing of
// what it keeps: engine/save makes documents of it.
//
// Writes are all-or-nothing: a power cut or a crash in the middle of one
// leaves the previous bytes of that name intact. Calls happen on the main
// thread, only at useful moments (never every frame); each one may allocate.

// Names are short and plain: letters, digits, `.`, `-` and `_`, at most
// kMaxStorageNameLength characters, never starting with `.` (no folders, no
// hidden files, the same keys on every device).
inline constexpr usize kMaxStorageNameLength = 64;

[[nodiscard]] bool is_valid_storage_name(std::string_view name) noexcept;

enum class StorageKind : u8 {
    Disk,    // files in a folder (natively)
    Browser, // the page's localStorage
    Memory,  // nothing outlives the program
};

[[nodiscard]] std::string_view name(StorageKind kind) noexcept;

enum class StorageErrorKind : u8 {
    NotFound,     // nothing was ever written under that name (or it was removed)
    InvalidName,  // see is_valid_storage_name()
    ReadFailed,   // there is something, but it could not be read
    WriteFailed,  // nothing was changed: disk full, no permission, quota…
    RemoveFailed, // the block is still there
};

struct StorageError {
    StorageErrorKind kind = StorageErrorKind::ReadFailed;
    std::string      detail; // one readable line for the log, with the place and the reason
};

using StorageData = std::vector<std::byte>;

class Storage {
public:
    Storage()                          = default;
    Storage(const Storage&)            = delete;
    Storage& operator=(const Storage&) = delete;
    Storage(Storage&&)                 = delete;
    Storage& operator=(Storage&&)      = delete;
    virtual ~Storage()                 = default;

    // The bytes last written under `name`; NotFound when there are none.
    [[nodiscard]] virtual std::expected<StorageData, StorageError>
    read(std::string_view name) const = 0;

    // Replaces the bytes under `name`, all or nothing.
    [[nodiscard]] virtual std::expected<void, StorageError>
    write(std::string_view name, std::span<const std::byte> bytes) = 0;

    // Forgets `name`; no error when there was nothing.
    [[nodiscard]] virtual std::expected<void, StorageError> remove(std::string_view name) = 0;

    [[nodiscard]] virtual StorageKind kind() const noexcept = 0;

    // Where a block lives, for the log: a file's full path, a localStorage
    // key, `memory:<name>`.
    [[nodiscard]] virtual std::string location(std::string_view name) const = 0;
};

// Kept in memory only. Also what open_storage() falls back to.
[[nodiscard]] std::unique_ptr<Storage> make_memory_storage();

// Files in `directory` (created when missing), natively. Each write goes to
// `.<name>.tmp`, is forced to the disk, then renamed over `<name>`, and the
// folder is forced to the disk too (C30, decision 4). Not available in the
// browser (null there).
[[nodiscard]] std::unique_ptr<Storage> make_disk_storage(std::filesystem::path directory);

// The operating systems whose data folder is known (decision 2).
enum class HostSystem : u8 { MacOS, Linux, Windows, Other };

// The environment the data folder is found from.
struct DataFolderEnvironment {
    std::string home;          // HOME
    std::string xdg_data_home; // XDG_DATA_HOME (Linux)
    std::string app_data;      // APPDATA (Windows)
};

// The game's folder inside the system's data folder: macOS
// `~/Library/Application Support/Gregoire2Tours`, Linux
// `$XDG_DATA_HOME/Gregoire2Tours` (else `~/.local/share/Gregoire2Tours`),
// Windows `%APPDATA%\Gregoire2Tours`. Empty when the environment does not
// say (no HOME…).
[[nodiscard]] std::filesystem::path data_folder(HostSystem                   system,
                                                const DataFolderEnvironment& environment);

// data_folder() for this program's system and environment; empty in the
// browser. On Android, the app's private folder (C35).
[[nodiscard]] std::filesystem::path default_data_folder();

struct StorageOptions {
    // Keep nothing on the device (`--save=memory`): to try things without
    // touching the real save.
    bool memory = false;
    // Natively, another folder than default_data_folder() (`--save-dir=`).
    // Ignored in the browser.
    std::filesystem::path folder;
    // The localStorage keys are `<browser_prefix><name>`.
    std::string browser_prefix = "gregoire2tours/";
};

// The device's storage: the data folder natively, localStorage in the
// browser (which is asked to keep the data: navigator.storage.persist()).
// When the device refuses (no folder, private browsing, quota, storage
// blocked), memory storage, said in the log: the game keeps running. Logs
// where the data lives.
[[nodiscard]] std::unique_ptr<Storage> open_storage(const StorageOptions& options);

} // namespace g2t::platform
