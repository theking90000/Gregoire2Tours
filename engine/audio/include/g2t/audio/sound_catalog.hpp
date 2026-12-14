#pragma once

#include <g2t/audio/clip.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/types.hpp>

#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace g2t::audio {

enum class SoundKind : u8 {
    Effect, // one shot, mono
    Loop,   // looped effect (the engine), mono
    Music,  // a music track, stereo, read on the music clock
};

// A sound of assets/sounds.json, written by `just sounds` (tools/audio,
// format in docs/chantiers/C17-audio.md, « Interfaces »).
struct SoundEntry {
    AssetId     id;   // asset_id("sfx.coin")
    std::string name; // "sfx.coin"
    std::string file; // relative to the asset root: "sounds/sfx-coin.ogg"
    SoundKind   kind      = SoundKind::Effect;
    f32         volume    = 1.0f; // the suggested level (C17 decision 14)
    u32         channels  = 1;
    u32         frames    = 0;     // checked once decoded
    bool        essential = false; // loaded first (C17 decision 9)
};

// Every sound of the game, read once at startup. A sound's SoundId is its
// place in the file.
class SoundCatalog {
public:
    // The most sounds (the mixer's clip slots, MixerConfig::sound_slots).
    static constexpr usize kMaxSounds = 64;

    // Parses and checks the file; errors name it and the faulty field:
    // `sounds.json: sounds[3] "sfx.coin": volume: expected a number in [0, 1]`.
    [[nodiscard]] static std::expected<SoundCatalog, std::string> parse(std::string_view json,
                                                                        std::string_view source);

    [[nodiscard]] std::span<const SoundEntry> entries() const noexcept { return entries_; }
    [[nodiscard]] const SoundEntry&           entry(SoundId sound) const noexcept;
    // Invalid when there is no such sound.
    [[nodiscard]] SoundId find(AssetId id) const noexcept;
    // Semitones between two coins of a row (C17 decision 12, `coinSteps`).
    [[nodiscard]] std::span<const i32> coin_steps() const noexcept { return coin_steps_; }

private:
    SoundCatalog() = default;

    std::vector<SoundEntry> entries_;
    std::vector<i32>        coin_steps_;
};

} // namespace g2t::audio
