#include <g2t/progress/progress.hpp>
#include <g2t/progress/shop.hpp>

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

// Spends `price` on this device and adds `id` to the set `key`.
void spend(save::Profile& profile, std::string_view device, std::string_view key,
           std::string_view id, u64 price) {
    auto spent = profile.counters.find(keys::kCoinsSpent);
    if (spent == profile.counters.end()) {
        spent = profile.counters.try_emplace(std::string(keys::kCoinsSpent)).first;
    }
    spent->second.add(device, price);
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

} // namespace g2t::progress
