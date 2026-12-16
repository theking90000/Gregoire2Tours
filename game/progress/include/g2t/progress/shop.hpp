#pragma once

#include <g2t/core/types.hpp>
#include <g2t/progress/liveries.hpp>
#include <g2t/save/documents.hpp>

#include <string_view>

namespace g2t::progress {

// The shop (C15): what the player owns and wears, and buying. No rendering,
// no storage: the app hands the profile in (save::Saves::change_profile),
// the screens show what this says.

namespace keys {
// IdSet: the liveries bought (decision 10). Free ones are owned without
// being listed; ids this game does not know (a newer one's) are kept.
inline constexpr std::string_view kLiveries = "liveries";
// Latest: the livery worn (decision 10), the last choice on any device.
inline constexpr std::string_view kLivery = "livery";
} // namespace keys

// Whether the player owns `livery`: it is free, or was bought.
[[nodiscard]] bool owns(const save::Profile& profile, const Livery& livery) noexcept;

// The livery the plane wears: the profile's choice, if the catalog knows it
// and the player owns it; else the standard one (a save edited, damaged, or
// written by a newer game: its choice stays in the profile, untouched,
// until the player wears another). Never allocates.
[[nodiscard]] const Livery& worn(const save::Profile& profile,
                                 const LiveryCatalog& catalog) noexcept;

// Wears `livery` (decision 9): only one the player owns. True when it was
// worn; false, nothing changed, for one not owned. `now`: the wall clock
// (Unix seconds, save::Saves::wall_time), `device`: the save's.
bool wear(save::Profile& profile, std::string_view device, const Livery& livery, i64 now);

enum class Purchase : u8 {
    Bought,       // the price spent (coins_spent), the livery owned
    AlreadyOwned, // nothing changed: never bought twice
    TooPoor,      // nothing changed: the balance is under the price
};

// Buys `livery` (decision 8): when the balance (progress::standing) covers
// its price and it is not owned yet, the price goes to coins_spent on this
// device and the livery to the owned set. Never sold back (decision 5).
// It is not worn: wear() it (the shop does at once).
Purchase buy(save::Profile& profile, std::string_view device, const Livery& livery);

} // namespace g2t::progress
