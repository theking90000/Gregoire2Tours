#pragma once

#include <g2t/core/types.hpp>

#include <vector>

namespace g2t::audio {

// The rate of every sound file of the game (C17 decision 11). The mixer reads
// clips at this rate whatever the output's: the music's clock counts frames
// of it (C17 decision 16: a bar of 144 bpm is 73 500 of them).
inline constexpr u32 kSampleRate = 44'100;

// The most channels of a clip: mono (effects, the engine) or stereo (music).
inline constexpr u32 kMaxChannels = 2;

// The longest clip, in frames (about 100 minutes): anything longer is a
// broken file.
inline constexpr u32 kMaxClipFrames = 268'435'456u;

// A decoded sound: 16-bit samples, interleaved (left, right for stereo), at
// kSampleRate. Decoded once at load (VorbisDecoder), then only read by the
// mixer. 16 bits rather than floats: half the memory (the three music tracks
// are 12 MB so), converted while mixing.
struct Clip {
    u32              channels = 0; // 1 or 2; 0 for an empty clip
    u32              frames   = 0; // samples per channel
    std::vector<i16> samples;      // frames * channels

    [[nodiscard]] bool empty() const noexcept { return frames == 0; }
};

// Is it a clip the mixer can play: 1 or 2 channels, as many samples as its
// frames say, at least one frame.
[[nodiscard]] bool is_playable(const Clip& clip) noexcept;

// Index of a sound in the mixer's clip table and in the sound catalog
// (SoundCatalog: the order of assets/sounds.json). Invalid by default.
struct SoundId {
    static constexpr u16 kNone = 0xFFFF;

    u16 index = kNone;

    [[nodiscard]] constexpr bool is_valid() const noexcept { return index != kNone; }

    friend constexpr bool operator==(const SoundId&, const SoundId&) noexcept = default;
};

} // namespace g2t::audio
