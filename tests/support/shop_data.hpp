#pragma once

#include <g2t/progress/crafts.hpp>
#include <g2t/progress/liveries.hpp>

#include <string>
#include <string_view>

// Test helpers for the shop (C15).
namespace g2t::testing {

// A file of the game's assets (assets/), as text, read through
// platform::FileLoader by the path the game uses.
[[nodiscard]] std::string game_asset(std::string_view path);

// The game's livery catalog (assets/liveries.json), read once.
[[nodiscard]] const progress::LiveryCatalog& game_liveries();

// The game's craft catalog (assets/crafts.json, C33), read once.
[[nodiscard]] const progress::CraftCatalog& game_crafts();

} // namespace g2t::testing
