#include <g2t/world/power_ups.hpp>

namespace g2t::world {

namespace {

constexpr std::array<std::string_view, kPowerUpCount> kNames = {
    "afterburner", "magnet", "double", "super-jump", "shield",
};

constexpr std::array<AssetId, kPowerUpCount> kModels = {
    asset_id("pickup.afterburner"), asset_id("pickup.magnet"), asset_id("pickup.double"),
    asset_id("pickup.super-jump"),  asset_id("pickup.shield"),
};

} // namespace

std::string_view name(PowerUp power_up) noexcept {
    return kNames.at(static_cast<usize>(power_up));
}

std::optional<PowerUp> parse_power_up(std::string_view name) noexcept {
    for (usize k = 0; k < kNames.size(); ++k) {
        if (kNames.at(k) == name) {
            return static_cast<PowerUp>(k);
        }
    }
    return std::nullopt;
}

AssetId power_up_model(PowerUp power_up) noexcept {
    return kModels.at(static_cast<usize>(power_up));
}

bool TakenPowerUps::contains(PowerUpRef power_up) const noexcept {
    bool found = false;
    for_each_recent([&](const Taking& taking) { found = found || taking.power_up == power_up; });
    return found;
}

void TakenPowerUps::take(PowerUpRef power_up, PowerUp kind, Seconds time) noexcept {
    takings_.at(count_ % kKept) = {.power_up = power_up, .kind = kind, .time = time};
    count_ += 1;
}

} // namespace g2t::world
