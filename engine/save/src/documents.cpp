#include <g2t/save/documents.hpp>

#include <yyjson.h>

#include <limits>
#include <utility>

namespace g2t::save {

namespace {

constexpr const char* kValuesKey   = "values";
constexpr const char* kBestKey     = "best";
constexpr const char* kSetsKey     = "sets";
constexpr const char* kCountersKey = "counters";
constexpr const char* kLatestKey   = "latest";
constexpr const char* kValueKey    = "value";
constexpr const char* kAtKey       = "at";
constexpr const char* kDeviceKey   = "device";

constexpr Format kSettingsFormat{.name = "settings", .version = 1, .migrations = {}};
constexpr Format kProfileFormat{.name = "profile", .version = 1, .migrations = {}};

// ----------------------------------------------------------------- writing

[[nodiscard]] yyjson_mut_val* text_value(yyjson_mut_doc* doc, std::string_view text) {
    return yyjson_mut_strncpy(doc, text.data(), text.size());
}

// Adds `value` under a key that is not a literal: yyjson keeps a key's
// pointer, so the key is copied into the document first.
void add(yyjson_mut_doc* doc, yyjson_mut_val* object, std::string_view key, yyjson_mut_val* value) {
    yyjson_mut_obj_add(object, text_value(doc, key), value);
}

[[nodiscard]] yyjson_mut_val* setting_value(yyjson_mut_doc* doc, const SettingValue& value) {
    struct Visitor {
        yyjson_mut_doc* doc;
        yyjson_mut_val* operator()(bool flag) const { return yyjson_mut_bool(doc, flag); }
        yyjson_mut_val* operator()(i64 number) const { return yyjson_mut_sint(doc, number); }
        yyjson_mut_val* operator()(f64 number) const { return yyjson_mut_real(doc, number); }
        yyjson_mut_val* operator()(const std::string& text) const { return text_value(doc, text); }
    };
    return std::visit(Visitor{doc}, value);
}

// ----------------------------------------------------------------- reading

[[nodiscard]] std::string_view key_text(const yyjson_mut_val* key) noexcept {
    return {yyjson_mut_get_str(key), yyjson_mut_get_len(key)};
}

// Calls `visit(key, value)` for each member of `object` (nothing when it is
// not an object).
template <typename Visit>
void for_each_member(yyjson_mut_val* object, const Visit& visit) {
    yyjson_mut_obj_iter iterator;
    if (!yyjson_mut_obj_iter_init(object, &iterator)) {
        return;
    }
    while (yyjson_mut_val* key = yyjson_mut_obj_iter_next(&iterator)) {
        visit(key_text(key), yyjson_mut_obj_iter_get_val(key));
    }
}

[[nodiscard]] std::optional<i64> whole(const yyjson_mut_val* value) noexcept {
    if (yyjson_mut_is_sint(value)) {
        return yyjson_mut_get_sint(value);
    }
    if (yyjson_mut_is_uint(value) &&
        yyjson_mut_get_uint(value) <= static_cast<u64>(std::numeric_limits<i64>::max())) {
        return static_cast<i64>(yyjson_mut_get_uint(value));
    }
    return std::nullopt;
}

[[nodiscard]] std::optional<std::string_view> as_text(const yyjson_mut_val* value) noexcept {
    if (!yyjson_mut_is_str(value)) {
        return std::nullopt;
    }
    return std::string_view(yyjson_mut_get_str(value), yyjson_mut_get_len(value));
}

[[nodiscard]] std::optional<SettingValue> read_setting(const yyjson_mut_val* value) {
    if (yyjson_mut_is_bool(value)) {
        return SettingValue(yyjson_mut_get_bool(value));
    }
    if (const auto number = whole(value)) {
        return SettingValue(*number);
    }
    if (yyjson_mut_is_real(value)) {
        return SettingValue(yyjson_mut_get_real(value));
    }
    if (const auto word = as_text(value)) {
        return SettingValue(std::string(*word));
    }
    return std::nullopt;
}

template <typename Content>
[[nodiscard]] Loaded<Content> loaded(const JsonDocument& document, Content content) {
    return {
        .content = std::move(content),
        .info    = document.info(),
        .newer   = document.newer(),
        .checked = document.checked(),
    };
}

} // namespace

// ------------------------------------------------------------- the content

bool Settings::flag(std::string_view key, bool fallback) const noexcept {
    const auto found = values.find(key);
    if (found == values.end()) {
        return fallback;
    }
    const bool* value = std::get_if<bool>(&found->second);
    return value != nullptr ? *value : fallback;
}

std::optional<i64> Settings::number(std::string_view key) const noexcept {
    const auto found = values.find(key);
    if (found == values.end()) {
        return std::nullopt;
    }
    const i64* value = std::get_if<i64>(&found->second);
    return value != nullptr ? std::optional<i64>{*value} : std::nullopt;
}

std::string_view Settings::word(std::string_view key) const noexcept {
    const auto found = values.find(key);
    if (found == values.end()) {
        return {};
    }
    const std::string* value = std::get_if<std::string>(&found->second);
    return value != nullptr ? std::string_view{*value} : std::string_view{};
}

bool Settings::has(std::string_view key) const noexcept {
    return values.contains(key);
}

bool Settings::erase(std::string_view key) noexcept {
    const auto found = values.find(key);
    if (found == values.end()) {
        return false;
    }
    values.erase(found);
    return true;
}

void Settings::set(std::string_view key, SettingValue value) {
    values.insert_or_assign(std::string(key), std::move(value));
}

i64 Profile::best_of(std::string_view key) const noexcept {
    const auto found = best.find(key);
    return found == best.end() ? 0 : found->second.value;
}

bool Profile::has(std::string_view key, std::string_view id) const noexcept {
    const auto found = sets.find(key);
    return found != sets.end() && found->second.contains(id);
}

u64 Profile::total(std::string_view key) const noexcept {
    const auto found = counters.find(key);
    return found == counters.end() ? 0 : found->second.total();
}

std::string_view Profile::latest_of(std::string_view key) const noexcept {
    const auto found = latest.find(key);
    return found == latest.end() ? std::string_view() : std::string_view(found->second.value);
}

namespace {

// Merges two maps of mergeable fields key by key: a key of one side only is
// kept as it is.
template <typename Field>
[[nodiscard]] std::map<std::string, Field, std::less<>>
merge_fields(const std::map<std::string, Field, std::less<>>& a,
             const std::map<std::string, Field, std::less<>>& b) {
    std::map<std::string, Field, std::less<>> both = a;
    for (const auto& [key, field] : b) {
        const auto found = both.find(key);
        if (found == both.end()) {
            both.emplace(key, field);
        } else {
            found->second = merge(found->second, field);
        }
    }
    return both;
}

} // namespace

Profile merge(const Profile& a, const Profile& b) {
    return {
        .best     = merge_fields(a.best, b.best),
        .sets     = merge_fields(a.sets, b.sets),
        .counters = merge_fields(a.counters, b.counters),
        .latest   = merge_fields(a.latest, b.latest),
    };
}

// ------------------------------------------------------------ the documents

const Format& settings_format() noexcept {
    return kSettingsFormat;
}

const Format& profile_format() noexcept {
    return kProfileFormat;
}

std::string write_settings(const Settings& settings, const DocumentInfo& info) {
    const JsonDocument document = new_document(kSettingsFormat, info);
    yyjson_mut_doc*    doc      = document.document();
    yyjson_mut_val*    values   = yyjson_mut_obj_add_obj(doc, document.root(), kValuesKey);
    for (const auto& [key, value] : settings.values) {
        add(doc, values, key, setting_value(doc, value));
    }
    return write_document(document);
}

std::expected<Loaded<Settings>, ReadError> read_settings(std::string_view text) {
    auto document = read_document(text, kSettingsFormat);
    if (!document) {
        return std::unexpected(std::move(document.error()));
    }
    Settings settings;
    for_each_member(yyjson_mut_obj_get(document->root(), kValuesKey),
                    [&](std::string_view key, yyjson_mut_val* value) {
                        if (auto setting = read_setting(value)) {
                            settings.set(key, std::move(*setting));
                        }
                    });
    return loaded(*document, std::move(settings));
}

std::string write_profile(const Profile& profile, const DocumentInfo& info) {
    const JsonDocument document = new_document(kProfileFormat, info);
    yyjson_mut_doc*    doc      = document.document();
    yyjson_mut_val*    root     = document.root();

    yyjson_mut_val* best = yyjson_mut_obj_add_obj(doc, root, kBestKey);
    for (const auto& [key, field] : profile.best) {
        add(doc, best, key, yyjson_mut_sint(doc, field.value));
    }
    yyjson_mut_val* sets = yyjson_mut_obj_add_obj(doc, root, kSetsKey);
    for (const auto& [key, field] : profile.sets) {
        yyjson_mut_val* ids = yyjson_mut_arr(doc);
        for (const std::string& id : field.ids) {
            yyjson_mut_arr_append(ids, text_value(doc, id));
        }
        add(doc, sets, key, ids);
    }
    yyjson_mut_val* counters = yyjson_mut_obj_add_obj(doc, root, kCountersKey);
    for (const auto& [key, field] : profile.counters) {
        yyjson_mut_val* lines = yyjson_mut_obj(doc);
        for (const auto& [device, count] : field.per_device) {
            add(doc, lines, device, yyjson_mut_uint(doc, count));
        }
        add(doc, counters, key, lines);
    }
    yyjson_mut_val* latest = yyjson_mut_obj_add_obj(doc, root, kLatestKey);
    for (const auto& [key, field] : profile.latest) {
        yyjson_mut_val* choice = yyjson_mut_obj(doc);
        yyjson_mut_obj_add_val(doc, choice, kValueKey, text_value(doc, field.value));
        yyjson_mut_obj_add_sint(doc, choice, kAtKey, field.at);
        yyjson_mut_obj_add_val(doc, choice, kDeviceKey, text_value(doc, field.device));
        add(doc, latest, key, choice);
    }
    return write_document(document);
}

std::expected<Loaded<Profile>, ReadError> read_profile(std::string_view text) {
    auto document = read_document(text, kProfileFormat);
    if (!document) {
        return std::unexpected(std::move(document.error()));
    }
    const yyjson_mut_val* root = document->root();
    Profile               profile;

    for_each_member(yyjson_mut_obj_get(root, kBestKey),
                    [&](std::string_view key, yyjson_mut_val* value) {
                        if (const auto number = whole(value)) {
                            profile.best.insert_or_assign(std::string(key), Highest{*number});
                        }
                    });
    for_each_member(yyjson_mut_obj_get(root, kSetsKey),
                    [&](std::string_view key, yyjson_mut_val* value) {
                        yyjson_mut_arr_iter iterator;
                        if (!yyjson_mut_arr_iter_init(value, &iterator)) {
                            return;
                        }
                        IdSet& set = profile.sets[std::string(key)];
                        while (const yyjson_mut_val* id = yyjson_mut_arr_iter_next(&iterator)) {
                            if (const auto word = as_text(id)) {
                                set.add(*word);
                            }
                        }
                    });
    for_each_member(yyjson_mut_obj_get(root, kCountersKey),
                    [&](std::string_view key, yyjson_mut_val* value) {
                        DeviceCounter counter;
                        for_each_member(value, [&](std::string_view device, yyjson_mut_val* count) {
                            if (yyjson_mut_is_uint(count)) {
                                counter.per_device.insert_or_assign(std::string(device),
                                                                    yyjson_mut_get_uint(count));
                            }
                        });
                        profile.counters.insert_or_assign(std::string(key), std::move(counter));
                    });
    for_each_member(
        yyjson_mut_obj_get(root, kLatestKey), [&](std::string_view key, yyjson_mut_val* value) {
            const auto choice = as_text(yyjson_mut_obj_get(value, kValueKey));
            const auto at     = whole(yyjson_mut_obj_get(value, kAtKey));
            const auto device = as_text(yyjson_mut_obj_get(value, kDeviceKey));
            if (choice && at && device) {
                profile.latest.insert_or_assign(
                    std::string(key), Latest{std::string(*choice), *at, std::string(*device)});
            }
        });
    return loaded(*document, std::move(profile));
}

} // namespace g2t::save
