#include <g2t/ui/color.hpp>
#include <g2t/ui/text.hpp>
#include <g2t/view/missions_screen.hpp>

#include <algorithm>
#include <array>
#include <utility>

namespace g2t::view {
namespace {

constexpr const MenuStyle&           kMenu  = kMenuStyle;
constexpr const MenuStyle::Missions& kStyle = kMenuStyle.missions;

constexpr ui::ButtonId kBack = 0;
constexpr ui::ButtonId kPlay = 1;

constexpr SquareButton kBackButton{
    .face  = kMenu.button.colors.blue,
    .icon  = ui::Icon::Back,
    .label = "Retour",
};

} // namespace

MissionsScreen::MissionsScreen(ui::Font font, const MissionsTuning& tuning)
    : font_{std::move(font)}, tuning_{tuning} {
}

ScreenInput MissionsScreen::feed(const input::Event& event) noexcept {
    const ui::ButtonResult    result = buttons_.feed(event);
    std::optional<FlowIntent> intent;
    if (result.pressed == kBack) {
        intent = FlowIntent::Back;
    } else if (result.pressed == kPlay) {
        intent = FlowIntent::Challenge;
    }
    return {.claimed = result.claimed, .intent = intent};
}

void MissionsScreen::update(GameScreen screen, GameScreen previous, const MissionsFrame& frame,
                            f32 dt) noexcept {
    clock_.update(screen, previous, dt);
    frame_      = frame;
    series_     = text_line("Série {}", frame.series);
    multiplier_ = text_line("×{}", frame.multiplier);
    hint_   = frame.multiplier >= frame.cap
                  ? text_line("{}{}{}", kStyle.hint.capped, frame.coins_past_cap, kStyle.hint.coins)
                  : text_line("{}{}", kStyle.hint.next, frame.multiplier + 1);
    day_    = view::day_text(frame.challenge.day);
    reward_ = text_line("{}", frame.challenge.reward);
}

void MissionsScreen::place_missions(MissionsLayout& layout, Vec2 top_centre, f32 width,
                                    f32 k) const noexcept {
    const f32 s      = layout.scale;
    const f32 pad    = kMenu.panel.padding * s;
    const f32 row_h  = (layout.wide ? kStyle.row.wide_height : kStyle.row.height) * s * k;
    const f32 header = kStyle.header.height * s * std::min(1.0f, k * tuning_.header_shrink);
    const f32 hint   = kStyle.hint.size * s;
    const f32 height = pad + header + (3.0f * row_h) + (hint * 1.6f) + (pad * 0.6f);
    const f32 left   = top_centre.x - (width * 0.5f);
    layout.missions  = {.min = {left, top_centre.y}, .max = {left + width, top_centre.y + height}};
    layout.header_y  = top_centre.y + pad + (header * 0.5f) - (tuning_.header_raise * s);
    layout.header_size = kStyle.header.size * s;
    layout.row_text    = (layout.wide ? kStyle.row.wide_text : kStyle.row.text) * s *
                         std::max(tuning_.least_text, k);
    for (usize i = 0; i < layout.rows.size(); ++i) {
        const f32 y       = top_centre.y + pad + header + (row_h * static_cast<f32>(i));
        layout.rows.at(i) = {.min = {left + pad, y}, .max = {left + width - pad, y + row_h}};
    }
    layout.count_w = count_width(font_, frame_.missions, s);
    layout.hint    = {top_centre.x, top_centre.y + pad + header + (3.0f * row_h) + (hint * 0.7f)};
}

void MissionsScreen::place_challenge(MissionsLayout& layout, Vec2 top_centre,
                                     f32 width) const noexcept {
    const MenuStyle::MissionChallenge& look   = kStyle.challenge;
    const f32                          s      = layout.scale;
    const f32                          pad    = kMenu.panel.padding * s;
    const f32                          title  = kStyle.header.size * s;
    const f32                          date   = look.date * s;
    const f32                          text   = look.text * s;
    const f32                          reward = look.reward * s;
    std::array<std::string_view, 3>    lines{};
    layout.challenge_lines = std::min<usize>(
        ui::wrap(font_, frame_.challenge.text, text, width - (2.0f * pad), lines), 2);
    const f32 line_h = text * kStyle.row.line_height;
    const f32 height = pad + (title * 1.1f) + (date * 1.3f) + (tuning_.date_gap * s) +
                       (static_cast<f32>(layout.challenge_lines) * line_h) +
                       (tuning_.reward_gap * s) + (reward * 1.3f) + (pad * 0.7f);
    const f32 left   = top_centre.x - (width * 0.5f);
    layout.challenge = {.min = {left, top_centre.y}, .max = {left + width, top_centre.y + height}};
}

void MissionsScreen::place_buttons(MissionsLayout& layout, Vec2 center) const noexcept {
    const f32  s    = layout.scale;
    const f32  size = square_size(false, s);
    const f32  gap  = kMenu.button.gap * s;
    const Vec2 action{kStyle.challenge.width * s, kStyle.challenge.height * s};
    const f32  left = center.x - ((size + gap + action.x) * 0.5f);
    layout.back     = {
        .min = {left, center.y - (size * 0.5f)},
        .max = {left + size, center.y + (size * 0.5f)},
    };
    layout.play = {
        .min = {left + size + gap, center.y - (action.y * 0.5f)},
        .max = {left + size + gap + action.x, center.y + (action.y * 0.5f)},
    };
    layout.back_touch = inflated(layout.back, tuning_.touch_slop * s);
    layout.play_touch = inflated(layout.play, tuning_.touch_slop * s);
}

MissionsLayout MissionsScreen::layout_on(const ui::Screen& screen) const noexcept {
    const f32  s      = screen.scale;
    const Rect area   = screen.safe;
    const f32  width  = area.size().x;
    const f32  margin = kUiStyle.margin * s;
    const f32  size   = square_size(false, s);
    const f32  hang   = label_hang(font_, false, s);
    const f32  bottom = area.max.y - margin - hang - (size * 0.5f); // the buttons' row, lowest

    MissionsLayout layout{.scale = s, .wide = screen.size.x > screen.size.y};
    if (layout.wide) {
        const f32 column  = std::min(kStyle.panel.wide_width * s, (width * 0.5f) - (1.5f * margin));
        const f32 left    = area.min.x + (width * tuning_.landscape_left);
        const f32 right   = area.min.x + (width * tuning_.landscape_right);
        layout.title_size = kMenu.title.size * s * kMenu.settings.wide_title;
        layout.title      = {left, area.min.y + margin + (layout.title_size * tuning_.title_line)};
        const f32 top     = layout.title.y + (layout.title_size * tuning_.panel_below);
        const f32 k       = std::clamp((area.max.y - margin - top - (tuning_.wide_room * s)) /
                                           (3.0f * kStyle.row.wide_height * s),
                                       tuning_.least, 1.0f);
        place_missions(layout, {left, top}, column, k);
        place_challenge(layout, {right, top}, column);
        const f32 under = layout.challenge.max.y + (kMenu.panel.padding * s) + (size * 0.5f);
        place_buttons(layout, {right, std::min(under, bottom)});
        return layout;
    }
    const f32 cx      = area.center().x;
    layout.title_size = kMenu.title.size * s;
    layout.title      = {cx, area.min.y + margin + (layout.title_size * tuning_.title_line)};
    const f32 top     = layout.title.y + (layout.title_size * tuning_.panel_below);
    const f32 column  = std::min(kStyle.panel.width * s, width - (2.0f * margin));
    // The rows squeezed when both panels do not fit above the buttons.
    const f32 room =
        bottom - (size * 0.5f) - (tuning_.button_gap * s) - top - (kStyle.panel.gap * s);
    const f32 fixed = (2.0f * kMenu.panel.padding * s) + (kStyle.header.height * s) +
                      (1.6f * kStyle.hint.size * s) + (tuning_.challenge_room * s);
    const f32 k = std::clamp((room - fixed) / (3.0f * kStyle.row.height * s), tuning_.least, 1.0f);
    place_missions(layout, {cx, top}, column, k);
    place_challenge(layout, {cx, layout.missions.max.y + (kStyle.panel.gap * s)}, column);
    place_buttons(layout, {cx, bottom});
    return layout;
}

void MissionsScreen::build(const ui::Screen& screen) noexcept {
    batch_.clear();
    buttons_.clear();
    layout_ = layout_on(screen);

    const f32 t     = clock_.time;
    const f32 leave = kMenu.transition.leave.duration;
    const f32 slide = kMenu.transition.slide * screen.scale;
    switch (clock_.screen) {
    case GameScreen::Missions:
        draw(presence(t, tuning_.enter, 1e9f, {.slide = slide}), true);
        buttons_.add(kBack, screen.normalized(layout_.back_touch));
        if (frame_.ready) {
            buttons_.add(kPlay, screen.normalized(layout_.play_touch));
        }
        return;
    case GameScreen::Title:
        if (clock_.previous == GameScreen::Missions && t < leave) {
            draw(presence(t, -1.0f, 0.0f, {.slide = slide}), false);
        }
        return;
    case GameScreen::Departure:
        // « Jouer le défi »: thrown down, speeding up, without fading.
        if (clock_.previous == GameScreen::Missions && t < leave) {
            draw(
                presence(t, -1.0f, 0.0f,
                         {.side = 1.0f, .slide = tuning_.throw_away * screen.scale, .fade = false}),
                false);
        }
        return;
    default: return;
    }
}

void MissionsScreen::draw(const Presence& look, bool touchable) noexcept {
    if (look.alpha <= 0.0f) {
        return;
    }
    centred_title(batch_, font_, kStyle.title, layout_.title + Vec2{0.0f, look.dy},
                  layout_.title_size, look.alpha);
    if (frame_.ready) {
        draw_missions(look.dy, look.alpha);
        draw_challenge(look.dy, look.alpha);
    }
    draw_buttons(look.dy, look.alpha, touchable);
}

void MissionsScreen::draw_missions(f32 dy, f32 alpha) noexcept {
    const f32  s    = layout_.scale;
    const f32  pad  = kMenu.panel.padding * s;
    const Rect card = moved(layout_.missions, dy);
    batch_.box(card, ui::faded(panel(s), alpha));
    missions_header(batch_, font_, card.min.x + pad, card.max.x - pad, layout_.header_y + dy,
                    series_.view(), multiplier_.view(),
                    {
                        .size       = layout_.header_size,
                        .multiplier = kStyle.header.multiplier * s,
                        .star       = kStyle.header.star * s,
                    },
                    alpha, s);
    for (usize i = 0; i < layout_.rows.size(); ++i) {
        mission_row(batch_, font_, moved(layout_.rows.at(i), dy), frame_.missions.at(i),
                    {.text_size = layout_.row_text, .count_w = layout_.count_w}, alpha, s);
    }
    const f32 size =
        fitted_size(font_, hint_.view(), kStyle.hint.size * s, card.size().x - (2.0f * pad));
    centred_text(batch_, font_, hint_.view(), layout_.hint + Vec2{0.0f, dy},
                 ui::faded(text_style(size, kMenu.label.color), alpha));
}

void MissionsScreen::draw_challenge(f32 dy, f32 alpha) noexcept {
    const MenuStyle::MissionChallenge& look  = kStyle.challenge;
    const MissionsChallenge&           today = frame_.challenge;
    const f32                          s     = layout_.scale;
    const f32                          pad   = kMenu.panel.padding * s;
    const Rect                         card  = moved(layout_.challenge, dy);
    const f32                          inner = card.size().x - (2.0f * pad);
    const f32                          left  = card.min.x + pad;
    batch_.box(card, ui::faded(panel(s), alpha));

    const f32 title = kStyle.header.size * s;
    const f32 date  = look.date * s;
    const f32 text  = look.text * s;
    f32       y     = card.min.y + pad + (title * 0.45f);
    left_text(batch_, font_, look.title, {left, y},
              ui::faded(text_style(title, kMenu.heading.color), alpha));
    y += (title * 0.65f) + (date * 0.75f);
    left_text(batch_, font_, day_.view(), {left, y},
              ui::faded(text_style(fitted_size(font_, day_.view(), date, inner), kMenu.label.color),
                        alpha));
    y += (date * 0.55f) + (tuning_.date_gap * s);
    std::array<std::string_view, 3> lines{};
    const usize count  = std::min<usize>(ui::wrap(font_, today.text, text, inner, lines), 2);
    const f32   line_h = text * kStyle.row.line_height;
    for (usize i = 0; i < count; ++i) {
        left_text(batch_, font_, lines.at(i), {left, y + (line_h * (static_cast<f32>(i) + 0.5f))},
                  ui::faded(text_style(fitted_size(font_, lines.at(i), text, inner)), alpha));
    }
    const f32 reward = look.reward * s;
    y += (static_cast<f32>(count) * line_h) + (tuning_.reward_gap * s) + (reward * 1.3f * 0.5f);

    // The reward on the right: our coin, « 250 » (dimmed once won); the state on the left.
    const f32 paid = alpha * (today.won ? 0.5f : 1.0f);
    const f32 icon = reward * 1.05f;
    const f32 number =
        right_text(batch_, font_, reward_.view(), {card.max.x - pad, y},
                   ui::faded(text_style(reward, kUiStyle.text.color, ui::Digits::Tabular), paid));
    batch_.coin({card.max.x - pad - number - (tuning_.coin_gap * s) - (icon * 0.5f), y}, icon,
                ui::faded(coin_style(s), paid));
    const std::string_view state = today.won ? look.won : look.once;
    const f32              size  = fitted_size(font_, state, kStyle.hint.size * s,
                                               inner - number - icon - (tuning_.reward_room * s));
    left_text(
        batch_, font_, state, {left, y},
        ui::faded(text_style(size, today.won ? kMenu.button.colors.green.top : kMenu.label.color),
                  alpha));
}

void MissionsScreen::draw_buttons(f32 dy, f32 alpha, bool touchable) noexcept {
    const f32 s = layout_.scale;
    square_button(batch_, font_, moved(layout_.back, dy), kBackButton,
                  touchable && buttons_.held(kBack), alpha, s);
    if (!frame_.ready) {
        return;
    }
    // « Jouer le défi »: a wide button lit like the square ones, in green.
    const bool held = touchable && buttons_.held(kPlay);
    const Rect lit  = moved(layout_.play, dy + button_sink(held, kMenu.button.held.sink, s));
    batch_.box(lit,
               ui::faded(button(menu_face(kMenu.button.colors.green), lit.size().y * 0.3f, held, s),
                         alpha));
    const MenuStyle::MissionChallenge& look = kStyle.challenge;
    const f32 size = fitted_size(font_, look.action, look.size * s,
                                 lit.size().x - (tuning_.action_padding * s), ui::Digits::Tabular);
    centred_text(batch_, font_, look.action, lit.center(),
                 ui::faded(text_style(size, kUiStyle.text.color, ui::Digits::Tabular), alpha));
}

} // namespace g2t::view
