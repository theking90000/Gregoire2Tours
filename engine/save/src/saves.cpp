#include <g2t/core/log.hpp>
#include <g2t/core/random.hpp>
#include <g2t/platform/storage.hpp>
#include <g2t/save/saves.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>
#include <format>
#include <span>
#include <utility>

namespace g2t::save {

namespace {

constexpr std::string_view kSettingsDamaged       = "settings.damaged.json";
constexpr std::string_view kSettingsBackupDamaged = "settings.backup.damaged.json";
constexpr std::string_view kProfileDamaged        = "profile.damaged.json";
constexpr std::string_view kProfileBackupDamaged  = "profile.backup.damaged.json";
constexpr usize            kDeviceDigits          = 16;

[[nodiscard]] std::span<const std::byte> bytes_of(std::string_view text) noexcept {
    return std::as_bytes(std::span(text.data(), text.size()));
}

[[nodiscard]] std::string text_of(const platform::StorageData& bytes) {
    std::string text(bytes.size(), '\0');
    std::memcpy(text.data(), bytes.data(), bytes.size());
    return text;
}

[[nodiscard]] bool is_device_id(std::string_view id) noexcept {
    const auto hex = [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); };
    return id.size() == kDeviceDigits && std::ranges::all_of(id, hex);
}

} // namespace

i64 unix_now() noexcept {
    return std::chrono::duration_cast<std::chrono::seconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

std::string_view name(Source source) noexcept {
    switch (source) {
    case Source::New: return "new";
    case Source::Primary: return "file";
    case Source::Backup: return "backup";
    }
    return "?";
}

Saves::Saves(platform::Storage& storage, u64 device_seed, WallClock clock, SavesSettings settings)
    : storage_(&storage), clock_(clock), config_(settings), device_seed_(device_seed) {
}

template <typename Content, typename Read>
void Saves::load_slot(Slot<Content>& slot, std::string_view primary, std::string_view backup,
                      std::string_view damaged, std::string_view backup_damaged, Read read) {
    // True when `name` held a readable document, now in `slot`.
    const auto attempt = [&](std::string_view name, std::string_view aside) {
        const auto bytes = storage_->read(name);
        if (!bytes) {
            if (bytes.error().kind != platform::StorageErrorKind::NotFound) {
                // There is something there: never written over in this run.
                slot.read_only = true;
                log::warning("save: {}; {} is not written in this run, its changes are lost "
                             "when the game closes",
                             bytes.error().detail, primary);
            }
            return false;
        }
        std::string text     = text_of(*bytes);
        auto        document = read(text);
        if (!document) {
            // Set aside, never lost: the player (or a developer) may want it.
            const auto kept = storage_->write(aside, *bytes);
            log::warning("save: {} is damaged ({}); {}", storage_->location(name),
                         document.error().detail,
                         kept ? std::format("set aside as {}", storage_->location(aside))
                              : std::format("could not set it aside: {}", kept.error().detail));
            return false;
        }
        slot.content   = std::move(document->content);
        slot.info      = document->info;
        slot.read_only = slot.read_only || document->newer;
        slot.checked   = document->checked;
        if (!document->checked) {
            log::info("save: {} has no checksum (edited by hand): taken as it is",
                      storage_->location(name));
        }
        if (document->newer) {
            log::warning("save: {} is version {}, newer than this game's: read as far as "
                         "possible, never written back",
                         storage_->location(name), slot.info.version);
        }
        slot.last_written = std::move(text);
        return true;
    };

    if (attempt(primary, damaged)) {
        slot.source = Source::Primary;
    } else if (attempt(backup, backup_damaged)) {
        slot.source = Source::Backup;
        slot.dirty  = !slot.read_only; // puts the document itself back soon
    } else {
        slot.source = Source::New;
    }
    if (slot.source == Source::New) {
        log::info("save: no {} yet, starting from the defaults", primary);
    } else {
        log::info("save: {} from its {} (revision {}, written {} by {})", primary,
                  name(slot.source), slot.info.revision, format_utc(slot.info.saved_at),
                  slot.info.device.empty() ? "?" : slot.info.device);
    }
}

void Saves::load() {
    load_slot(settings_, kSettings, kSettingsBackup, kSettingsDamaged, kSettingsBackupDamaged,
              [](std::string_view text) { return read_settings(text); });
    load_slot(profile_, kProfile, kProfileBackup, kProfileDamaged, kProfileBackupDamaged,
              [](std::string_view text) { return read_profile(text); });

    // This device's id: kept by the settings (never synchronised), else the
    // profile's, else a new one.
    if (is_device_id(settings_.info.device)) {
        device_ = settings_.info.device;
    } else if (is_device_id(profile_.info.device)) {
        device_ = profile_.info.device;
    } else {
        device_ = std::format("{:016x}", mix64(device_seed_));
        log::info("save: this device is {}", device_);
    }
}

void Saves::use_device(std::string_view id) {
    if (device_ != id && is_device_id(id)) {
        device_         = id;
        settings_.dirty = true;
    }
}

Settings& Saves::change_settings() noexcept {
    settings_.dirty = true;
    return settings_.content;
}

Profile& Saves::change_profile() noexcept {
    profile_.dirty = true;
    return profile_.content;
}

bool Saves::pending() const noexcept {
    return settings_.dirty || profile_.dirty;
}

template <typename Content, typename Write>
void Saves::write_slot(Slot<Content>& slot, std::string_view primary, std::string_view backup,
                       Write write) {
    if (!slot.dirty) {
        return;
    }
    slot.written_at = now_;
    if (slot.read_only) {
        slot.dirty = false;
        log::warning("save: {} not written: the device has a newer version of it, or one "
                     "that could not be read",
                     primary);
        return;
    }
    DocumentInfo info = slot.info;
    info.device       = device_;
    info.revision     = slot.info.revision + 1;
    info.saved_at     = clock_();
    std::string text  = write(slot.content, info);

    // The previous sound version becomes the backup (decision 4): a cut
    // during the next write still leaves one of them whole.
    if (!slot.last_written.empty() && slot.last_written != text) {
        if (const auto kept = storage_->write(backup, bytes_of(slot.last_written)); !kept) {
            log::warning("save: backup not written: {}", kept.error().detail);
        }
    }
    if (const auto written = storage_->write(primary, bytes_of(text)); !written) {
        // Kept to try again later; said once until a write goes through.
        if (!slot.failed) {
            log::warning("save: {} (will try again)", written.error().detail);
        }
        slot.failed = true;
        return;
    }
    if (slot.failed) {
        log::info("save: {} written again", primary);
    }
    slot.checked      = true;
    slot.failed       = false;
    slot.dirty        = false;
    slot.info         = std::move(info);
    slot.last_written = std::move(text);
}

void Saves::write_settings_now() {
    write_slot(settings_, kSettings, kSettingsBackup,
               [](const Settings& settings, const DocumentInfo& info) {
                   return write_settings(settings, info);
               });
}

void Saves::write_profile_now() {
    write_slot(profile_, kProfile, kProfileBackup,
               [](const Profile& profile, const DocumentInfo& info) {
                   return write_profile(profile, info);
               });
}

void Saves::update(Seconds now) {
    now_ = now;
    if (settings_.dirty && now - settings_.written_at >= config_.min_interval) {
        write_settings_now();
    }
    if (profile_.dirty && now - profile_.written_at >= config_.min_interval) {
        write_profile_now();
    }
}

void Saves::flush() {
    write_settings_now();
    write_profile_now();
}

void log_dump(const platform::Storage& storage) {
    constexpr std::array kNames{
        Saves::kSettings,
        Saves::kSettingsBackup,
        Saves::kProfile,
        Saves::kProfileBackup,
    };
    for (const std::string_view name : kNames) {
        const auto bytes = storage.read(name);
        if (!bytes) {
            log::info("save dump: {}: {}", storage.location(name),
                      bytes.error().kind == platform::StorageErrorKind::NotFound
                          ? "none"
                          : bytes.error().detail);
            continue;
        }
        log::info("save dump: {} ({} bytes)", storage.location(name), bytes->size());
        // Line by line: a log line has a size limit, the log's writer not.
        const std::string text = text_of(*bytes);
        std::string_view  rest = text;
        while (!rest.empty()) {
            const usize end = rest.find('\n');
            log::write(log::Level::Info, rest.substr(0, end));
            rest = end == std::string_view::npos ? std::string_view() : rest.substr(end + 1);
        }
    }
}

} // namespace g2t::save
