#pragma once

#include <g2t/audio/clip.hpp>
#include <g2t/audio/sound_catalog.hpp>
#include <g2t/audio/vorbis.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/types.hpp>
#include <g2t/platform/file.hpp>

#include <optional>
#include <string>
#include <vector>

namespace g2t::audio {

class LiveMixer;

enum class SoundState : u8 {
    Absent,  // not asked for yet
    Loading, // downloading, waiting to be decoded, or being decoded
    Ready,   // in the mixer
    Failed,  // logged; the sound stays silent, the game goes on
    Skipped, // not wanted by the game (SoundBankSettings::skip): never loaded
};

struct SoundBankSettings {
    std::string catalog_path  = "sounds.json"; // relative to the loader's root
    usize       max_downloads = 4;
    // Decoding time per update(): a music takes several frames, never a
    // stall (stb_vorbis decodes about 1 s of stereo per few ms on a phone).
    Seconds decode_budget = 0.002;
    // Sounds loaded before all others, in this order (C17: the menus' music,
    // heard on the title screen), and the decoding time per update() until
    // they are all in: a few frames of a quiet screen rather than a
    // silent title.
    // NOLINTNEXTLINE(readability-redundant-member-init): lets designated initializers leave it out
    std::vector<AssetId> first{};
    Seconds              first_budget = 0.006;
    // Sounds the game does not use (C17: the plane's engine, unless asked
    // for): never downloaded nor decoded.
    // NOLINTNEXTLINE(readability-redundant-member-init): lets designated initializers leave it out
    std::vector<AssetId> skip{};
    // A valid fallback enables on-demand music, except pinned tracks.
    AssetId fallback_music{};
    // NOLINTNEXTLINE(readability-redundant-member-init): designated defaults
    std::vector<AssetId> resident_music{};
};

// Loads the game's sounds (C17 decision 9): the catalog, then the sounds
// asked for first, the essential sounds (effects), then the others (music)
// in the catalog's order; downloads arriving out of order are decoded in
// that order. Each
// file is decoded a slice at a time within a time budget per frame and
// handed to the mixer once whole. A missing or broken sound is logged and
// stays silent: sound never stops the game.
class SoundBank {
public:
    SoundBank(platform::FileLoader& files, LiveMixer& mixer, SoundBankSettings settings = {});

    // Collects the files that arrived, decodes within the budget, asks for
    // the next files. Once per frame, after the loader's update().
    void update();
    // Race music only. Menu and chase are always resident.
    void    request(AssetId music);
    AssetId keep_music(AssetId current, AssetId next);

    // Null until the catalog is read (and if it cannot be).
    [[nodiscard]] const SoundCatalog* catalog() const noexcept;
    // Invalid until the catalog is read, or for a sound it does not have.
    [[nodiscard]] SoundId    find(AssetId id) const noexcept;
    [[nodiscard]] SoundState state(SoundId sound) const noexcept;
    // Every essential sound Ready, Failed or Skipped (or no catalog to be had).
    [[nodiscard]] bool essentials_settled() const noexcept;
    // Every sound Ready, Failed or Skipped.
    [[nodiscard]] bool settled() const noexcept;

private:
    struct Download {
        u16                   sound = 0;
        platform::FileRequest request;
    };
    struct Arrived {
        u16                    sound = 0;
        std::vector<std::byte> bytes;
    };

    [[nodiscard]] bool streamed(const SoundEntry& entry) const noexcept;
    void               receive_catalog(platform::FileRequest request);
    void               request_next(const SoundCatalog& catalog);
    void               collect(const SoundCatalog& catalog);
    // Opens the next file that arrived; false when none is left.
    bool open_next(const SoundCatalog& catalog);
    void decode(const SoundCatalog& catalog);
    void fail(const SoundCatalog& catalog, u16 sound, std::string_view why);

    platform::FileLoader*                files_; // never null
    LiveMixer*                           mixer_; // never null
    SoundBankSettings                    settings_;
    std::optional<platform::FileRequest> catalog_request_;
    std::optional<SoundCatalog>          catalog_;
    bool                                 catalog_failed_ = false;
    std::vector<SoundState>              states_;
    std::vector<u8>                      retiring_;
    AssetId                              current_music_;
    AssetId                              next_music_;
    bool                                 music_dirty_ = true;
    std::vector<u16>                     order_;      // first, essentials, others
    std::vector<u16>                     rank_;       // each sound's place in order_
    usize                                firsts_ = 0; // how many of order_ were asked first
    usize                                next_   = 0;
    std::vector<Download>                downloads_;
    std::vector<Arrived>                 arrived_; // in arrival order
    std::optional<VorbisDecoder>         decoder_;
    u16                                  decoding_ = 0;
};

} // namespace g2t::audio
