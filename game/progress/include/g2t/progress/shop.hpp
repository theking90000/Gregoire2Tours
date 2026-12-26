#pragma once

#include <g2t/core/types.hpp>
#include <g2t/progress/crafts.hpp>
#include <g2t/progress/liveries.hpp>
#include <g2t/rules/game.hpp>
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
// The airliner's since C33; another craft's under Craft::livery_key
// ("livery.<craft>").
inline constexpr std::string_view kLivery = "livery";
// IdSet: the crafts bought (C33 decision 8). The free one (the airliner)
// is owned without being listed.
inline constexpr std::string_view kCrafts = "crafts";
// Latest: the craft flown (C33 decision 8); none: the airliner.
inline constexpr std::string_view kCraft = "craft";
// Device counters, plus the largest overlap seen after offline use (C46).
inline constexpr std::string_view kCarpetsBought  = "carpets_bought";
inline constexpr std::string_view kCarpetsUsed    = "carpets_used";
inline constexpr std::string_view kCarpetsOverlap = "carpets_overlap";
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
    InvalidLevel, // skipped or nonexistent upgrade
};

// Buys `livery` (decision 8): when the balance (progress::standing) covers
// its price and it is not owned yet, the price goes to coins_spent on this
// device and the livery to the owned set. Never sold back (decision 5).
// It is not worn: wear() it (the shop does at once).
Purchase buy(save::Profile& profile, std::string_view device, const Livery& livery);

// The hangar's crafts (C33): a craft is bought once, with its first livery
// (decision 7), then its liveries as above; each craft keeps the livery it
// wears (decision 8). A save from before C33 has none of these keys: the
// airliner flies, wearing its `livery` (kept as it was).

// Whether the player owns `craft`: it is free, or was bought.
[[nodiscard]] bool owns(const save::Profile& profile, const Craft& craft) noexcept;

// Whether the player can fly `livery` of `craft`: both owned.
[[nodiscard]] bool owns(const save::Profile& profile, const Craft& craft,
                        const Livery& livery) noexcept;

// The craft flown: the profile's choice, if the catalog knows it and the
// player owns it; else the standard one (the choice stays in the profile,
// untouched, as for a livery). Never allocates.
[[nodiscard]] const Craft& flown(const save::Profile& profile,
                                 const CraftCatalog&  catalog) noexcept;

// The livery `craft` wears: its choice (Craft::livery_key), if the craft
// lists it and the player owns it; else its first. Never allocates.
[[nodiscard]] const Livery& worn(const save::Profile& profile, const Craft& craft) noexcept;

// Flies `craft` in `livery` (one of its own): only when the player owns
// both. True when it is flown; false, nothing changed, otherwise. As
// wear(): the player's latest touch wins.
bool fly(save::Profile& profile, std::string_view device, const Craft& craft, const Livery& livery,
         i64 now);

// Buys `craft` (decision 7), as a livery: its price to coins_spent on this
// device, the craft to the owned set. It is not flown: fly() it.
Purchase buy(save::Profile& profile, std::string_view device, const Craft& craft);

// A single activation in the current flight (C47). Zero means not sold.
[[nodiscard]] u32  flight_price(world::PowerUp power_up) noexcept;
[[nodiscard]] bool buy_for_flight(save::Profile& profile, std::string_view device,
                                  world::PowerUp power_up);

inline constexpr u32 kCarpetPrice = 50;
[[nodiscard]] u64    carpets(const save::Profile& profile) noexcept;
[[nodiscard]] bool   buy_carpet(save::Profile& profile, std::string_view device);
// Take from stock first. At zero, buy and use one in the same transaction.
[[nodiscard]] bool use_carpet(save::Profile& profile, std::string_view device);

// The hangar's power-ups (C43). Missing keys (older profiles) mean
// level one. Each profile key keeps the highest level ever bought.
[[nodiscard]] rules::PowerUpLevels power_up_levels(const save::Profile& profile) noexcept;
// Price from this level to the next, zero at maximum.
[[nodiscard]] u64 upgrade_price(u32 level) noexcept;
// Only the exact next level can be bought. Confirming twice is harmless.
[[nodiscard]] Purchase buy(save::Profile& profile, std::string_view device, world::PowerUp power_up,
                           u32 target);

} // namespace g2t::progress
