#pragma once

#include <g2t/core/types.hpp>

#include <compare>
#include <string_view>

namespace g2t::assets {

// A catalog entry, named by a readable id ("plane.airliner") but compared as
// an integer: the 32-bit FNV-1a hash of the name. The catalog refuses two
// names with the same hash. Zero means "no asset".
struct AssetId {
    u32 value = 0;

    [[nodiscard]] constexpr bool is_valid() const noexcept { return value != 0; }

    friend constexpr auto operator<=>(const AssetId&, const AssetId&) noexcept = default;
};

// The id of an asset name, computable at compile time:
// `constexpr AssetId kAirliner = asset_id("plane.airliner");`
[[nodiscard]] constexpr AssetId asset_id(std::string_view name) noexcept {
    u32 hash = 2166136261u;
    for (const char c : name) {
        hash ^= static_cast<u8>(c);
        hash *= 16777619u;
    }
    return {hash == 0 ? 1u : hash};
}

} // namespace g2t::assets
