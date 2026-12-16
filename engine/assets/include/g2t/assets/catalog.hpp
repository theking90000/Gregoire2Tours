#pragma once

#include <g2t/assets/error.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/math/box.hpp>

#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace g2t::assets {

enum class Category : u8 {
    Plane,    // what the player flies
    Building, // what the world is made of
    Obstacle, // what is there to be dodged
    Scenery,  // decoration nobody collides with
    Pickup,   // what the plane picks up on its way: coins (C11), power-ups later (C25)
};

[[nodiscard]] std::string_view name(Category category) noexcept;

// The most collision boxes a model may have.
inline constexpr usize kMaxCollisionBoxes = 8;

// One model of an entry: a .glb file and what is known of it before it is
// loaded.
struct Model {
    std::string file;       // relative to the asset root, e.g. "models/plane.glb"
    std::string silhouette; // its stand-in's mesh in the silhouettes file
    Box         bounds;     // measured by tools/assets
    // What collides (C06): one to kMaxCollisionBoxes boxes, in the model's
    // coordinates; [bounds] unless the catalog sets them (a crane: mast
    // and jib, not the empty space between).
    std::vector<Box> collision;
    u32              triangles = 0;
};

// What the game asks for: "the airliner", "a mid-rise building". Variants
// are interchangeable models of the same thing (at least one).
struct Entry {
    AssetId     id;
    std::string name;
    Category    category  = Category::Scenery;
    bool        essential = false; // loaded before the first screen
    // Never streamed by itself: loaded only when the game asks for it
    // (Library::request; C15: the shop's liveries). Never essential too.
    bool on_demand = false;
    // The biomes it belongs to (C16, decision 5): "cimes", or "*" for every
    // biome. Not used for loading yet: every model is loaded.
    std::vector<std::string> biomes{"*"};
    std::vector<Model>       variants;
};

// Every asset the game knows, read from assets/catalog.json (written by
// tools/assets; the format is described in docs/chantiers/C02-assets.md).
// Read once at startup; lookups by id never allocate.
class Catalog {
public:
    // Parses and validates a catalog. `source` names it in error messages,
    // which point at the faulty entry and field:
    // `catalog.json: assets[2] "building.mid": variants[0].bounds.min: expected 3 numbers`.
    [[nodiscard]] static std::expected<Catalog, Error> parse(std::string_view json,
                                                             std::string_view source);

    // In the order of the file.
    [[nodiscard]] std::span<const Entry> entries() const noexcept { return entries_; }

    // Null when the catalog has no such entry.
    [[nodiscard]] const Entry* find(AssetId id) const noexcept;

    // The file holding every model's silhouette, relative to the asset root.
    [[nodiscard]] std::string_view silhouettes() const noexcept { return silhouettes_; }

private:
    struct Index {
        AssetId id;
        u32     entry = 0;
    };

    Catalog() = default;

    std::string        silhouettes_;
    std::vector<Entry> entries_;
    std::vector<Index> by_id_; // sorted by id
};

} // namespace g2t::assets
