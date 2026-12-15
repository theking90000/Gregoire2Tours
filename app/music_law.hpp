#pragma once

#include <g2t/audio/clip.hpp>
#include <g2t/audio/mixer.hpp>
#include <g2t/core/types.hpp>

#include <span>

// The game's music law, apart from the rest of its sound (C20 T6): the
// browser's audio worklet runs its own copy of the mixer, and of this.

namespace g2t::app {

// The interactive music (C17 decision 16, docs/chantiers/C17-musique-
// interactive.md): three tracks on the mixer's clock, two controls.
inline constexpr usize kMenuTrack  = 0; // music.menu
inline constexpr usize kRaceTrack  = 1; // music.race
inline constexpr usize kChaseTrack = 2; // music.jet-chase
// x: from the menus' music (0) to the race's (1); j: from the race (0) to
// the chase (1).
inline constexpr usize kRaceControl  = 0;
inline constexpr usize kChaseControl = 1;
// 144 bpm in 4/4 at 44.1 kHz: x moves over one bar, j over two beats.
inline constexpr u32     kBeatFrames = 18'375;
inline constexpr u32     kBarFrames  = 4 * kBeatFrames;
inline constexpr Seconds kRaceRamp   = static_cast<Seconds>(kBarFrames) / audio::kSampleRate;
inline constexpr Seconds kChaseRamp  = static_cast<Seconds>(2 * kBeatFrames) / audio::kSampleRate;
inline constexpr usize   kGameMusicTracks = 3;

// The spec's gains, linear:
//     race    = sin(πx/2)
//     menu    = cos(πx/2)
//     backbeat = race (1 - 0.28 j)
//     chase   = race j
void music_law(std::span<const f32, audio::kMusicControls> controls,
               std::span<f32, audio::kMusicTracks>         gains) noexcept;

} // namespace g2t::app
