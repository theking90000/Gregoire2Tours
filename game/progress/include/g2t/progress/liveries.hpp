#pragma once

#include <g2t/core/asset_id.hpp>
#include <g2t/core/types.hpp>

#include <array>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace g2t::progress {

// The shop's liveries (C15): their catalog, read from the game's assets.

// A livery of the shop, as assets/liveries.json lists it (written by `just
// assets` from tools/assets/liveries.mjs, the one source).
struct Livery {
    std::string id;        // the save's: "pivoine"
    std::string name;      // shown: « Pivoine »
    std::string tier;      // "free", "common", "fine", "rare"
    std::string tier_name; // shown: « Commune »
    u64         price = 0; // coins; 0: free, owned by everyone
    std::string model;     // its plane's model in the catalog: "plane.airliner.pivoine"
    AssetId     model_id;  // asset_id(model)
    // The card's three dots: the main colour, the accent, the body (sRGB
    // 0xRRGGBB, as ui::rgba takes them).
    std::array<u32, 3> colors{};
    // The models of its craft's spinning parts in it (C33, crafts.json), in
    // the craft's order; none for liveries.json's.
    std::vector<AssetId> parts;
};

// The livery catalog's format (tools/assets/liveries.mjs,
// LIVERY_CATALOG_VERSION).
inline constexpr u32 kLiveryCatalogVersion = 1;

// Every livery of the shop, in its order: the first is free, worn by
// default (« Aerolis », today's plane). Read once; lookups never allocate.
class LiveryCatalog {
public:
    // Parses and checks a catalog; `source` names it in the error, which
    // points at the faulty livery and field: `liveries.json: liveries[2]
    // "altivo": price: expected a whole number of coins`.
    [[nodiscard]] static std::expected<LiveryCatalog, std::string> parse(std::string_view json,
                                                                         std::string_view source);

    [[nodiscard]] std::span<const Livery> liveries() const noexcept { return liveries_; }
    [[nodiscard]] usize                   size() const noexcept { return liveries_.size(); }
    // Null when the catalog has no such livery.
    [[nodiscard]] const Livery*        find(std::string_view id) const noexcept;
    [[nodiscard]] std::optional<usize> index_of(std::string_view id) const noexcept;
    // The livery worn when none is chosen (or the chosen one is unknown).
    [[nodiscard]] const Livery& standard() const noexcept { return liveries_.front(); }

private:
    LiveryCatalog() = default;

    std::vector<Livery> liveries_; // never empty
};

} // namespace g2t::progress
