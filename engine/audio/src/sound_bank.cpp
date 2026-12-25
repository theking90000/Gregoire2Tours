#include <g2t/audio/live_mixer.hpp>
#include <g2t/audio/sound_bank.hpp>
#include <g2t/core/assert.hpp>
#include <g2t/core/log.hpp>

#include <algorithm>
#include <chrono>
#include <format>
#include <span>
#include <string>

namespace g2t::audio {

namespace {

// Frames decoded between two looks at the clock.
constexpr u32 kDecodeSlice = 4096;

} // namespace

SoundBank::SoundBank(platform::FileLoader& files, LiveMixer& mixer, SoundBankSettings settings)
    : files_(&files), mixer_(&mixer), settings_(std::move(settings)) {
    catalog_request_ = files_->request(settings_.catalog_path);
    if (!catalog_request_) {
        log::warning("sound: cannot ask for {}, the game stays silent", settings_.catalog_path);
        catalog_failed_ = true;
    }
}

void SoundBank::update() {
    if (catalog_request_) {
        receive_catalog(*catalog_request_);
    }
    if (!catalog_) {
        return;
    }
    const SoundCatalog& catalog = *catalog_;
    collect(catalog);
    decode(catalog);
    request_next(catalog);
}

bool SoundBank::streamed(const SoundEntry& entry) const noexcept {
    return settings_.fallback_music.is_valid() && entry.kind == SoundKind::Music &&
           !std::ranges::contains(settings_.resident_music, entry.id);
}

void SoundBank::receive_catalog(platform::FileRequest request) {
    if (files_->status(request) == platform::FileStatus::Pending) {
        return;
    }
    auto bytes = files_->take(request);
    catalog_request_.reset();
    if (!bytes) {
        log::warning("sound: {}, the game stays silent", bytes.error().message());
        catalog_failed_ = true;
        return;
    }
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the file's bytes as text
    const std::string_view json(reinterpret_cast<const char*>(bytes->data()), bytes->size());
    auto                   catalog = SoundCatalog::parse(json, settings_.catalog_path);
    if (!catalog) {
        log::warning("sound: {}; the game stays silent", catalog.error());
        catalog_failed_ = true;
        return;
    }
    catalog_           = std::move(*catalog);
    const auto entries = catalog_->entries();
    states_.assign(entries.size(), SoundState::Absent);
    retiring_.assign(entries.size(), 0);
    order_.reserve(entries.size());
    for (usize i = 0; i < entries.size(); ++i) {
        const auto& entry = entries[i];
        if (streamed(entry) || std::ranges::contains(settings_.skip, entry.id)) {
            states_[i] = SoundState::Skipped;
        }
    }
    for (const AssetId id : settings_.first) {
        const SoundId sound = catalog_->find(id);
        if (sound.is_valid() && states_[sound.index] != SoundState::Skipped &&
            !std::ranges::contains(order_, sound.index)) {
            order_.push_back(sound.index);
        }
    }
    firsts_ = order_.size();
    for (const bool essential : {true, false}) {
        for (usize i = 0; i < entries.size(); ++i) {
            const auto sound = static_cast<u16>(i);
            if (entries[i].essential == essential && states_[i] != SoundState::Skipped &&
                !std::ranges::contains(std::span(order_).first(firsts_), sound)) {
                order_.push_back(sound);
            }
        }
    }
    rank_.assign(entries.size(), 0);
    for (usize i = 0; i < order_.size(); ++i) {
        rank_[order_[i]] = static_cast<u16>(i);
    }
    downloads_.reserve(settings_.max_downloads);
    arrived_.reserve(entries.size());
}

void SoundBank::request(AssetId music) {
    const auto sound = find(music);
    if (!sound.is_valid() || !catalog_ || catalog_->entry(sound).kind != SoundKind::Music ||
        states_[sound.index] != SoundState::Skipped ||
        std::ranges::contains(settings_.skip, music)) {
        return;
    }
    // Reuse the consumed part of the queue on subsequent visits.
    auto slot = std::ranges::find(order_, sound.index);
    if (slot != order_.end()) {
        G2T_ASSERT(slot - order_.begin() < static_cast<std::ptrdiff_t>(next_));
        order_.erase(slot);
        --next_;
        // Entries already downloading may also still be waiting for decode.
        for (usize i = firsts_; i < order_.size(); ++i) {
            rank_[order_[i]] = static_cast<u16>(i);
        }
    }
    rank_[sound.index] = static_cast<u16>(order_.size());
    order_.push_back(sound.index);
    states_[sound.index] = SoundState::Absent;
}

AssetId SoundBank::keep_music(AssetId current, AssetId next) {
    if (!catalog_ || !settings_.fallback_music.is_valid()) {
        return current;
    }
    if (!music_dirty_ && current == current_music_ && next == next_music_) {
        return current;
    }
    const auto id_current = find(current);
    if (!id_current.is_valid() || catalog_->entry(id_current).kind != SoundKind::Music ||
        state(id_current) == SoundState::Failed) {
        current = settings_.fallback_music;
    }
    current_music_ = current;
    next_music_    = next;
    music_dirty_   = false;
    for (const auto& entry : catalog_->entries()) {
        if (!streamed(entry)) {
            continue;
        }
        const auto id = find(entry.id);
        const bool obsolete =
            entry.id != current && entry.id != next && state(id) == SoundState::Ready;
        if (retiring_[id.index] != 0 || obsolete) {
            const bool done     = mixer_->clear_clip(id);
            retiring_[id.index] = done ? 0 : 1;
            music_dirty_ |= !done;
            if (done) {
                states_[id.index] = SoundState::Skipped;
            }
        }
    }
    request(current);
    request(next);
    return current;
}

void SoundBank::request_next(const SoundCatalog& catalog) {
    while (next_ < order_.size() && downloads_.size() < settings_.max_downloads) {
        const u16  sound   = order_[next_];
        const auto request = files_->request(catalog.entries()[sound].file);
        if (!request) {
            return; // the loader is full: next frame
        }
        ++next_;
        states_[sound] = SoundState::Loading;
        downloads_.push_back({sound, *request});
    }
}

void SoundBank::collect(const SoundCatalog& catalog) {
    std::erase_if(downloads_, [this, &catalog](const Download& download) {
        if (files_->status(download.request) == platform::FileStatus::Pending) {
            return false;
        }
        auto bytes = files_->take(download.request);
        if (bytes) {
            arrived_.push_back({download.sound, std::move(*bytes)});
        } else {
            fail(catalog, download.sound, bytes.error().message());
        }
        return true;
    });
}

bool SoundBank::open_next(const SoundCatalog& catalog) {
    while (!arrived_.empty()) {
        // The earliest in the loading order first, whatever came in first.
        const auto earliest = std::ranges::min_element(
            arrived_, {}, [this](const Arrived& file) { return rank_[file.sound]; });
        Arrived file = std::move(*earliest);
        arrived_.erase(earliest);
        const SoundEntry& entry  = catalog.entries()[file.sound];
        auto              opened = VorbisDecoder::open(std::move(file.bytes), entry.file);
        if (!opened) {
            fail(catalog, file.sound, opened.error());
        } else if (opened->channels() != entry.channels || opened->frames() != entry.frames) {
            fail(catalog, file.sound,
                 std::format("{} channel(s), {} frames; the catalog says {}, {}",
                             opened->channels(), opened->frames(), entry.channels, entry.frames));
        } else {
            decoder_.emplace(std::move(*opened));
            decoding_ = file.sound;
            return true;
        }
    }
    return false;
}

void SoundBank::decode(const SoundCatalog& catalog) {
    using Clock = std::chrono::steady_clock;
    const bool firsts_pending =
        std::ranges::any_of(std::span(order_).first(firsts_), [this](u16 sound) {
            return states_[sound] != SoundState::Ready && states_[sound] != SoundState::Failed;
        });
    const Seconds budget   = firsts_pending ? settings_.first_budget : settings_.decode_budget;
    const auto    deadline = Clock::now() + std::chrono::duration<f64>(budget);
    for (;;) {
        if (!decoder_ && !open_next(catalog)) {
            return;
        }
        VorbisDecoder& decoder = *decoder_; // NOLINT(bugprone-unchecked-optional-access): just set
        const auto     done    = decoder.decode(kDecodeSlice);
        if (!done) {
            fail(catalog, decoding_, done.error());
            decoder_.reset();
        } else if (*done) {
            mixer_->set_clip({decoding_}, decoder.take());
            states_[decoding_] = SoundState::Ready;
            music_dirty_ |= catalog.entries()[decoding_].kind == SoundKind::Music;
            decoder_.reset();
        }
        if (Clock::now() >= deadline) {
            return;
        }
    }
}

void SoundBank::fail(const SoundCatalog& catalog, u16 sound, std::string_view why) {
    log::warning("sound: {} stays silent: {}", catalog.entries()[sound].name, why);
    states_[sound] = SoundState::Failed;
    music_dirty_   = true;
}

const SoundCatalog* SoundBank::catalog() const noexcept {
    return catalog_ ? &*catalog_ : nullptr;
}

SoundId SoundBank::find(AssetId id) const noexcept {
    return catalog_ ? catalog_->find(id) : SoundId{};
}

SoundState SoundBank::state(SoundId sound) const noexcept {
    return sound.index < states_.size() ? states_[sound.index] : SoundState::Absent;
}

bool SoundBank::essentials_settled() const noexcept {
    if (catalog_failed_) {
        return true;
    }
    if (!catalog_) {
        return false;
    }
    for (usize i = 0; i < states_.size(); ++i) {
        if (catalog_->entries()[i].essential &&
            (states_[i] == SoundState::Absent || states_[i] == SoundState::Loading)) {
            return false;
        }
    }
    return true;
}

bool SoundBank::settled() const noexcept {
    if (catalog_failed_) {
        return true;
    }
    return catalog_ && std::ranges::all_of(states_, [](SoundState state) {
               return state == SoundState::Ready || state == SoundState::Failed ||
                      state == SoundState::Skipped;
           });
}

} // namespace g2t::audio
