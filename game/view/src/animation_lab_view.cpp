#include <g2t/anim/curve.hpp>
#include <g2t/anim/ease.hpp>
#include <g2t/anim/interpolate.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/view/animation_lab_view.hpp>

#include "quad_batch.hpp"

#include <array>
#include <cmath>

namespace g2t::view {

namespace {

using anim::Ease;

// ---------------------------------------------------------------- layout
//
// Layout units: each panel is a [-1, 1] square, y up. The two panels make a
// 4 × 2 rectangle in landscape, 2 × 4 in portrait, scaled to fit the screen.

// A box placed in layout units; positions inside it go from -1 to 1 on each
// axis, whatever its proportions.
struct Box {
    Vec2 center{};
    Vec2 half_size{};

    [[nodiscard]] Vec2 at(Vec2 local) const noexcept { return center + local * half_size; }

    [[nodiscard]] Box sub(Vec2 local_center, Vec2 local_half_size) const noexcept {
        return {.center = at(local_center), .half_size = local_half_size * half_size};
    }
};

struct Layout {
    Vec2 to_clip{}; // layout units → clip space
    Box  easing{};
    Box  followers{};
    Box  sequence{};
    Box  curve{};
};

Layout layout_for(f32 aspect_ratio) noexcept {
    const bool landscape = aspect_ratio >= 1.0f;
    const Vec2 extent    = landscape ? Vec2{4.0f, 2.0f} : Vec2{2.0f, 4.0f};
    // Clip space spans 2 × aspect by 2 once corrected for the aspect ratio;
    // keep a small margin around the panels.
    const f32 fit = 0.94f * std::fmin(2.0f * aspect_ratio / extent.x, 2.0f / extent.y);

    const Vec2 easing_center = landscape ? Vec2{-1.0f, 0.0f} : Vec2{0.0f, 1.0f};
    const Box  demos{.center = -easing_center, .half_size = {1.0f, 1.0f}};
    return {
        .to_clip   = {fit / aspect_ratio, fit},
        .easing    = {.center = easing_center, .half_size = {1.0f, 1.0f}},
        .followers = demos.sub({0.0f, 0.5f}, {0.96f, 0.46f}),
        .sequence  = demos.sub({-0.5f, -0.5f}, {0.46f, 0.46f}),
        .curve     = demos.sub({0.5f, -0.5f}, {0.46f, 0.46f}),
    };
}

// ---------------------------------------------------------------- colours

constexpr gfx::Color kPanel{0.11f, 0.12f, 0.16f, 1.0f};
constexpr gfx::Color kStripe{0.13f, 0.14f, 0.19f, 1.0f};
constexpr gfx::Color kRail{0.22f, 0.24f, 0.31f, 1.0f};
constexpr gfx::Color kWhite{0.93f, 0.94f, 0.96f, 1.0f};
constexpr gfx::Color kTeal{0.18f, 0.83f, 0.75f, 1.0f};
constexpr gfx::Color kCoral{0.98f, 0.45f, 0.40f, 1.0f};
constexpr gfx::Color kGold{0.98f, 0.78f, 0.25f, 1.0f};
constexpr gfx::Color kViolet{0.66f, 0.56f, 0.98f, 1.0f};

constexpr gfx::Color mix(gfx::Color a, gfx::Color b, f32 t) noexcept {
    return {lerp(a.r, b.r, t), lerp(a.g, b.g, t), lerp(a.b, b.b, t), 1.0f};
}

// ---------------------------------------------------------------- easing rows

struct Family {
    Ease       in = Ease::Linear; // Out and InOut follow it in the enum
    gfx::Color color;
};

constexpr std::array kFamilies{
    Family{Ease::SineIn, {0.97f, 0.44f, 0.44f, 1.0f}},
    Family{Ease::QuadIn, {0.98f, 0.57f, 0.24f, 1.0f}},
    Family{Ease::CubicIn, {0.98f, 0.80f, 0.08f, 1.0f}},
    Family{Ease::QuartIn, {0.64f, 0.90f, 0.21f, 1.0f}},
    Family{Ease::QuintIn, {0.20f, 0.83f, 0.60f, 1.0f}},
    Family{Ease::ExpoIn, {0.13f, 0.83f, 0.93f, 1.0f}},
    Family{Ease::CircIn, {0.38f, 0.65f, 0.98f, 1.0f}},
    Family{Ease::BackIn, {0.65f, 0.55f, 0.98f, 1.0f}},
    Family{Ease::ElasticIn, {0.96f, 0.45f, 0.71f, 1.0f}},
    Family{Ease::BounceIn, {0.89f, 0.91f, 0.94f, 1.0f}},
};

// Progress along a rail, from -1 to 1 and back, pausing at each end. The
// return trip plays the curve forwards again, so it keeps its character.
f32 back_and_forth(Ease curve, Seconds time) noexcept {
    constexpr f32 kPause  = 0.35f;
    constexpr f32 kTravel = 1.4f;
    constexpr f32 kCycle  = 2.0f * (kPause + kTravel);

    const auto t = static_cast<f32>(std::fmod(time, kCycle));
    if (t < kPause) {
        return -1.0f;
    }
    if (t < kPause + kTravel) {
        return lerp(-1.0f, 1.0f, anim::ease(curve, (t - kPause) / kTravel));
    }
    if (t < 2.0f * kPause + kTravel) {
        return 1.0f;
    }
    return lerp(1.0f, -1.0f, anim::ease(curve, (t - 2.0f * kPause - kTravel) / kTravel));
}

void draw_easing(QuadBatch& quads, const Box& panel, Seconds time) noexcept {
    quads.add(panel.center, panel.half_size, kPanel);

    constexpr f32 kRowPitch = 2.0f / kFamilies.size();
    constexpr f32 kRailEnd  = 0.86f;
    // In, Out, InOut: three lanes per row, from dark to light.
    constexpr std::array kLaneOffsets{0.055f, 0.0f, -0.055f};
    constexpr std::array kLaneShades{-0.35f, 0.0f, 0.45f};

    for (usize row = 0; row < kFamilies.size(); ++row) {
        const Family& family = kFamilies[row];
        const f32     y      = 1.0f - (static_cast<f32>(row) + 0.5f) * kRowPitch;
        if (row % 2 == 0) {
            quads.add(panel.at({0.0f, y}), {0.98f, 0.5f * kRowPitch}, kStripe);
        }
        quads.add(panel.at({0.0f, y}), {kRailEnd, 0.004f}, kRail);

        for (usize lane = 0; lane < kLaneOffsets.size(); ++lane) {
            const auto       curve = static_cast<Ease>(static_cast<usize>(family.in) + lane);
            const f32        shade = kLaneShades[lane];
            const gfx::Color color =
                shade < 0.0f ? mix(family.color, kPanel, -shade) : mix(family.color, kWhite, shade);
            const f32 x = kRailEnd * back_and_forth(curve, time);
            quads.add_square(panel.at({x, y + kLaneOffsets[lane]}), 0.022f, color);
        }
    }
}

// ---------------------------------------------------------------- followers

void draw_followers(QuadBatch& quads, const Box& arena, const sim::LabState& lab) noexcept {
    quads.add(arena.center, arena.half_size, kPanel);

    // The target: a hollow square, drawn as a filled one with a hole.
    const Vec2 target = arena.at(lab.target);
    quads.add_square(target, 0.06f, kGold);
    quads.add_square(target, 0.045f, kPanel);

    quads.add_square(arena.at(lab.spring_follower), 0.035f, kCoral);
    quads.add_square(arena.at(lab.smooth_follower), 0.035f, kTeal);
}

// ---------------------------------------------------------------- sequence

void draw_sequence(QuadBatch& quads, const Box& box, const sim::LabState& lab) noexcept {
    quads.add(box.center, box.half_size, kPanel);

    // The lap the sequence runs, as a faint outline.
    const Box lap = box.sub({}, {0.6f, 0.6f});
    quads.add(lap.center, lap.half_size, kRail);
    quads.add(lap.center, lap.half_size - Vec2{0.006f, 0.006f}, kPanel);

    quads.add_square(box.at(lab.sequence_position), 0.04f * lab.sequence_size, kViolet);
}

// ---------------------------------------------------------------- curve

// A heartbeat: a strong beat, a weaker echo, then rest. Its sharp turns are
// what keyframes do and easing curves cannot.
constexpr anim::Curve kHeartbeat = anim::Curve::smooth({
    {0.0f, 0.0f},
    {0.15f, 1.0f},
    {0.28f, 0.1f},
    {0.4f, 0.6f},
    {0.65f, 0.0f},
    {1.3f, 0.0f},
});

void draw_curve(QuadBatch& quads, const Box& box, Seconds time) noexcept {
    quads.add(box.center, box.half_size, kPanel);

    const auto plot = [](f32 t) {
        const f32 x = remap(t, kHeartbeat.start_time(), kHeartbeat.end_time(), -0.85f, 0.85f);
        return Vec2{x, -0.6f + 1.1f * kHeartbeat(t)};
    };

    constexpr usize kDots = 48;
    for (usize i = 0; i < kDots; ++i) {
        const f32 t = kHeartbeat.end_time() * static_cast<f32>(i) / (kDots - 1);
        quads.add_square(box.at(plot(t)), 0.007f, kRail);
    }

    const auto t      = static_cast<f32>(std::fmod(time, f64{kHeartbeat.end_time()}));
    const Vec2 marker = box.at(plot(t));
    quads.add({marker.x, box.center.y}, {0.003f, box.half_size.y * 0.85f}, kRail);
    quads.add_square(marker, 0.03f, mix(kCoral, kWhite, 0.4f * kHeartbeat(t)));
}

} // namespace

AnimationLabView::AnimationLabView() : quads_(std::make_unique<QuadBatch>()) {
}

AnimationLabView::~AnimationLabView() = default;

void AnimationLabView::render(const sim::Simulation& simulation, f32 alpha,
                              f32 aspect_ratio) noexcept {
    const sim::State&      previous = simulation.previous();
    const sim::State&      current  = simulation.current();
    const anim::StateBlend blend{alpha};

    // Kept in double precision until each animation wraps it to its own
    // period: f32 seconds would get jerky after a few hours.
    const Seconds       time   = blend(previous.time, current.time);
    const sim::LabState lab    = blend(previous.lab, current.lab);
    const Layout        layout = layout_for(aspect_ratio);

    draw_easing(*quads_, layout.easing, time);
    draw_followers(*quads_, layout.followers, lab);
    draw_sequence(*quads_, layout.sequence, lab);
    draw_curve(*quads_, layout.curve, time);
    quads_->draw(layout.to_clip);
}

} // namespace g2t::view
