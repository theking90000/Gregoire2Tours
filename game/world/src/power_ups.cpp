#include <g2t/core/random.hpp>
#include <g2t/world/power_ups.hpp>

#include <algorithm>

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

SkyCoins::SkyCoins(u64 seed, f64 from, f32 height, f32 spacing, u32 count, i32 lane,
                   f32 lane_spacing) noexcept
    : seed_(seed), from_(from), height_(height), spacing_(spacing), lane_spacing_(lane_spacing),
      count_(std::min(count, kMax)), first_(std::clamp(lane, 0, 2)) {
}

void SkyCoins::extend_to(f64 to) noexcept {
    u32 count = count_;
    while (count < kMax && z(count) <= to) {
        ++count;
    }
    count_ = count;
}

i32 SkyCoins::next_lane(i32 lane, u32 run) const noexcept {
    // Beside the one before (drawn), the walls bouncing it back.
    const bool left = (mix64(seed_, run) & 1u) != 0;
    lane += (lane == 0 || (lane == 1 && !left)) ? 1 : -1;
    return lane > 2 ? 1 : lane;
}

i32 SkyCoins::lane(u32 index) const noexcept {
    // Each run is adjacent to the previous one, so centre and side
    // alternate. The side depends only on this run's draw.
    const u32 run = index / kRun;
    if (run == 0) {
        return first_;
    }
    const bool middle = (run % 2 == 0) == (first_ == 1);
    return middle ? 1 : next_lane(1, run);
}

f64 SkyCoins::z(u32 index) const noexcept {
    const u32 place = ((index / kRun) * (kRun + kGap)) + (index % kRun);
    return from_ + (static_cast<f64>(spacing_) * place);
}

Vec3d SkyCoins::centre(u32 index) const noexcept {
    return {x_of(lane(index)), static_cast<f64>(height_), z(index)};
}

bool SkyCoins::taken(u32 index) const noexcept {
    return index < kMax && (taken_.at(index / 64u) & (u64{1} << (index % 64u))) != 0;
}

void SkyCoins::take(u32 index, Seconds time, bool attracted) noexcept {
    if (index >= kMax) {
        return;
    }
    taken_.at(index / 64u) |= u64{1} << (index % 64u);
    recent_.at(taken_count_ % kKept) = {.index = index, .time = time, .attracted = attracted};
    taken_count_ += 1;
}

} // namespace g2t::world
