#pragma once

#include <g2t/core/asset_id.hpp>
#include <g2t/core/types.hpp>
#include <g2t/world/segment.hpp>

#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace g2t::world {

// A biome (C16, decisions 9 and 10): the decor (models, obstacles,
// segments, palette) and the ambiances that can light it, each with a
// weight. One file per biome (assets/world/biomes/cimes.json), naming its
// ambiances, which are files of their own (assets/world/ambiances/
// cimes-golden.json: read_ambiance). At the start of each game one of them
// is drawn from the game's seed: the same seed, the same ambiance.
//
//     auto biome = world::read_biome(json, "world/biomes/cimes.json");
//     const usize pick = world::pick_ambiance(*biome, game_seed);
//     load("world/ambiances/" + biome->ambiances[pick].name + ".json");

struct BiomeAmbiance {
    std::string name;          // its file: world/ambiances/<name>.json
    f32         weight = 1.0f; // relative: twice the weight, twice as often
};

struct Biome {
    std::string                opening; // optional introductory segment
    AssetId                    music  = asset_id("music.race");
    AssetId                    runway = asset_id("runway.cimes");
    std::string                name;     // "cimes"
    std::string                models;   // catalog tag, independent of the segment library
    std::string                segments; // segment tag, normally the biome's own name
    std::vector<BiomeAmbiance> ambiances;
    [[nodiscard]] std::expected<std::optional<SegmentIndex>, Error>
    opening_segment(const SegmentLibrary& library) const;
};

// The game's ordered list, with test-only biomes kept out of normal draws.
struct BiomeList {
    std::vector<std::string> playable;
    std::vector<std::string> tests;
};

[[nodiscard]] std::expected<BiomeList, Error> read_biomes(std::string_view json,
                                                          std::string_view source);

// Reads a biome file. Everything is checked (keys, weights, ambiance names:
// lowercase letters, digits, '-' and '.'); on an error the message says
// where: `biomes/cimes.json: ambiances[1]: weight: 0 is out of range`.
[[nodiscard]] std::expected<Biome, Error> read_biome(std::string_view json,
                                                     std::string_view source);

// Whether `name` can name an ambiance (or a biome) file: lowercase letters,
// digits, '-' and '.', never a path.
[[nodiscard]] bool is_data_name(std::string_view name) noexcept;

// The ambiance of a game played with `seed`: an index into
// `biome.ambiances`, drawn by weight. Its own draw (a salt of the seed):
// the world's draws are untouched.
[[nodiscard]] usize pick_ambiance(const Biome& biome, u64 seed) noexcept;

} // namespace g2t::world
