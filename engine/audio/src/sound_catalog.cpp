#include <g2t/audio/sound_catalog.hpp>
#include <g2t/core/assert.hpp>

#include <yyjson.h>

#include <format>
#include <memory>
#include <optional>

namespace g2t::audio {

namespace {

constexpr u64 kVersion = 1;

struct DocumentFree {
    void operator()(yyjson_doc* document) const noexcept { yyjson_doc_free(document); }
};
using Document = std::unique_ptr<yyjson_doc, DocumentFree>;
using Fail     = std::unexpected<std::string>;

[[nodiscard]] std::optional<std::string_view> text(const yyjson_val* object,
                                                   const char*       key) noexcept {
    const yyjson_val* value = yyjson_obj_get(object, key);
    if (!yyjson_is_str(value)) {
        return std::nullopt;
    }
    return std::string_view(yyjson_get_str(value), yyjson_get_len(value));
}

[[nodiscard]] std::optional<f64> number(const yyjson_val* object, const char* key) noexcept {
    const yyjson_val* value = yyjson_obj_get(object, key);
    return yyjson_is_num(value) ? std::optional(yyjson_get_num(value)) : std::nullopt;
}

[[nodiscard]] std::optional<u64> whole(const yyjson_val* object, const char* key) noexcept {
    const yyjson_val* value = yyjson_obj_get(object, key);
    return yyjson_is_uint(value) ? std::optional(yyjson_get_uint(value)) : std::nullopt;
}

[[nodiscard]] std::optional<SoundKind> kind_of(std::string_view name) noexcept {
    if (name == "effect") {
        return SoundKind::Effect;
    }
    if (name == "loop") {
        return SoundKind::Loop;
    }
    if (name == "music") {
        return SoundKind::Music;
    }
    return std::nullopt;
}

} // namespace

std::expected<SoundCatalog, std::string> SoundCatalog::parse(std::string_view json,
                                                             std::string_view source) {
    const Document document{yyjson_read(json.data(), json.size(), 0)};
    if (!document) {
        return Fail(std::format("{}: not JSON", source));
    }
    const yyjson_val* root = yyjson_doc_get_root(document.get());
    if (whole(root, "version") != kVersion) {
        return Fail(std::format("{}: version: expected {}", source, kVersion));
    }
    if (whole(root, "sampleRate") != kSampleRate) {
        return Fail(std::format("{}: sampleRate: expected {}", source, kSampleRate));
    }

    SoundCatalog      catalog;
    const yyjson_val* steps = yyjson_obj_get(root, "coinSteps");
    if (!yyjson_is_arr(steps)) {
        return Fail(std::format("{}: coinSteps: expected an array of semitones", source));
    }
    const yyjson_val* step = nullptr;
    usize             i    = 0;
    usize             end  = 0;
    yyjson_arr_foreach(steps, i, end, step) {
        if (!yyjson_is_int(step)) {
            return Fail(std::format("{}: coinSteps[{}]: expected a whole number", source, i));
        }
        catalog.coin_steps_.push_back(static_cast<i32>(yyjson_get_int(step)));
    }

    const yyjson_val* sounds = yyjson_obj_get(root, "sounds");
    if (!yyjson_is_arr(sounds) || yyjson_arr_size(sounds) > kMaxSounds) {
        return Fail(std::format("{}: sounds: expected an array of at most {}", source, kMaxSounds));
    }
    const yyjson_val* sound = nullptr;
    yyjson_arr_foreach(sounds, i, end, sound) {
        const auto name = text(sound, "id");
        if (!name || name->empty()) {
            return Fail(std::format("{}: sounds[{}]: id: expected a name", source, i));
        }
        const auto where = [&](std::string_view field) {
            return std::format("{}: sounds[{}] \"{}\": {}", source, i, *name, field);
        };
        SoundEntry entry;
        entry.id        = asset_id(*name);
        entry.name      = *name;
        const auto file = text(sound, "file");
        if (!file || file->empty()) {
            return Fail(where("file: expected a path"));
        }
        entry.file      = *file;
        const auto kind = kind_of(text(sound, "kind").value_or(""));
        if (!kind) {
            return Fail(where("kind: expected effect, loop or music"));
        }
        entry.kind        = *kind;
        const auto volume = number(sound, "volume");
        if (!volume || *volume < 0.0 || *volume > 1.0) {
            return Fail(where("volume: expected a number in [0, 1]"));
        }
        entry.volume        = static_cast<f32>(*volume);
        const auto channels = whole(sound, "channels");
        if (!channels || *channels < 1 || *channels > kMaxChannels) {
            return Fail(where("channels: expected 1 or 2"));
        }
        entry.channels    = static_cast<u32>(*channels);
        const auto frames = whole(sound, "frames");
        if (!frames || *frames == 0 || *frames > kMaxClipFrames) {
            return Fail(where("frames: expected a length in frames"));
        }
        entry.frames                = static_cast<u32>(*frames);
        const yyjson_val* essential = yyjson_obj_get(sound, "essential");
        if (!yyjson_is_bool(essential)) {
            return Fail(where("essential: expected true or false"));
        }
        entry.essential = yyjson_get_bool(essential);
        if (catalog.find(entry.id).is_valid()) {
            return Fail(where("id: twice in the list (or the same hash)"));
        }
        catalog.entries_.push_back(std::move(entry));
    }
    return catalog;
}

const SoundEntry& SoundCatalog::entry(SoundId sound) const noexcept {
    G2T_ASSERT(sound.index < entries_.size(), "a sound of the catalog");
    return entries_[sound.index];
}

SoundId SoundCatalog::find(AssetId id) const noexcept {
    for (usize i = 0; i < entries_.size(); ++i) {
        if (entries_[i].id == id) {
            return {static_cast<u16>(i)};
        }
    }
    return {};
}

} // namespace g2t::audio
