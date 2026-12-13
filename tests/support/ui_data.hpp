#pragma once

#include <g2t/ui/font_loader.hpp>

#include <string_view>

// Test helpers for the interface (C12).
namespace g2t::testing {

// The interface's font (assets/fonts/titan-one.*), read once through
// ui::FontLoader as the game reads it.
[[nodiscard]] const ui::LoadedFont& game_font();

// The player's changelog (CHANGELOG.md), read once through
// platform::FileLoader by the path the game uses (C13 T5).
[[nodiscard]] std::string_view changelog_text();

} // namespace g2t::testing
