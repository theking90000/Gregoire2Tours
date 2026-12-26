#pragma once

#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>
#include <g2t/progress/liveries.hpp>

#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace g2t::progress {

// The hangar's crafts (C33): their catalog, read from the game's assets.

// A part of a craft turned by the view (a propeller, a rotor): where its
// axis goes through the craft, the same point in the part model's own
// terms, its axis (unit), its speed (radians a second, right-hand rule).
struct CraftPart {
    std::string name; // "rotor"
    Vec3        at{};
    Vec3        pivot{};
    Vec3        axis{};
    f32         speed = 0.0f;
    f32         swing = 0.0f; // signed amplitude in radians; zero spins continuously
    Vec3        fold{};       // XYZ rotations in degrees when ducking
    Vec3        slide{};      // displacement in metres when ducking
    u32         parent = 0;   // zero for the body, otherwise an earlier part (one-based)
    Vec3        jump_fold{};  // XYZ rotations in degrees when jumping
    Vec3        jump_slide{}; // displacement in metres when jumping
};

// A craft of the hangar, as assets/crafts.json lists it (written by `just
// assets` from tools/assets/crafts.mjs, the one source). Points in its
// model's own terms (metres, base centred at the origin, nose +z, left +x).
struct Craft {
    std::string            id;                 // the save's: "biplane"
    std::string            name;               // shown: « Biplan »
    u64                    price       = 0;    // coins; 0: free, owned by everyone (the airliner)
    f32                    preview_yaw = 0.0f; // degrees relative to the hangar camera
    Vec3                   body_at{};          // the body mesh's origin in the assembled craft
    f32                    duck_pitch = 0.0f;  // degrees around +X when ducking
    Vec3                   duck_shift{};       // displacement in metres when ducking
    Vec3                   jump_turn{};        // XYZ rotations in degrees when jumping
    Vec3                   centre{}; // put where the flight is (its collision box's centre)
    std::vector<Vec3>      trails;   // left then right, or none
    Vec3                   explosion{};
    std::vector<Vec3>      nozzles; // the afterburner's flames: left then right, or none
    std::vector<CraftPart> parts;
    // Its liveries in the shop's order: the first comes with it (free).
    std::vector<Livery> liveries;
    // The profile's key of the livery it wears (Latest): "livery" for the
    // first craft (C15's, as old saves have it), "livery.<id>" for others.
    std::string livery_key;

    // Null when it has no such livery.
    [[nodiscard]] const Livery*        find(std::string_view livery) const noexcept;
    [[nodiscard]] std::optional<usize> index_of(std::string_view livery) const noexcept;
};

// The craft catalog's format (tools/assets/crafts.mjs, CRAFT_CATALOG_VERSION).
inline constexpr u32 kCraftCatalogVersion = 1;

// At most this many moving parts, trail points and nozzles a craft: the
// view draws them from fixed memory (view::CraftLook).
inline constexpr usize kMaxCraftParts  = 4;
inline constexpr usize kMaxCraftPoints = 2;

// Every craft of the hangar, in its order: the first is free and flown by
// default (the airliner). Livery ids are unique across all crafts. Read
// once; lookups never allocate.
class CraftCatalog {
public:
    // Parses and checks a catalog; `source` names it in the error, which
    // points at the faulty craft, livery and field: `crafts.json: crafts[1]
    // "biplane": liveries[2] "vermeil": price: expected a whole number of
    // coins`.
    [[nodiscard]] static std::expected<CraftCatalog, std::string> parse(std::string_view json,
                                                                        std::string_view source);

    [[nodiscard]] std::span<const Craft> crafts() const noexcept { return crafts_; }
    [[nodiscard]] usize                  size() const noexcept { return crafts_.size(); }
    // Null when the catalog has no such craft.
    [[nodiscard]] const Craft*         find(std::string_view id) const noexcept;
    [[nodiscard]] std::optional<usize> index_of(std::string_view id) const noexcept;
    // The craft flown when none is chosen (or the chosen one is unknown).
    [[nodiscard]] const Craft& standard() const noexcept { return crafts_.front(); }
    // The craft whose list has this livery; null if none has.
    [[nodiscard]] const Craft* craft_of(std::string_view livery) const noexcept;

private:
    CraftCatalog() = default;

    std::vector<Craft> crafts_; // never empty
};

} // namespace g2t::progress
