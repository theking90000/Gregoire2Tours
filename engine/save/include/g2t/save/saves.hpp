#pragma once

#include <g2t/core/types.hpp>
#include <g2t/save/documents.hpp>

#include <string>
#include <string_view>

namespace g2t::platform {
class Storage;
}

namespace g2t::save {

// The wall clock, Unix seconds (the documents' dates, Latest's `at`).
using WallClock = i64 (*)() noexcept;
[[nodiscard]] i64 unix_now() noexcept;

struct SavesSettings {
    // At most one write of a document this often (decision 8): changes in
    // between are written together. flush() does not wait.
    Seconds min_interval = 3.0;
};

// Where a document came from when the save was read.
enum class Source : u8 {
    New,     // nothing on the device (or nothing readable): defaults
    Primary, // its file
    Backup,  // its backup: the file was missing or damaged
};

[[nodiscard]] std::string_view name(Source source) noexcept;

// The save of the game (C30): the settings and the profile, kept in a
// platform::Storage as `settings.json` and `profile.json`.
//
// - Each write keeps the previous sound version as `<doc>.backup.json`
//   (decision 4). A damaged document is set aside as `<doc>.damaged.json`
//   (`<doc>.backup.damaged.json` for its backup), never overwritten
//   silently; the backup is then used, else the defaults (decision 5).
// - A document written by a newer game is read as far as possible and
//   never written back (decision 7). Nor is one the storage could not read
//   (there is something, but reading failed): writing over it would lose
//   it, so this run keeps its changes in memory only.
// - Writes happen only when something changed, at most once per
//   `min_interval` (update(), every frame: nothing allocated when there is
//   nothing to write), and at once on flush() (the game going to the
//   background or closing, decision 8).
// - Nothing ever stops the game: every failure is logged and the game goes
//   on with what it has.
class Saves {
public:
    // `device_seed`: random bits for this device's id when the save has
    // none yet (decision 9).
    Saves(platform::Storage& storage, u64 device_seed, WallClock clock = unix_now,
          SavesSettings settings = {});

    // Reads both documents (once, at start-up); logs where they came from.
    void load();

    [[nodiscard]] const Settings& settings() const noexcept { return settings_.content; }
    [[nodiscard]] const Profile&  profile() const noexcept { return profile_.content; }

    // To change a document: the change is written by a later update() or
    // flush(). A changed setting never rewrites the profile, and the other
    // way round.
    [[nodiscard]] Settings& change_settings() noexcept;
    [[nodiscard]] Profile&  change_profile() noexcept;

    // This device's id: 16 hexadecimal digits.
    [[nodiscard]] std::string_view device() const noexcept { return device_; }
    // The wall clock it was given (Unix seconds): a Latest's `at` (C15, the
    // livery worn).
    [[nodiscard]] i64    wall_time() const noexcept { return clock_(); }
    [[nodiscard]] Source source_of_settings() const noexcept { return settings_.source; }
    [[nodiscard]] Source source_of_profile() const noexcept { return profile_.source; }
    // Never written back: a newer version, or a block that could not be read.
    [[nodiscard]] bool settings_read_only() const noexcept { return settings_.read_only; }
    [[nodiscard]] bool profile_read_only() const noexcept { return profile_.read_only; }

    // A linked device uses a stable id derived from its public key for new
    // counters. Earlier lines keep their ids: renaming would double count.
    void               use_device(std::string_view id);
    [[nodiscard]] bool profile_checked() const noexcept { return profile_.checked; }
    [[nodiscard]] bool profile_pending() const noexcept { return profile_.dirty; }
    [[nodiscard]] u64  profile_revision() const noexcept { return profile_.info.revision; }
    // Exact bytes of the last successful local write, valid until the next one.
    [[nodiscard]] std::string_view profile_text() const noexcept { return profile_.last_written; }

    // Changes not written yet.
    [[nodiscard]] bool pending() const noexcept;

    // Every frame: writes what changed when `min_interval` has passed since
    // the last write. `now`: any steady clock in seconds.
    void update(Seconds now);

    // Writes what changed, now.
    void flush();

    // What a document is kept as: `<doc>.json` and its backup.
    static constexpr std::string_view kSettings       = "settings.json";
    static constexpr std::string_view kSettingsBackup = "settings.backup.json";
    static constexpr std::string_view kProfile        = "profile.json";
    static constexpr std::string_view kProfileBackup  = "profile.backup.json";

private:
    template <typename Content>
    struct Slot {
        Content      content;
        DocumentInfo info;
        Source       source    = Source::New;
        bool         read_only = false; // a newer version, or unreadable: never written
        bool         checked   = true;
        bool         dirty     = false;
        bool         failed    = false; // the last write failed (logged once)
        std::string  last_written;      // the text on the device: the next backup
        Seconds      written_at = -1.0e9;
    };

    template <typename Content, typename Read>
    void load_slot(Slot<Content>& slot, std::string_view primary, std::string_view backup,
                   std::string_view damaged, std::string_view backup_damaged, Read read);
    template <typename Content, typename Write>
    void write_slot(Slot<Content>& slot, std::string_view primary, std::string_view backup,
                    Write write);
    void write_settings_now();
    void write_profile_now();

    platform::Storage* storage_;
    WallClock          clock_;
    SavesSettings      config_;
    u64                device_seed_;
    std::string        device_;
    Slot<Settings>     settings_;
    Slot<Profile>      profile_;
    Seconds            now_ = 0.0;
};

// Logs what the storage holds of the save, as it is (`--save-dump`): each
// document and its backup, with where it lives.
void log_dump(const platform::Storage& storage);

} // namespace g2t::save
