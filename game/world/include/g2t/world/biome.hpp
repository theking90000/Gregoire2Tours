#pragma once

#include <g2t/core/asset_id.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/collision.hpp>
#include <g2t/world/segment.hpp>

#include <array>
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

// The models the world places, from the catalog (tools/assets/models.mjs).
namespace models {
inline constexpr AssetId kTower            = asset_id("tower.obstacle");
inline constexpr AssetId kRamp             = asset_id("tower.ramp");
inline constexpr AssetId kRoof             = asset_id("tower.roof");
inline constexpr AssetId kStep             = asset_id("tower.step");
inline constexpr AssetId kMast             = asset_id("obstacle.mast");
inline constexpr AssetId kRoofMast         = asset_id("obstacle.roof-mast");
inline constexpr AssetId kWaterTank        = asset_id("obstacle.water-tank");
inline constexpr AssetId kCrane            = asset_id("obstacle.tower-crane");
inline constexpr AssetId kHelicopter       = asset_id("obstacle.helicopter");
inline constexpr AssetId kLoadedHelicopter = asset_id("obstacle.helicopter-load");
// C08. Over 1, 2 or 3 lanes: variants 0, 1, 2. Over one lane, the sign or the
// gondola may stand in for it (same role, same box).
inline constexpr AssetId kSkybridge        = asset_id("obstacle.skybridge");
inline constexpr AssetId kSkybridgeSign    = asset_id("obstacle.skybridge-sign");
inline constexpr AssetId kSkybridgeGondola = asset_id("obstacle.skybridge-gondola");
// C08. Over 1, 2 or 3 lanes: variants 0, 1, 2.
inline constexpr AssetId kLowScaffold  = asset_id("obstacle.scaffold");
inline constexpr AssetId kHighScaffold = asset_id("obstacle.scaffold-high");
} // namespace models

// Each role keeps its grid semantics and variant order across biomes.
struct PieceModels {
    AssetId tower             = models::kTower;
    AssetId ramp              = models::kRamp;
    AssetId roof              = models::kRoof;
    AssetId step              = models::kStep;
    AssetId mast              = models::kMast;
    AssetId roof_mast         = models::kRoofMast;
    AssetId water_tank        = models::kWaterTank;
    AssetId crane             = models::kCrane;
    AssetId helicopter        = models::kHelicopter;
    AssetId loaded_helicopter = models::kLoadedHelicopter;
    AssetId skybridge         = models::kSkybridge;
    AssetId skybridge_sign    = models::kSkybridgeSign;
    AssetId skybridge_gondola = models::kSkybridgeGondola;
    AssetId low_scaffold      = models::kLowScaffold;
    AssetId high_scaffold     = models::kHighScaffold;

    friend constexpr bool operator==(const PieceModels&, const PieceModels&) noexcept = default;
};

struct PieceRole {
    std::string_view name;
    AssetId PieceModels::* field;
};

inline constexpr std::array kPieceRoles{
    PieceRole{"tower", &PieceModels::tower},
    PieceRole{"ramp", &PieceModels::ramp},
    PieceRole{"roof", &PieceModels::roof},
    PieceRole{"step", &PieceModels::step},
    PieceRole{"mast", &PieceModels::mast},
    PieceRole{"roof-mast", &PieceModels::roof_mast},
    PieceRole{"water-tank", &PieceModels::water_tank},
    PieceRole{"crane", &PieceModels::crane},
    PieceRole{"helicopter", &PieceModels::helicopter},
    PieceRole{"loaded-helicopter", &PieceModels::loaded_helicopter},
    PieceRole{"skybridge", &PieceModels::skybridge},
    PieceRole{"skybridge-sign", &PieceModels::skybridge_sign},
    PieceRole{"skybridge-gondola", &PieceModels::skybridge_gondola},
    PieceRole{"low-scaffold", &PieceModels::low_scaffold},
    PieceRole{"high-scaffold", &PieceModels::high_scaffold},
};

// Repeat at phase + n * spacing from the flight origin. Departure layers
// extend backwards instead, with y relative to the runway deck.
struct DecorLayer {
    AssetId            model;
    f32                x       = 0;
    f32                y       = 0;
    f32                spacing = 120;
    f32                phase   = 0;
    f32                chance  = 1;
    sim::QuarterTurn   turn    = sim::QuarterTurn::None;
    std::optional<u32> variant; // absent: draw among all catalog variants
    u32                variants = 1;
    f32                setback  = 0; // keep the row's centres this far from a crossing joint
};

struct DecorPiece {
    AssetId          model;
    u32              variant = 0;
    Vec3d            position; // the model's base
    sim::QuarterTurn turn  = sim::QuarterTurn::None;
    f32              scale = 1;
};

// A transverse row closing an exposed end of the ground, at the exact
// crossing joint. The model faces the open side (-z on entry, +z on exit).
struct DecorEdge {
    AssetId model;
    f32     x       = 0;
    f32     y       = 0;
    f32     spacing = 0;
    u32     count   = 0;
};

// A visual attachment to one variant of a tower or a scenery layer.
// Local +Z axis, at in the parent's frame and pivot in the rotor's frame.
struct Rotor {
    AssetId parent;
    u32     variant = 0;
    AssetId model;
    Vec3    at{};
    Vec3    pivot{};
    f32     speed = 0; // radians per second
};

struct BiomeScene {
    std::optional<DecorEdge> edge;
    PieceModels              pieces;
    std::vector<DecorLayer>  layers; // empty: generate the tower forest
    std::vector<DecorLayer>  departure;
    std::vector<DecorPiece>  crossing; // z is distance from the joint into this biome
    std::vector<Rotor>       rotors;
    std::optional<f32>       water_level; // surface under the lanes, in metres

    [[nodiscard]] const Rotor* rotor(AssetId parent, u32 variant) const noexcept;
};

// Startup resolves the opening and validates the scene against the catalog.
// Worlds own this data, without retaining any catalog or JSON pointers.
struct BiomeLayout {
    std::string                 segments = "cimes";
    AssetId                     runway;
    f32                         runway_lift = 0.0f;
    std::optional<SegmentIndex> opening;
    BiomeScene                  scene;
};

struct Biome {
    BiomeScene                 scene;
    f32                        runway_lift = 0.0f;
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
