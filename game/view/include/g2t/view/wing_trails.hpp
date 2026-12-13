#pragma once

#include <g2t/core/fixed_queue.hpp>
#include <g2t/core/math/quat.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>

#include <cmath>

namespace g2t::view {

// Trails off the plane's wingtips during its moves only (C18, decision 9,
// on trial): a lane change, a jump; never in a straight flight, so the
// screen stays clear and the trail answers a move. Kept apart from the
// other effects: `on = false` removes them.
struct WingTrailSettings {
    bool on = true;
    // The left wingtip from the plane's centre, in the model's own terms
    // (models face +z, their left is +x); the right one mirrored.
    Vec3 tip{22.5f, -1.6f, -6.0f};
    // How fast it must move across (or up and down, in the air) to leave
    // a trail at all, and to leave its thickest (m/s).
    f32 quiet_speed = 25.0f;
    f32 full_speed  = 150.0f;
    f32 lifetime    = 0.3f;         // s: how long a point of the trail lasts
    f32 thickness   = 0.45f;        // m, at its newest and thickest
    f32 sample      = 1.0f / 60.0f; // s between two points kept
};

// How strong a trail a plane moving at `velocity` (x and y, m/s) leaves:
// 0 to 1; up and down only counts `in_air` (not along a ramp).
[[nodiscard]] inline f32 trail_strength(Vec2 velocity, bool in_air,
                                        const WingTrailSettings& settings = {}) noexcept {
    const f32 span   = std::fmax(settings.full_speed - settings.quiet_speed, 1e-3f);
    const f32 across = saturate((std::fabs(velocity.x) - settings.quiet_speed) / span);
    const f32 up = in_air ? saturate((std::fabs(velocity.y) - settings.quiet_speed) / span) : 0.0f;
    return std::fmax(across, up);
}

// The trails' recent points in fixed memory: where both wingtips were,
// and how strong the trail was there. Fed on the time played (frozen by a
// pause); drawn as segments, thinner with age.
//
//     trails.update(play_time, left_tip, right_tip, trail_strength(velocity, in_air));
//     trails.draw(play_time, left_tip, right_tip, [&](Vec3d from, Vec3d to, f32 thickness) {…});
class WingTrails {
public:
    static constexpr usize kPoints = 24;

    explicit WingTrails(const WingTrailSettings& settings = {}) noexcept : settings_(settings) {}

    // A new point every `sample` seconds; a time that goes back (a new
    // game) forgets them all.
    void update(Seconds time, Vec3d left, Vec3d right, f32 strength) noexcept {
        if (!settings_.on) {
            return;
        }
        if (!points_.empty() && time < newest_) {
            points_.clear();
        }
        while (!points_.empty() &&
               time - points_.front().time >= static_cast<Seconds>(settings_.lifetime)) {
            points_.pop();
        }
        if (points_.empty() || time - newest_ >= static_cast<Seconds>(settings_.sample)) {
            if (points_.full()) {
                points_.pop();
            }
            (void)points_.push({.time = time, .left = left, .right = right, .strength = strength});
            newest_ = time;
        }
    }

    void clear() noexcept { points_.clear(); }

    // Each segment of both trails at `time`, the wingtips now at `left` and
    // `right`: draw(Vec3d from, Vec3d to, f32 thickness), none too thin to
    // see.
    template <typename Draw>
    void draw(Seconds time, Vec3d left, Vec3d right, const Draw& draw) const {
        if (!settings_.on) {
            return;
        }
        for (usize i = 0; i < points_.size(); ++i) {
            const Point& point     = points_[i];
            const f32    age       = static_cast<f32>(time - point.time) / settings_.lifetime;
            const f32    thickness = settings_.thickness * point.strength * saturate(1.0f - age);
            if (thickness < 0.02f) {
                continue;
            }
            const bool  last     = i + 1 == points_.size();
            const Vec3d to_left  = last ? left : points_[i + 1].left;
            const Vec3d to_right = last ? right : points_[i + 1].right;
            draw(point.left, to_left, thickness);
            draw(point.right, to_right, thickness);
        }
    }

    [[nodiscard]] const WingTrailSettings& settings() const noexcept { return settings_; }

private:
    struct Point {
        Seconds time = 0.0;
        Vec3d   left{};
        Vec3d   right{};
        f32     strength = 0.0f;
    };

    WingTrailSettings          settings_;
    FixedQueue<Point, kPoints> points_;
    Seconds                    newest_ = 0.0;
};

} // namespace g2t::view
