#include <g2t/progress/progress.hpp>
#include <g2t/progress/shop.hpp>

#include <string>

namespace g2t::progress {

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
    if (profile.latest_of(keys::kLivery) == livery.id) {
        return true; // worn already: nothing to write
    }
    auto found = profile.latest.find(keys::kLivery);
    if (found == profile.latest.end()) {
        found = profile.latest.try_emplace(std::string(keys::kLivery)).first;
    }
    // Never older than the choice it replaces (a clock set back, another
    // device's later choice merged in): the player's latest touch wins here.
    const i64 when = now > found->second.at ? now : found->second.at + 1;
    found->second.set(livery.id, when, device);
    return true;
}

Purchase buy(save::Profile& profile, std::string_view device, const Livery& livery) {
    if (owns(profile, livery)) {
        return Purchase::AlreadyOwned;
    }
    if (standing(profile).coins < livery.price) {
        return Purchase::TooPoor;
    }
    auto spent = profile.counters.find(keys::kCoinsSpent);
    if (spent == profile.counters.end()) {
        spent = profile.counters.try_emplace(std::string(keys::kCoinsSpent)).first;
    }
    spent->second.add(device, livery.price);
    auto owned = profile.sets.find(keys::kLiveries);
    if (owned == profile.sets.end()) {
        owned = profile.sets.try_emplace(std::string(keys::kLiveries)).first;
    }
    owned->second.add(livery.id);
    return Purchase::Bought;
}

} // namespace g2t::progress
