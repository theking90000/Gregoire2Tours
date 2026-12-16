#pragma once

#include <g2t/core/types.hpp>
#include <g2t/save/json_document.hpp>
#include <g2t/save/mergeable.hpp>

#include <expected>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace g2t::save {

// The two documents of the save (C30, decision 11). C30 makes the
// container; what goes in (which keys) is C14's and C15's.

// What every document carries besides its content (decision 9).
struct DocumentInfo {
    u32         version = 0;  // the document's format
    std::string device;       // the device that wrote it: 16 hexadecimal digits
    u64         revision = 0; // writes of this document so far
    i64         saved_at = 0; // when, Unix seconds (written as UTC text)

    friend bool operator==(const DocumentInfo&, const DocumentInfo&) = default;
};

// A setting: a switch, a number, or a word.
using SettingValue = std::variant<bool, i64, f64, std::string>;

// This device's settings (sound, later quality): never synchronised; a
// changed setting never rewrites the profile.
struct Settings {
    std::map<std::string, SettingValue, std::less<>> values;

    [[nodiscard]] bool flag(std::string_view key, bool fallback) const noexcept;
    // A whole number; none when absent or not one.
    [[nodiscard]] std::optional<i64> number(std::string_view key) const noexcept;
    // A word; empty when absent or not one.
    [[nodiscard]] std::string_view word(std::string_view key) const noexcept;
    [[nodiscard]] bool             has(std::string_view key) const noexcept;
    void                           set(std::string_view key, SettingValue value);
    // True when it was there.
    bool erase(std::string_view key) noexcept;

    friend bool operator==(const Settings&, const Settings&) = default;
};

// The player's progression: the only document synchronised later (C28).
// Every field is one of the four mergeable kinds, by name: `best`
// (Highest), `sets` (IdSet), `counters` (DeviceCounter), `latest` (Latest).
struct Profile {
    std::map<std::string, Highest, std::less<>>       best;
    std::map<std::string, IdSet, std::less<>>         sets;
    std::map<std::string, DeviceCounter, std::less<>> counters;
    std::map<std::string, Latest, std::less<>>        latest;

    // Reading: 0, false, empty when the key is absent.
    [[nodiscard]] i64              best_of(std::string_view key) const noexcept;
    [[nodiscard]] bool             has(std::string_view key, std::string_view id) const noexcept;
    [[nodiscard]] u64              total(std::string_view key) const noexcept;
    [[nodiscard]] std::string_view latest_of(std::string_view key) const noexcept;

    friend bool operator==(const Profile&, const Profile&) = default;
};

// Every field of both, by its own rule: nothing either had is lost.
[[nodiscard]] Profile merge(const Profile& a, const Profile& b);

// The documents' formats: `settings` and `profile`, version 1. A change of
// format raises the version and adds a migration (json_document.hpp), with
// a sample of the old version in tests/data/save/.
[[nodiscard]] const Format& settings_format() noexcept;
[[nodiscard]] const Format& profile_format() noexcept;

// A document as read from the device.
template <typename Content>
struct Loaded {
    Content      content;
    DocumentInfo info;
    bool         newer   = false; // written by a newer game: never written back
    bool         checked = true;  // false: no checksum, edited by hand
};

// The documents' text, and back. Reading takes what it can from a newer
// version and ignores what it does not know.
[[nodiscard]] std::string write_settings(const Settings& settings, const DocumentInfo& info);
[[nodiscard]] std::expected<Loaded<Settings>, ReadError> read_settings(std::string_view text);
[[nodiscard]] std::string write_profile(const Profile& profile, const DocumentInfo& info);
[[nodiscard]] std::expected<Loaded<Profile>, ReadError> read_profile(std::string_view text);

} // namespace g2t::save
