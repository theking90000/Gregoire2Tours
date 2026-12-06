#include <g2t/anim/curve.hpp>
#include <g2t/anim/ease.hpp>
#include <g2t/anim/interpolate.hpp>
#include <g2t/anim/smooth.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/view/animation_lab_view.hpp>
#include <g2t/view/lab_layout.hpp>

#include "quad_batch.hpp"

#include <array>
#include <cmath>

namespace g2t::view {

namespace {

using anim::Ease;

// ---------------------------------------------------------------- layout
//
// Layout units: each panel is a [-1, 1] square, y up. The three panels (grid
// demo, easing, other demos) are placed in the safe area by lab_layout().

// Set to false to hide the outline of the safe area (drawn only when the
// screen has one, on a phone or with G2T_SAFE_AREA).
constexpr bool kShowSafeArea = true;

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

// A normalized screen rectangle (origin top-left, y down) as a box in layout
// units, `to_clip` being the layout units → clip space scale.
Box to_box(const Rect& rect, Vec2 to_clip) noexcept {
    const Vec2 center = rect.center();
    const Vec2 size   = rect.size();
    return {
        .center    = {(2.0f * center.x - 1.0f) / to_clip.x, (1.0f - 2.0f * center.y) / to_clip.y},
        .half_size = {size.x / to_clip.x, size.y / to_clip.y},
    };
}

struct Layout {
    Vec2 to_clip{}; // layout units → clip space
    Box  grid{};
    Box  easing{};
    Box  followers{};
    Box  sequence{};
    Box  curve{};
};

// None when the safe area is empty: there is nothing to draw then.
std::optional<Layout> layout_for(const Rect& safe, f32 aspect_ratio) noexcept {
    const LabLayout panels = lab_layout(safe, aspect_ratio);
    // A normalized width w spans 2w in clip space: a panel's half size, 1
    // layout unit, is its normalized size.
    const Vec2 to_clip = panels.easing.size();
    if (to_clip.x <= 0.0f || to_clip.y <= 0.0f) {
        return std::nullopt;
    }
    const Box demos = to_box(panels.demos, to_clip);
    return Layout{
        .to_clip   = to_clip,
        .grid      = to_box(panels.grid, to_clip),
        .easing    = to_box(panels.easing, to_clip),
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

// ---------------------------------------------------------------- safe area

// A thin frame just inside the safe area, to check where the panels may go.
void draw_safe_area(QuadBatch& quads, const Rect& safe, Vec2 to_clip, f32 aspect_ratio) noexcept {
    constexpr f32    kThickness = 0.002f; // of the screen height
    const Vec2       line{kThickness / std::fmax(aspect_ratio, 1e-6f), kThickness};
    const std::array edges{
        Rect{.min = safe.min, .max = {safe.max.x, safe.min.y + line.y}},
        Rect{.min = {safe.min.x, safe.max.y - line.y}, .max = safe.max},
        Rect{.min = safe.min, .max = {safe.min.x + line.x, safe.max.y}},
        Rect{.min = {safe.max.x - line.x, safe.min.y}, .max = safe.max},
    };
    for (const Rect& edge : edges) {
        const Box box = to_box(edge, to_clip);
        quads.add(box.center, box.half_size, kRail);
    }
}

// ---------------------------------------------------------------- grid demo

// The cells, and the gesture indicator below them, in panel units.
constexpr Vec2 kGridCenter{0.0f, 0.15f};
constexpr f32  kCellPitch    = 0.48f;
constexpr f32  kCellHalfSize = 0.21f;
constexpr f32  kSquareHalf   = 0.15f;
constexpr Vec2 kPadCenter{0.0f, -0.8f};
constexpr f32  kPadPitch    = 0.1f;
constexpr f32  kPadDotHalf  = 0.04f;
constexpr f32  kGestureFade = 0.6f; // seconds for the indicator to settle

// Where cell (column, row) sits in its panel.
Vec2 cell_position(Vec2 cell) noexcept {
    return kGridCenter + cell * kCellPitch;
}

Vec2 pad_offset(const input::Gesture& gesture) noexcept {
    if (gesture.type == input::GestureType::Tap) {
        return {};
    }
    switch (gesture.direction) {
    case input::Direction::Left: return {-1.0f, 0.0f};
    case input::Direction::Right: return {1.0f, 0.0f};
    case input::Direction::Up: return {0.0f, 1.0f};
    case input::Direction::Down: return {0.0f, -1.0f};
    }
    return {};
}

// The last swipe or tap: a dot of a 3 × 3 pad lights up (centre for a tap),
// teal for a finger, violet for the mouse, then settles to a softer colour.
void draw_gesture(QuadBatch& quads, const Box& panel, const std::optional<input::Gesture>& gesture,
                  Seconds now) noexcept {
    for (int row = -1; row <= 1; ++row) {
        for (int column = -1; column <= 1; ++column) {
            const Vec2 offset{static_cast<f32>(column), static_cast<f32>(row)};
            quads.add_square(panel.at(kPadCenter + offset * kPadPitch), kPadDotHalf * 0.6f, kRail);
        }
    }
    if (!gesture) {
        return;
    }
    const f32        age   = saturate(static_cast<f32>(now - gesture->time) / kGestureFade);
    const gfx::Color color = gesture->kind == input::PointerKind::Touch ? kTeal : kViolet;
    const Vec2       dot   = panel.at(kPadCenter + pad_offset(*gesture) * kPadPitch);
    quads.add_square(dot, kPadDotHalf * (1.0f + 0.6f * (1.0f - age)),
                     mix(mix(kWhite, color, age), kPanel, 0.3f * age));
}

void draw_grid(QuadBatch& quads, const Box& panel, Vec2 square, bool paused) noexcept {
    quads.add(panel.center, panel.half_size, kPanel);
    for (int row = -1; row <= 1; ++row) {
        for (int column = -1; column <= 1; ++column) {
            const Vec2 cell{static_cast<f32>(column), static_cast<f32>(row)};
            quads.add_square(panel.at(cell_position(cell)), kCellHalfSize, kStripe);
        }
    }
    quads.add_square(panel.at(cell_position(square)), kSquareHalf,
                     paused ? mix(kGold, kPanel, 0.6f) : kGold);
    if (paused) {
        // The usual pause sign: two bars over the grid.
        for (const f32 x : {-0.1f, 0.1f}) {
            quads.add(panel.at(kGridCenter + Vec2{x, 0.0f}), {0.05f, 0.2f}, kWhite);
        }
    }
}

} // namespace

AnimationLabView::AnimationLabView() : quads_(std::make_unique<QuadBatch>()) {
}

AnimationLabView::~AnimationLabView() = default;

void AnimationLabView::render(const sim::Simulation& simulation, f32 alpha, f32 aspect_ratio,
                              const Rect& safe, const std::optional<input::Gesture>& last_gesture,
                              Seconds now) noexcept {
    const sim::State&      previous = simulation.previous();
    const sim::State&      current  = simulation.current();
    const anim::StateBlend blend{alpha};

    // Kept in double precision until each animation wraps it to its own
    // period: f32 seconds would get jerky after a few hours. Play time stands
    // still during a pause, and so does everything drawn from it.
    const Seconds       time = blend(previous.play_time, current.play_time);
    const sim::LabState lab  = blend(previous.lab, current.lab);

    // The grid square glides to the simulation's cell, at the pace of play
    // time: frozen during a pause, the same at any frame rate.
    const Vec2 cell{static_cast<f32>(current.grid.column), static_cast<f32>(current.grid.row)};
    const f32  dt = last_time_ ? static_cast<f32>(std::fmax(time - *last_time_, 0.0)) : 0.0f;
    square_ =
        last_time_ ? anim::smooth_damp(square_, cell, square_velocity_, kGridSmoothTime, dt) : cell;
    last_time_ = time;

    const std::optional<Layout> layout = layout_for(safe, aspect_ratio);
    if (!layout) {
        return;
    }
    if (kShowSafeArea && safe != kUnitRect) {
        draw_safe_area(*quads_, safe, layout->to_clip, aspect_ratio);
    }
    draw_grid(*quads_, layout->grid, square_, current.paused);
    draw_gesture(*quads_, layout->grid, last_gesture, now);
    draw_easing(*quads_, layout->easing, time);
    draw_followers(*quads_, layout->followers, lab);
    draw_sequence(*quads_, layout->sequence, lab);
    draw_curve(*quads_, layout->curve, time);
    quads_->draw(layout->to_clip);
}

} // namespace g2t::view
