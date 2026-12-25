#pragma once

#include <g2t/assets/catalog.hpp>
#include <g2t/world/biome.hpp>

#include <expected>

namespace g2t::view {

// Join the biome with the two startup catalogs, for both the game and world-check.
[[nodiscard]] std::expected<world::BiomeLayout, world::Error>
biome_layout(const world::Biome& biome, const world::SegmentLibrary& library,
             const assets::Catalog& catalog);

} // namespace g2t::view
