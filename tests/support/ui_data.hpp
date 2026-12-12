#pragma once

#include <g2t/ui/font_loader.hpp>

// Test helpers for the interface (C12).
namespace g2t::testing {

// The interface's font (assets/fonts/titan-one.*), read once through
// ui::FontLoader as the game reads it.
[[nodiscard]] const ui::LoadedFont& game_font();

} // namespace g2t::testing
