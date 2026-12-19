#include <g2t/anim/ease.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/view/pause_screen.hpp>

#include <algorithm>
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

constexpr const MenuStyle::MissionPause& kPanel = kStyle.missions.pause;

// The mock-up's numbers for the missions' panel (pausePanel): the title's
// height around its centre (× its size), the header's line raised, the
// multiplier (× the header's size), the star (× the missions' screen's),
// the line before the challenge, the rows' smallest text (× theirs).
constexpr f32 kTitleHalf   = 0.55f;
constexpr f32 kHeaderRaise = 3.0f;
constexpr f32 kMultiplier  = 1.2f;
constexpr f32 kStar        = 0.85f;
constexpr f32 kSplitAlpha  = 0.35f;
constexpr f32 kLeastText   = 0.85f;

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

void PauseScreen::update(GameScreen screen, GameScreen previous,
                         const std::optional<PauseMissions>& missions, f32 dt) noexcept {
    update(screen, previous, dt);
    if (screen != GameScreen::Pause) {
        return; // leaving: as it was
    }
    missions_ = missions;
    if (!missions) {
        series_     = {};
        multiplier_ = {};
        return;
    }
    for (usize i = 0; i < kMissionSlots; ++i) {
        texts_.at(i) = MissionText::of(missions->missions.at(i).text);
    }
    texts_.back() = MissionText::of(missions->challenge ? missions->challenge->text : "");
    series_       = text_line("Série {}", missions->series);
    multiplier_   = text_line("×{}", missions->multiplier);
}

MissionLine PauseScreen::line(const PauseMissions& missions, usize slot) const noexcept {
    MissionLine line = slot < kMissionSlots ? missions.missions.at(slot)
                                            : missions.challenge.value_or(MissionLine{});
    line.text        = texts_.at(slot).view();
    return line;
}

f32 PauseScreen::panel_height(usize rows, f32 k, f32 scale) const noexcept {
    const f32 split = rows > kMissionSlots ? kPanel.split : 0.0f;
    return k * scale *
           ((2.0f * kPanel.padding) + kPanel.header + (static_cast<f32>(rows) * kPanel.row_height) +
            split);
}

void PauseScreen::place_missions(PauseLayout& layout, const ui::Screen& screen,
                                 const PauseMissions& missions) const noexcept {
    const f32   s      = layout.scale;
    const Rect  area   = screen.safe;
    const f32   margin = kUiStyle.margin * s;
    const bool  wide   = screen.size.x > screen.size.y;
    const usize rows   = kMissionSlots + (missions.challenge ? 1 : 0);
    const f32   panel  = panel_height(rows, 1.0f, s);
    const f32   title  = layout.title_size;
    const f32   big    = square_size(true, s);
    // Under the HUD's score and coins, which stay in sight under the veil.
    const UiStyle& hud_style = kUiStyle;
    const f32      hud  = area.min.y + margin +
                          ((hud_style.score.height + hud_style.gap + hud_style.coins.height) * s);
    const f32      room = area.max.y - margin - hud;
    // Short of room every gap and the panel's spacing shrink together.
    const auto squeeze = [](f32 fixed, f32 spaced, f32 space) {
        return std::max(kPanel.least, std::min(1.0f, (space - fixed) / spaced));
    };
    if (wide) {
        // The panel on the right under the HUD, the title and the row
        // centred in what is left.
        const f32 width = std::min(kPanel.width * s, area.size().x * kPanel.wide_width);
        const f32 left  = area.max.x - margin - width;
        const f32 k     = squeeze(0.0f, (kPanel.gap * s) + panel, room);
        const f32 top   = hud + (kPanel.gap * s * k);
        layout.squeeze  = k;
        layout.missions = {
            .min = {left, top},
            .max = {left + width, top + panel_height(rows, k, s)},
        };
        const f32 cx = (area.min.x + left) * 0.5f;
        layout.title = {cx, area.min.y + margin + (title * kTitleHalf)};
        const f32 row_y =
            std::max(area.min.y + (area.size().y * 0.5f),
                     layout.title.y + (title * kTitleHalf) + (kPanel.gap * s) + (big * 0.5f));
        static_cast<void>(square_row(kRow, {cx, row_y}, s, layout.buttons));
        return;
    }
    // From the HUD down: a gap, « Pause », a gap, the row and its labels, a
    // gap, the panel.
    const f32 hang  = label_hang(font_, true, s);
    const f32 fixed = (title * 2.0f * kTitleHalf) + big + hang;
    const f32 k     = squeeze(fixed, (3.0f * kPanel.gap * s) + panel, room);
    const f32 gap   = kPanel.gap * s * k;
    const f32 cx    = area.center().x;
    layout.squeeze  = k;
    layout.title    = {cx, hud + gap + (title * kTitleHalf)};
    const f32 row_y = layout.title.y + (title * kTitleHalf) + gap + (big * 0.5f);
    static_cast<void>(square_row(kRow, {cx, row_y}, s, layout.buttons));
    const f32 top   = row_y + (big * 0.5f) + hang + gap;
    const f32 width = std::min(kPanel.width * s, area.size().x - (2.0f * margin));
    layout.missions = {
        .min = {cx - (width * 0.5f), top},
        .max = {cx + (width * 0.5f), top + panel_height(rows, k, s)},
    };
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
    if (missions_) {
        place_missions(layout, screen, *missions_); // the title and the row move for the panel
    }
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
    if (missions_) {
        draw_missions(*missions_, look.dy, look.alpha);
    }
}

void PauseScreen::draw_missions(const PauseMissions& missions, f32 dy, f32 alpha) noexcept {
    const f32   s     = layout_.scale;
    const f32   k     = layout_.squeeze;
    const Rect  card  = moved(layout_.missions, dy);
    const f32   pad   = kPanel.padding * s * k;
    const f32   inner = card.size().x - (2.0f * pad);
    const f32   left  = card.min.x + pad;
    const usize rows  = kMissionSlots + (missions.challenge ? 1 : 0);
    batch_.box(card, ui::faded(panel(s), alpha));

    const f32 head = kPanel.head_size * s;
    missions_header(batch_, font_, left, card.max.x - pad,
                    card.min.y + pad + (kPanel.header * s * k * 0.5f) - (kHeaderRaise * s),
                    series_.view(), multiplier_.view(),
                    {
                        .size       = head,
                        .multiplier = head * kMultiplier,
                        .star       = kStyle.missions.header.star * s * kStar,
                    },
                    alpha, s);

    std::array<MissionLine, kMissionSlots + 1> lines{};
    for (usize i = 0; i < rows; ++i) {
        lines.at(i) = line(missions, i);
    }
    const f32            row_h = kPanel.row_height * s * k;
    const MissionRowLook look{
        .text_size = kPanel.text * s * std::max(kLeastText, k),
        .count_w   = count_width(font_, std::span(lines).first(rows), s),
        .one_line  = true,
        .bar_gap   = kPanel.bar_gap * k,
    };
    f32 y = card.min.y + pad + (kPanel.header * s * k);
    for (usize i = 0; i < kMissionSlots; ++i) {
        mission_row(batch_, font_, {.min = {left, y}, .max = {left + inner, y + row_h}},
                    lines.at(i), look, alpha, s);
        y += row_h;
    }
    if (!missions.challenge) {
        return;
    }
    // A thin line, then the challenge: our coin, its goal, its bar.
    const f32    split = kPanel.split * s * k;
    ui::BoxStyle rule;
    rule.top    = ui::rgba(kStyle.label.color, kSplitAlpha * alpha);
    rule.bottom = rule.top;
    rule.radius = s;
    batch_.box(
        {.min = {left, y + (split * 0.5f) - s}, .max = {left + inner, y + (split * 0.5f) + s}},
        rule);
    y += split;
    MissionRowLook coin = look;
    coin.coin           = true;
    mission_row(batch_, font_, {.min = {left, y}, .max = {left + inner, y + row_h}},
                lines.at(kMissionSlots), coin, alpha, s);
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
