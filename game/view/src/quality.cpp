#include <g2t/view/quality.hpp>

namespace g2t::view {

QualityProfile quality_profile(Quality quality) noexcept {
    switch (quality) {
    case Quality::Low:
        return {
            .max_pixel_ratio = 1.25f,
            .shadows         = {.map_size = 0, .blob = true},
            .particles       = 96,
        };
    case Quality::Medium:
        return {
            .max_pixel_ratio = 1.5f,
            .shadows         = {.map_size = 1024, .blob = false},
            .particles       = 192,
        };
    case Quality::High: break;
    }
    return {};
}

std::string_view name(Quality quality) noexcept {
    switch (quality) {
    case Quality::Low: return "low";
    case Quality::Medium: return "medium";
    case Quality::High: return "high";
    }
    return "high";
}

std::optional<Quality> parse_quality(std::string_view text) noexcept {
    for (const Quality quality : {Quality::Low, Quality::Medium, Quality::High}) {
        if (text == name(quality)) {
            return quality;
        }
    }
    return std::nullopt;
}

Quality lower(Quality quality) noexcept {
    return quality == Quality::High ? Quality::Medium : Quality::Low;
}

Quality choose_quality(const DeviceHints& device) noexcept {
    constexpr u32 kFewCores     = 2;
    constexpr f32 kLittleMemory = 2.0f;
    const bool    small         = (device.cores > 0 && device.cores <= kFewCores) ||
                                  (device.memory_gb > 0.0f && device.memory_gb <= kLittleMemory);
    return small ? Quality::Medium : Quality::High;
}

std::optional<Quality> QualityWatch::add(f64 interval_ms, bool counted) noexcept {
    if (!counted || interval_ms > settings_.gap_ms || quality_ == Quality::Low) {
        return std::nullopt;
    }
    window_ms_ += interval_ms;
    ++frames_;
    if (interval_ms > settings_.slow_ms) {
        ++slow_;
    }
    if (window_ms_ < settings_.window * 1000.0) {
        return std::nullopt;
    }
    const bool struggling = slow_ * 2 > frames_;
    window_ms_            = 0.0;
    frames_               = 0;
    slow_                 = 0;
    if (!struggling) {
        return std::nullopt;
    }
    quality_ = lower(quality_);
    return quality_;
}

} // namespace g2t::view
