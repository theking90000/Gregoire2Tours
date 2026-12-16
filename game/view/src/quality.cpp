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

std::optional<Quality> chosen_quality(QualityChoice choice) noexcept {
    switch (choice) {
    case QualityChoice::Auto: return std::nullopt;
    case QualityChoice::High: return Quality::High;
    case QualityChoice::Medium: return Quality::Medium;
    case QualityChoice::Low: return Quality::Low;
    }
    return std::nullopt;
}

QualityPolicy::QualityPolicy(Quality device, std::optional<Quality> option, QualityChoice choice,
                             QualityWatchSettings watch) noexcept
    // From another choice than `choice`, so that choose() sets everything.
    : device_{device}, option_{option},
      choice_{choice == QualityChoice::Auto ? QualityChoice::High : QualityChoice::Auto},
      settings_{watch} {
    static_cast<void>(choose(choice));
}

std::optional<Quality> QualityPolicy::choose(QualityChoice choice) noexcept {
    if (choice == choice_) {
        return std::nullopt;
    }
    choice_                = choice;
    const Quality previous = quality_;
    if (option_) {
        quality_ = *option_; // the launch option decides, the choice is only kept
        watch_.reset();
    } else if (const std::optional<Quality> chosen = chosen_quality(choice)) {
        quality_ = *chosen;
        watch_.reset();
    } else {
        quality_ = device_;
        watch_.emplace(device_, settings_);
    }
    return quality_ != previous ? std::optional{quality_} : std::nullopt;
}

std::optional<Quality> QualityPolicy::add(f64 interval_ms, bool counted) noexcept {
    if (!watch_) {
        return std::nullopt;
    }
    const std::optional<Quality> lower = watch_->add(interval_ms, counted);
    if (lower) {
        quality_ = *lower;
    }
    return lower;
}

} // namespace g2t::view
