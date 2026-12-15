#include "music_law.hpp"

#include <g2t/core/math/scalar.hpp>

#include <algorithm>
#include <cmath>

namespace g2t::app {

void music_law(std::span<const f32, audio::kMusicControls> controls,
               std::span<f32, audio::kMusicTracks>         gains) noexcept {
    const f32 x    = saturate(controls[kRaceControl]);
    const f32 j    = saturate(controls[kChaseControl]);
    const f32 race = std::sin(kPi * x * 0.5f);
    std::ranges::fill(gains, 0.0f);
    gains[kMenuTrack]  = std::cos(kPi * x * 0.5f);
    gains[kRaceTrack]  = race * (1.0f - (0.28f * j));
    gains[kChaseTrack] = race * j;
}

} // namespace g2t::app
