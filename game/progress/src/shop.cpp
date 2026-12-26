#include <g2t/progress/progress.hpp>
#include <g2t/progress/shop.hpp>

#include <algorithm>
#include <array>
#include <limits>
#include <string>

namespace g2t::progress {
namespace {

// Sets the Latest `key` to `value`, never older than the choice it
// replaces (a clock set back, another device's later choice merged in):
// the player's latest touch wins here. Nothing written when it is already.
void choose(save::Profile& profile, std::string_view key, std::string_view value,
            std::string_view device, i64 now) {
    if (profile.latest_of(key) == value) {
        return;
    }
    auto found = profile.latest.find(key);
    if (found == profile.latest.end()) {
        found = profile.latest.try_emplace(std::string(key)).first;
    }
    const i64 when = now > found->second.at ? now : found->second.at + 1;
    found->second.set(value, when, device);
}

constexpr std::array<std::string_view, world::kPowerUpCount> kPowerKeys{
    "power.afterburner", "power.magnet", "power.double", "power.super-jump", "power.shield"};

void spend(save::Profile& profile, std::string_view device, u64 price) {
    auto spent = profile.counters.find(keys::kCoinsSpent);
    if (spent == profile.counters.end()) {
        spent = profile.counters.try_emplace(std::string(keys::kCoinsSpent)).first;
    }
    spent->second.add(device, price);
}

void spend(save::Profile& profile, std::string_view device, std::string_view key,
           std::string_view id, u64 price) {
    spend(profile, device, price);
    auto owned = profile.sets.find(key);
    if (owned == profile.sets.end()) {
        owned = profile.sets.try_emplace(std::string(key)).first;
    }
    owned->second.add(id);
}

} // namespace

bool owns(const save::Profile& profile, const Livery& livery) noexcept {
    return livery.price == 0 || profile.has(keys::kLiveries, livery.id);
}

const Livery& worn(const save::Profile& profile, const LiveryCatalog& catalog) noexcept {
    const Livery* chosen = catalog.find(profile.latest_of(keys::kLivery));
    return chosen != nullptr && owns(profile, *chosen) ? *chosen : catalog.standard();
}

bool wear(save::Profile& profile, std::string_view device, const Livery& livery, i64 now) {
    if (!owns(profile, livery)) {
        return false;
    }
    choose(profile, keys::kLivery, livery.id, device, now);
    return true;
}

Purchase buy(save::Profile& profile, std::string_view device, const Livery& livery) {
    if (owns(profile, livery)) {
        return Purchase::AlreadyOwned;
    }
    if (standing(profile).coins < livery.price) {
        return Purchase::TooPoor;
    }
    spend(profile, device, keys::kLiveries, livery.id, livery.price);
    return Purchase::Bought;
}

bool owns(const save::Profile& profile, const Craft& craft) noexcept {
    return craft.price == 0 || profile.has(keys::kCrafts, craft.id);
}

bool owns(const save::Profile& profile, const Craft& craft, const Livery& livery) noexcept {
    return owns(profile, craft) && owns(profile, livery);
}

const Craft& flown(const save::Profile& profile, const CraftCatalog& catalog) noexcept {
    const Craft* chosen = catalog.find(profile.latest_of(keys::kCraft));
    return chosen != nullptr && owns(profile, *chosen) ? *chosen : catalog.standard();
}

const Livery& worn(const save::Profile& profile, const Craft& craft) noexcept {
    const Livery* chosen = craft.find(profile.latest_of(craft.livery_key));
    return chosen != nullptr && owns(profile, *chosen) ? *chosen : craft.liveries.front();
}

bool fly(save::Profile& profile, std::string_view device, const Craft& craft, const Livery& livery,
         i64 now) {
    if (craft.find(livery.id) == nullptr) {
        return false; // another craft's
    }
    if (!owns(profile, craft, livery)) {
        return false;
    }
    choose(profile, keys::kCraft, craft.id, device, now);
    choose(profile, craft.livery_key, livery.id, device, now);
    return true;
}

Purchase buy(save::Profile& profile, std::string_view device, const Craft& craft) {
    if (owns(profile, craft)) {
        return Purchase::AlreadyOwned;
    }
    if (standing(profile).coins < craft.price) {
        return Purchase::TooPoor;
    }
    spend(profile, device, keys::kCrafts, craft.id, craft.price);
    return Purchase::Bought;
}

u32 flight_price(world::PowerUp power_up) noexcept {
    switch (power_up) {
    case world::PowerUp::Double: return 50;
    case world::PowerUp::Afterburner: return 150;
    default: return 0;
    }
}

bool buy_for_flight(save::Profile& profile, std::string_view device, world::PowerUp power_up) {
    const u32 price = flight_price(power_up);
    if (price == 0 || standing(profile).coins < price) {
        return false;
    }
    spend(profile, device, price);
    return true;
}

u64 carpets(const save::Profile& profile) noexcept {
    const u64  bought  = profile.total(keys::kCarpetsBought);
    const u64  used    = profile.total(keys::kCarpetsUsed);
    const auto overlap = static_cast<u64>(std::max<i64>(0, profile.best_of(keys::kCarpetsOverlap)));
    const u64  taken   = used - std::min(used, overlap);
    return bought > taken ? bought - taken : 0;
}

bool buy_carpet(save::Profile& profile, std::string_view device) {
    const u64 bought = profile.total(keys::kCarpetsBought);
    const u64 used   = profile.total(keys::kCarpetsUsed);
    if (standing(profile).coins < kCarpetPrice || bought == std::numeric_limits<u64>::max()) {
        return false;
    }
    // Two offline devices may have used the last carpet. Once merged,
    // absorb that shortfall before selling another. A maximum, not a sum:
    // two devices seeing the same shortfall cannot both credit it.
    if (used > bought) {
        if (used - bought > std::numeric_limits<i64>::max()) {
            return false;
        }
        profile.best[std::string(keys::kCarpetsOverlap)].offer(static_cast<i64>(used - bought));
    }
    spend(profile, device, kCarpetPrice);
    profile.counters[std::string(keys::kCarpetsBought)].add(device, 1);
    return true;
}

bool use_carpet(save::Profile& profile, std::string_view device) {
    if (profile.total(keys::kCarpetsUsed) == std::numeric_limits<u64>::max() ||
        (carpets(profile) == 0 && !buy_carpet(profile, device))) {
        return false;
    }
    profile.counters[std::string(keys::kCarpetsUsed)].add(device, 1);
    return true;
}

rules::PowerUpLevels power_up_levels(const save::Profile& profile) noexcept {
    rules::PowerUpLevels levels{};
    for (usize i = 0; i < levels.size(); ++i) {
        levels.at(i) = static_cast<u32>(
            std::clamp<i64>(profile.best_of(kPowerKeys.at(i)), 1, rules::kPowerUpLevels));
    }
    return levels;
}

u64 upgrade_price(u32 level) noexcept {
    constexpr std::array<u64, rules::kPowerUpLevels - 1> kPrices{150, 300, 550, 1000, 1500};
    return level > 0 && level <= kPrices.size() ? kPrices.at(level - 1) : 0;
}

Purchase buy(save::Profile& profile, std::string_view device, world::PowerUp power_up, u32 target) {
    const auto index = static_cast<usize>(power_up);
    if (index >= kPowerKeys.size() || target < 2 || target > rules::kPowerUpLevels) {
        return Purchase::InvalidLevel;
    }
    const u32 level = power_up_levels(profile).at(index);
    if (target <= level) {
        return Purchase::AlreadyOwned;
    }
    if (target != level + 1) {
        return Purchase::InvalidLevel;
    }
    const u64 price = upgrade_price(level);
    if (standing(profile).coins < price) {
        return Purchase::TooPoor;
    }
    spend(profile, device, price);
    profile.best[std::string(kPowerKeys.at(index))].offer(target);
    return Purchase::Bought;
}

} // namespace g2t::progress
