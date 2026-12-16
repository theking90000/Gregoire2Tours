#pragma once

#include <g2t/core/types.hpp>
#include <g2t/view/scene_view.hpp>

#include <optional>
#include <string_view>

namespace g2t::view {

// The quality profiles (C20 T3, decision 2): what the game draws, cheaper
// from High to Low. Chosen at start-up for the device, lowered one step
// when it struggles for long, never raised again in the session.
enum class Quality : u8 { Low, Medium, High };

struct QualityProfile {
    f32           max_pixel_ratio = 2.0f; // the browser's framebuffer pixels per CSS pixel
    ShadowQuality shadows;
    u32           particles = 384; // the particles' budget per frame (C18)
};

// High is the game as it was before C20 (pixel ratio 2, shadow map 2048,
// 384 particles). The view distance stays: it is the ambiance's fog, part
// of the look.
[[nodiscard]] QualityProfile   quality_profile(Quality quality) noexcept;
[[nodiscard]] std::string_view name(Quality quality) noexcept;
// "low", "medium", "high".
[[nodiscard]] std::optional<Quality> parse_quality(std::string_view text) noexcept;
// One step down; Low stays Low.
[[nodiscard]] Quality lower(Quality quality) noexcept;

// What the platform tells about the device, 0 when unknown.
struct DeviceHints {
    u32 cores     = 0;    // logical processors (navigator.hardwareConcurrency)
    f32 memory_gb = 0.0f; // navigator.deviceMemory: Chrome only, rounded down
};

// The start-up choice: High, unless the device says it is a small one (two
// cores at most, or 2 GB of memory at most): Medium. Low comes only from a
// drop or by force. A phone with room to spare plays High.
[[nodiscard]] Quality choose_quality(const DeviceHints& device) noexcept;

// Watches the frames of the games for a device that struggles for long
// (C20 T3): in a window of `window` seconds of counted frames, more than
// half of them over `slow_ms` (the median frame is slow: under 50 fps for
// 20 ms) gives one step down. Only frames in play count: no pause, no
// gap of a hidden tab, and no frame with a finger on the screen (on an
// iPhone, a touch alone may slow frames, T2b: never a reason to draw less).
// No allocation.
struct QualityWatchSettings {
    Seconds window  = 10.0;
    f64     slow_ms = 20.0;
    f64     gap_ms  = 1000.0; // longer: not a frame the player saw
};

class QualityWatch {
public:
    explicit QualityWatch(Quality start, QualityWatchSettings settings = {}) noexcept
        : quality_(start), settings_(settings) {}

    // A frame of play. Returns the lower quality when it is time to drop.
    [[nodiscard]] std::optional<Quality> add(f64 interval_ms, bool counted) noexcept;

    [[nodiscard]] Quality quality() const noexcept { return quality_; }

private:
    Quality              quality_;
    QualityWatchSettings settings_;
    f64                  window_ms_ = 0.0;
    u32                  frames_    = 0;
    u32                  slow_      = 0;
};

// The player's choice in the settings (C32): Auto (the start-up choice for
// the device and its drops, as above) or one profile, kept (no drop).
enum class QualityChoice : u8 { Auto, High, Medium, Low };
inline constexpr usize kQualityChoices = 4;

// The profile a choice asks for; none for Auto.
[[nodiscard]] std::optional<Quality> chosen_quality(QualityChoice choice) noexcept;

// Who decides the quality (C32 decisions 1, 2, 4): the launch option
// (`--quality=`, `?quality=`) over everything, without changing the saved
// choice; else the player's choice, kept as is; else Auto: the device's
// start-up choice, lowered by a QualityWatch when frames stay slow.
// Choosing Auto again starts from the device's choice, with a new watch.
// No allocation.
//
//     view::QualityPolicy quality{device, option, saved};
//     if (const auto changed = quality.choose(settings.quality)) { apply(*changed); }
//     if (const auto lower = quality.add(interval_ms, counted)) { apply(*lower); }
class QualityPolicy {
public:
    QualityPolicy(Quality device, std::optional<Quality> option,
                  QualityChoice        choice = QualityChoice::Auto,
                  QualityWatchSettings watch  = {}) noexcept;

    // The player's choice: the new quality when it changes.
    [[nodiscard]] std::optional<Quality> choose(QualityChoice choice) noexcept;
    // A frame of play (QualityWatch::add): the lower quality when Auto drops.
    [[nodiscard]] std::optional<Quality> add(f64 interval_ms, bool counted) noexcept;

    [[nodiscard]] Quality       quality() const noexcept { return quality_; }
    [[nodiscard]] QualityChoice choice() const noexcept { return choice_; }
    // The launch option decides.
    [[nodiscard]] bool forced() const noexcept { return option_.has_value(); }
    // Auto and not forced: drops may come.
    [[nodiscard]] bool watched() const noexcept { return watch_.has_value(); }

private:
    Quality                     device_;
    std::optional<Quality>      option_;
    QualityChoice               choice_ = QualityChoice::Auto;
    QualityWatchSettings        settings_;
    std::optional<QualityWatch> watch_;
    Quality                     quality_ = Quality::High;
};

} // namespace g2t::view
