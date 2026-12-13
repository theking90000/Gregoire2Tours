#include <g2t/anim/ease.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/view/pause_screen.hpp>

#include <cmath>
#include <utility>

namespace g2t::view {
namespace {

constexpr const MenuStyle& kStyle = kMenuStyle;

// The row, in the mock-up's order (PAUSE_ROW): a button's id is its place.
constexpr std::array<SquareButton, PauseLayout::kButtons> kRow{
    SquareButton{
        .face  = kStyle.button.colors.green,
        .icon  = ui::Icon::Play,
        .label = "Reprendre",
        .big   = true,
    },
    SquareButton{.face = kStyle.button.colors.blue, .icon = ui::Icon::Replay, .label = "Rejouer"},
    SquareButton{.face = kStyle.button.colors.violet, .icon = ui::Icon::Home, .label = "Menu"},
};
constexpr std::array<FlowIntent, PauseLayout::kButtons> kIntents{
    FlowIntent::Resume,
    FlowIntent::Replay,
    FlowIntent::Menu,
};

constexpr std::string_view kTitle = "Pause";
// 3, 2, 1, then « Go ! » (kMenuStyle.countdown.go).
constexpr std::array<std::string_view, 3> kCount{"3", "2", "1"};

// The veil lifts as the countdown runs (the mock-up's drawCountdown).
constexpr anim::Ease kVeilLift = anim::Ease::SineInOut;

} // namespace

PauseScreen::PauseScreen(ui::Font font, const PauseTuning& tuning)
    : font_{std::move(font)}, tuning_{tuning} {
}

ScreenInput PauseScreen::feed(const input::Event& event) noexcept {
    const ui::ButtonResult    result = buttons_.feed(event);
    std::optional<FlowIntent> intent;
    if (result.pressed && *result.pressed < kIntents.size()) {
        intent = kIntents.at(*result.pressed);
    }
    return {.claimed = result.claimed, .intent = intent};
}

void PauseScreen::update(GameScreen screen, GameScreen previous, f32 dt) noexcept {
    clock_.update(screen, previous, dt);
}

PauseLayout PauseScreen::layout_on(const ui::Screen& screen) const noexcept {
    const f32  scale  = screen.scale;
    const Rect area   = screen.safe;
    const f32  height = area.size().y;
    const bool wide   = screen.size.x > screen.size.y;
    const f32  cx     = area.center().x;

    PauseLayout layout{.scale = scale, .title_size = kStyle.title.size * scale};
    layout.title = {
        cx,
        area.min.y + (wide ? (kUiStyle.margin * scale) + (layout.title_size * 0.55f)
                           : height * tuning_.portrait_title),
    };
    const f32 row_y = area.min.y + (height * (wide ? tuning_.landscape_row : tuning_.portrait_row));
    static_cast<void>(square_row(kRow, {cx, row_y}, scale, layout.buttons));
    for (usize i = 0; i < layout.buttons.size(); ++i) {
        layout.touches.at(i) = inflated(layout.buttons.at(i), tuning_.touch_slop * scale);
    }
    layout.count = area.center();
    return layout;
}

void PauseScreen::build(const ui::Screen& screen) noexcept {
    batch_.clear();
    buttons_.clear();
    layout_ = layout_on(screen);
    size_   = screen.size;

    const f32 t     = clock_.time;
    const f32 leave = kStyle.transition.leave.duration;
    const f32 slide = kStyle.transition.slide * screen.scale;
    switch (clock_.screen) {
    case GameScreen::Pause: {
        const Presence look = presence(t, 0.0f, 1e9f, {.slide = slide});
        draw_menu(look, look.alpha, true);
        for (usize i = 0; i < layout_.touches.size(); ++i) {
            buttons_.add(static_cast<ui::ButtonId>(i), screen.normalized(layout_.touches.at(i)));
        }
        return;
    }
    case GameScreen::Countdown:
        if (clock_.previous != GameScreen::Pause) {
            return;
        }
        // The menu leaves under the veil, which stays; then the countdown
        // lifts it.
        if (t < leave) {
            draw_menu(presence(t, -1.0f, 0.0f, {.slide = slide}), 1.0f, false);
        } else {
            draw_count(t - leave);
        }
        return;
    case GameScreen::Departure: // « Rejouer »: the next game appears as the veil lifts
    case GameScreen::Title:     // « Menu »
        if (clock_.previous == GameScreen::Pause && t < leave) {
            const Presence look = presence(t, -1.0f, 0.0f, {.slide = slide});
            draw_menu(look, look.alpha, false);
        }
        return;
    default: return;
    }
}

void PauseScreen::draw_menu(const Presence& look, f32 veil_alpha, bool touchable) noexcept {
    if (veil_alpha > 0.0f) {
        batch_.box({.min = {}, .max = size_}, ui::faded(veil(), veil_alpha));
    }
    if (look.alpha <= 0.0f) {
        return;
    }
    centred_title(batch_, font_, kTitle, layout_.title + Vec2{0.0f, look.dy}, layout_.title_size,
                  look.alpha);
    for (usize i = 0; i < kRow.size(); ++i) {
        const bool held = touchable && buttons_.held(static_cast<ui::ButtonId>(i));
        square_button(batch_, font_, moved(layout_.buttons.at(i), look.dy), kRow.at(i), held,
                      look.alpha, layout_.scale);
    }
}

void PauseScreen::draw_count(f32 time) noexcept {
    const MenuStyle::Countdown& count = kStyle.countdown;
    const f32                   total = 4.0f * count.step;
    if (time < 0.0f || time >= total) {
        return;
    }
    batch_.box({.min = {}, .max = size_},
               ui::faded(veil(), 1.0f - anim::ease(kVeilLift, time / total)));

    const auto step = static_cast<usize>(std::floor(time / count.step));
    const f32  u    = time - (static_cast<f32>(step) * count.step);
    const bool go   = step >= kCount.size();
    // It strikes: from big down to its size with a small bounce, then fades
    // at the end of its step.
    const f32 pop = count.pop.from +
                    ((1.0f - count.pop.from) * anim::ease(count.pop.ease, u / count.pop.duration));
    const f32 alpha = saturate(u / tuning_.count_fade_in) *
                      (1.0f - anim::ease(count.fade.ease, (u - (count.step - count.fade.duration)) /
                                                              count.fade.duration));
    const f32 size  = (go ? count.go.size : count.size) * layout_.scale * pop;
    centred_title(batch_, font_, go ? count.go.text : kCount.at(step), layout_.count, size, alpha,
                  go ? ui::Digits::Proportional : ui::Digits::Tabular);
}

} // namespace g2t::view
