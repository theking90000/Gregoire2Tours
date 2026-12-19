#include <g2t/anim/ease.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/ui/text.hpp>
#include <g2t/view/over_screen.hpp>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <memory>
#include <numbers>
#include <utility>

namespace g2t::view {
namespace {

constexpr const MenuStyle& kStyle = kMenuStyle;

constexpr std::array<SquareButton, OverLayout::kButtons> kRow{
    SquareButton{
        .face  = kStyle.button.colors.green,
        .icon  = ui::Icon::Replay,
        .label = "Rejouer",
        .big   = true,
    },
    SquareButton{.face = kStyle.button.colors.violet, .icon = ui::Icon::Home, .label = "Menu"},
};
constexpr std::array<FlowIntent, OverLayout::kButtons> kIntents{
    FlowIntent::Replay,
    FlowIntent::Menu,
};

constexpr std::string_view kTitle = "Partie terminée";
constexpr std::string_view kScore = "Score";

// `value` written into `chars` from `at`; the end.
template <typename T>
[[nodiscard]] usize write(std::array<char, 24>& chars, usize at, T value) noexcept {
    const auto end = std::to_chars(std::next(chars.data(), static_cast<std::ptrdiff_t>(at)),
                                   std::to_address(chars.end()), value)
                         .ptr;
    return static_cast<usize>(end - chars.data());
}

[[nodiscard]] usize append(std::array<char, 24>& chars, usize at, std::string_view text) noexcept {
    const usize count = std::min(text.size(), chars.size() - at);
    std::ranges::copy(text.substr(0, count),
                      std::next(chars.begin(), static_cast<std::ptrdiff_t>(at)));
    return at + count;
}

[[nodiscard]] u64 rounded(f64 value) noexcept {
    return static_cast<u64>(std::max(0.0, std::round(value)));
}

} // namespace

RecordNote record_note(const OverFrame& frame) noexcept {
    if (frame.new_best) {
        return frame.first_game ? RecordNote::First : RecordNote::Beaten;
    }
    return frame.previous_best > 0 ? RecordNote::Previous : RecordNote::None;
}

usize format_distance(f64 metres, f64 kilometres_from, std::array<char, 24>& out) noexcept {
    if (metres < kilometres_from) {
        return append(out, write(out, 0, rounded(metres)), " m");
    }
    const u64 tenths = rounded(metres / 100.0);
    usize     at     = write(out, 0, tenths / 10);
    at               = append(out, at, ",");
    at               = write(out, at, tenths % 10);
    return append(out, at, " km");
}

OverScreen::OverScreen(ui::Font font, const OverTuning& tuning)
    : font_{std::move(font)}, tuning_{tuning} {
}

ScreenInput OverScreen::feed(const input::Event& event) noexcept {
    const ui::ButtonResult    result = buttons_.feed(event);
    std::optional<FlowIntent> intent;
    if (result.pressed && *result.pressed < kIntents.size()) {
        intent = kIntents.at(*result.pressed);
    }
    return {.claimed = result.claimed, .intent = intent};
}

void OverScreen::update(GameScreen screen, GameScreen previous, const OverFrame& frame,
                        f32 dt) noexcept {
    clock_.update(screen, previous, dt);
    if (screen == GameScreen::Over) {
        frame_ = frame; // as the screen leaves, the next game's are not shown
        // The missions' texts are kept: the app's change with the next series.
        const MenuStyle::MissionOver& over = kStyle.missions.over;
        OverMissions&                 kept = frame_.missions;
        kept.done_count                    = std::min(kept.done_count, kept.done.size());
        for (usize i = 0; i < kept.done.size(); ++i) {
            done_.at(i)     = MissionText::of(i < kept.done_count ? kept.done.at(i) : "");
            kept.done.at(i) = {};
        }
        challenge_ =
            kept.challenge > 0 ? text_line("{}{}", over.challenge, kept.challenge) : TextLine{};
        if (kept.series > 0) {
            series_ = text_line("{}{} !", over.series, kept.series);
        } else if (kept.coins > 0) {
            series_ = text_line("{}{}{}", over.series_coins, kept.coins, over.coins);
        } else {
            series_ = {};
        }
    }
    const MenuStyle::Roll& roll = kStyle.over.roll;
    const f32              from = kStyle.transition.enter.duration + roll.delay;
    format(screen == GameScreen::Over ? anim::ease(roll.ease, (clock_.time - from) / roll.duration)
                                      : 1.0f);
}

void OverScreen::format(f32 roll) noexcept {
    const f64 share = roll;
    score_.size     = write(score_.chars, 0, rounded(frame_.score * share));
    distance_.size =
        format_distance(frame_.distance * share, tuning_.kilometres_from, distance_.chars);
    final_distance_.size =
        format_distance(frame_.distance, tuning_.kilometres_from, final_distance_.chars);
    coins_.size = write(coins_.chars, append(coins_.chars, 0, "+"),
                        rounded(static_cast<f64>(frame_.coins) * share));

    const MenuStyle::Record& record = kStyle.over.record;
    note_                           = record_note(frame_);
    switch (note_) {
    case RecordNote::Beaten: record_ = text_line("{}", record.badge.text); break;
    case RecordNote::First: record_ = text_line("{}", record.badge.first); break;
    case RecordNote::Previous:
        record_ = text_line("{}{}", record.previous.text, frame_.previous_best);
        break;
    case RecordNote::None: record_ = {}; break;
    }
}

OverLayout OverScreen::layout_on(const ui::Screen& screen) const noexcept {
    const f32  scale  = screen.scale;
    const Rect area   = screen.safe;
    const f32  height = area.size().y;
    const f32  margin = kUiStyle.margin * scale;
    const bool wide   = screen.size.x > screen.size.y;
    const f32  cx     = area.center().x;

    OverLayout layout{.scale = scale, .missions_scale = scale};
    const f32  wanted = kStyle.title.size * scale;
    const f32  room   = area.size().x - (4.0f * margin);
    layout.title_size = fitted_size(font_, kTitle, wanted, room);
    layout.title      = {
        cx,
        area.min.y +
            (wide ? margin + (layout.title_size * 0.55f) : height * tuning_.portrait_title),
    };

    // The card: « Score », the score, then the distance and the coins.
    const f32 pad    = kStyle.panel.padding * scale;
    const f32 gap    = kUiStyle.gap * scale;
    const f32 label  = kStyle.label.size * scale;
    const f32 score  = kStyle.over.score.size * scale;
    const f32 stat   = kStyle.over.stat.height * scale;
    const f32 card_w = kStyle.panel.width * scale;
    // The record's line (C14), when the card has something to say of it.
    const f32 slot =
        record_note(frame_) == RecordNote::None ? 0.0f : kStyle.over.record.slot * scale;
    const f32 card_h =
        pad + label + gap + (score * tuning_.score_line) + (gap * 2.0f) + slot + stat + pad;
    const f32 big = square_size(true, scale);
    const f32 row_w =
        square_size(true, scale) + square_size(false, scale) + (kStyle.button.gap * scale);
    // C31: the missions done in the game, under the card (upright) or
    // under the buttons (wide).
    f32       missions_h = missions_height(scale);
    const f32 apart      = tuning_.missions_gap * scale;
    Vec2      card_min{};
    Vec2      row{};
    Vec2      missions{}; // the panel's top centre
    if (wide) {
        const f32 between = tuning_.between * scale;
        const f32 right_w = std::max(row_w, missions_h > 0.0f ? card_w : 0.0f);
        // Never under the title (C14 choice 15: the record's line makes the
        // card taller).
        card_min = {
            cx - ((card_w + between + right_w) * 0.5f),
            std::max(area.min.y + (height * tuning_.landscape_card) - (card_h * 0.5f),
                     layout.title.y + (layout.title_size * 0.75f)),
        };
        row = {
            card_min.x + card_w + between + (right_w * 0.5f),
            missions_h > 0.0f ? card_min.y + (big * 0.5f) : card_min.y + (card_h * 0.5f),
        };
        missions = {row.x, row.y + (big * 0.5f) + label_hang(font_, true, scale) + apart};
    } else {
        card_min = {
            cx - (card_w * 0.5f),
            layout.title.y + (layout.title_size * tuning_.card_below),
        };
        missions = {cx, card_min.y + card_h + apart};
        row      = {
            cx,
            card_min.y + card_h + (missions_h > 0.0f ? missions_h + apart : 0.0f) +
                (tuning_.row_below * scale) + (big * 0.5f),
        };
    }
    if (missions_h > 0.0f) {
        // Many lines (three missions, the challenge, the ribbon: more than
        // the mock-up's cases) may not fit under it all: everything rises,
        // never over the title; then the panel shrinks (wide), to
        // `missions_least` at most.
        const f32 limit  = area.max.y - margin;
        const f32 bottom = std::max(missions.y + missions_h,
                                    row.y + (big * 0.5f) + label_hang(font_, true, scale));
        const f32 most   = card_min.y - (layout.title.y + (layout.title_size * 0.75f));
        const f32 lift   = std::clamp(bottom - limit, 0.0f, std::max(most, 0.0f));
        card_min.y -= lift;
        row.y -= lift;
        missions.y -= lift;
        const f32 excess = bottom - lift - limit;
        if (excess > 0.0f) {
            const f32 k = std::max(tuning_.missions_least, (missions_h - excess) / missions_h);
            if (!wide) {
                row.y -= missions_h * (1.0f - k); // under the panel
            }
            missions_h *= k;
            layout.missions_scale = scale * k;
        }
    }
    layout.card = {.min = card_min, .max = card_min + Vec2{card_w, card_h}};
    if (missions_h > 0.0f) {
        layout.missions = {
            .min = {missions.x - (card_w * 0.5f), missions.y},
            .max = {missions.x + (card_w * 0.5f), missions.y + missions_h},
        };
    }

    const f32 below_score =
        card_min.y + pad + label + gap + (score * tuning_.score_line) + (gap * 2.0f);
    if (slot > 0.0f) {
        // Centred half a gap higher than the slot's middle (the mock-up's).
        layout.record = {
            .min = {card_min.x + pad, below_score - (gap * 0.5f)},
            .max = {card_min.x + card_w - pad, below_score - (gap * 0.5f) + slot},
        };
    }
    const f32 pills_y = below_score + slot;
    const f32 pill_w  = (card_w - (2.0f * pad) - gap) * 0.5f;
    layout.distance   = {
        .min = {card_min.x + pad, pills_y},
        .max = {card_min.x + pad + pill_w, pills_y + stat},
    };
    layout.coins = {
        .min = {layout.distance.max.x + gap, pills_y},
        .max = {layout.distance.max.x + gap + pill_w, pills_y + stat},
    };

    static_cast<void>(square_row(kRow, row, scale, layout.buttons));
    for (usize i = 0; i < layout.buttons.size(); ++i) {
        layout.touches.at(i) = inflated(layout.buttons.at(i), tuning_.touch_slop * scale);
    }
    return layout;
}

void OverScreen::build(const ui::Screen& screen) noexcept {
    batch_.clear();
    buttons_.clear();
    layout_ = layout_on(screen);
    size_   = screen.size;

    const f32 t     = clock_.time;
    const f32 slide = kStyle.transition.slide * screen.scale;
    switch (clock_.screen) {
    case GameScreen::Over:
        draw(presence(t, 0.0f, 1e9f, {.slide = slide}), true);
        for (usize i = 0; i < layout_.touches.size(); ++i) {
            buttons_.add(static_cast<ui::ButtonId>(i), screen.normalized(layout_.touches.at(i)));
        }
        return;
    case GameScreen::Departure: // « Rejouer »
    case GameScreen::Title:     // « Menu »
        if (clock_.previous == GameScreen::Over && t < kStyle.transition.leave.duration) {
            draw(presence(t, -1.0f, 0.0f, {.slide = slide}), false);
        }
        return;
    default: return;
    }
}

void OverScreen::draw(const Presence& look, bool touchable) noexcept {
    if (look.alpha <= 0.0f) {
        return;
    }
    batch_.box({.min = {}, .max = size_}, ui::faded(veil(), look.alpha));
    centred_title(batch_, font_, kTitle, layout_.title + Vec2{0.0f, look.dy}, layout_.title_size,
                  look.alpha);
    const MenuStyle::Roll& roll    = kStyle.over.roll;
    const f32              bump_at = kStyle.transition.enter.duration + roll.delay + roll.duration;
    draw_missions(look.dy, look.alpha, clock_.time - bump_at);
    draw_card(look.dy, look.alpha);
    for (usize i = 0; i < kRow.size(); ++i) {
        const bool held = touchable && buttons_.held(static_cast<ui::ButtonId>(i));
        square_button(batch_, font_, moved(layout_.buttons.at(i), look.dy), kRow.at(i), held,
                      look.alpha, layout_.scale);
    }
}

void OverScreen::draw_card(f32 dy, f32 alpha) noexcept {
    const f32  scale = layout_.scale;
    const f32  cap   = font_.metrics().cap_height;
    const Rect card  = moved(layout_.card, dy);
    const f32  pad   = kStyle.panel.padding * scale;
    const f32  gap   = kUiStyle.gap * scale;
    const f32  label = kStyle.label.size * scale;
    batch_.box(card, ui::faded(panel(scale), alpha));

    f32 y = card.min.y + pad;
    centred_text(batch_, font_, kScore, {card.center().x, y + (label * 0.4f)},
                 ui::faded(text_style(label, kStyle.label.color), alpha));
    y += label + gap;

    // The score, then a pulse once it has rolled up (the HUD's bump).
    const MenuStyle::Roll& roll    = kStyle.over.roll;
    const UiStyle::Bump&   bump    = kUiStyle.score.multiplier.bump;
    const f32              bump_at = kStyle.transition.enter.duration + roll.delay + roll.duration;
    const f32              since   = clock_.time - bump_at;
    const bool pulsing = clock_.screen == GameScreen::Over && since > 0.0f && since < bump.duration;
    const f32  pulse =
        pulsing ? 1.0f + (bump.amount * std::sin(std::numbers::pi_v<f32> * since / bump.duration))
                : 1.0f;
    const f32 score    = kStyle.over.score.size * scale;
    const f32 baseline = y + (score * cap * 0.9f);
    centred_title(batch_, font_, score_.view(),
                  {card.center().x, baseline - (score * pulse * cap * 0.5f)}, score * pulse, alpha,
                  ui::Digits::Tabular, 0.0f);
    draw_record(dy, alpha, since);

    // The distance and the coins, a pill each.
    const f32  stat  = kStyle.over.stat.size * scale;
    const Rect left  = moved(layout_.distance, dy);
    const Rect right = moved(layout_.coins, dy);
    const f32  inner = kUiStyle.coins.padding * scale;
    batch_.box(left, ui::faded(pill(left, scale), alpha));
    const f32 fitted =
        std::min(stat, stat * (left.size().x - (2.0f * inner)) /
                           ui::measure(font_, final_distance_.view(), stat, ui::Digits::Tabular));
    centred_text(batch_, font_, distance_.view(), left.center(),
                 ui::faded(text_style(fitted, kUiStyle.text.color, ui::Digits::Tabular), alpha));

    batch_.box(right, ui::faded(pill(right, scale), alpha));
    const UiStyle::Coins& coins  = kUiStyle.coins;
    const f32             icon   = coins.icon.size * scale * tuning_.coin;
    const f32             text_w = ui::measure(font_, coins_.view(), stat, ui::Digits::Tabular);
    const f32             width  = icon + (coins.gap * scale) + text_w;
    const f32             left_x = right.center().x - (width * 0.5f);
    batch_.coin({left_x + (icon * 0.5f), right.center().y}, icon,
                ui::faded(coin_style(scale), alpha));
    centred_text(batch_, font_, coins_.view(),
                 {right.center().x + (width * 0.5f) - (text_w * 0.5f), right.center().y},
                 ui::faded(text_style(stat, kUiStyle.text.color, ui::Digits::Tabular), alpha));
}

void OverScreen::draw_record(f32 dy, f32 alpha, f32 since) noexcept {
    if (note_ == RecordNote::None) {
        return;
    }
    const MenuStyle::Record& record = kStyle.over.record;
    const f32                scale  = layout_.scale;
    const Rect               line   = moved(layout_.record, dy);
    const Vec2               center = line.center();
    const f32                width  = line.size().x;
    const std::string_view   text   = record_.view();

    if (note_ == RecordNote::Previous) {
        // Small, in the labels' pale blue, after the top bar's trophy; there
        // as the card arrives.
        const MenuStyle::RecordPrevious& previous = record.previous;
        const f32                        icon     = previous.icon * scale;
        const f32                        gap      = tuning_.record_gap * scale;
        const f32                        wanted   = previous.size * scale;
        const f32 size = fitted_size(font_, text, wanted, width - icon - gap, ui::Digits::Tabular);
        const f32 text_w = ui::measure(font_, text, size, ui::Digits::Tabular);
        const f32 left   = center.x - ((icon + gap + text_w) * 0.5f);
        batch_.icon(ui::Icon::Trophy, {left + (icon * 0.5f), center.y}, {icon, icon},
                    ui::faded(trophy_style(scale), alpha));
        centred_text(batch_, font_, text, {left + icon + gap + (text_w * 0.5f), center.y},
                     ui::faded(text_style(size, kStyle.label.color, ui::Digits::Tabular), alpha));
        return;
    }

    // The ribbon strikes as the score lands (with its pulse): from twice its
    // size, with a small bounce, like the countdown's digits. Leaving, it
    // has landed.
    const MenuStyle::RecordBadge& badge = record.badge;
    const f32 u = clock_.screen == GameScreen::Over ? since / badge.pop.duration : 1.0f;
    if (u < 0.0f) {
        return;
    }
    const f32  pop     = badge.pop.from + ((1.0f - badge.pop.from) * anim::ease(badge.pop.ease, u));
    const f32  padding = badge.padding * scale;
    const f32  wanted  = badge.size * scale;
    const f32  size    = fitted_size(font_, text, wanted, width - (2.0f * padding)) * pop;
    const Vec2 band{
        ui::measure(font_, text, size) + (2.0f * padding * pop),
        badge.height * scale * pop,
    };
    const f32 shown = alpha * saturate(u * 4.0f);
    batch_.rotated(radians(badge.tilt), center, [&] {
        batch_.icon(ui::Icon::Ribbon, center, band,
                    ui::faded(
                        ui::IconStyle{
                            .top     = ui::rgba(badge.top),
                            .bottom  = ui::rgba(badge.bottom),
                            .outline = outline(badge.outline, scale),
                        },
                        shown));
        centred_text(batch_, font_, text, center, ui::faded(text_style(size), shown));
    });
}

f32 OverScreen::missions_height(f32 scale) const noexcept {
    const OverMissions& missions = frame_.missions;
    if (missions.empty()) {
        return 0.0f;
    }
    const MenuStyle::MissionOver& over   = kStyle.missions.over;
    const usize                   lines  = missions.done_count + (missions.challenge > 0 ? 1 : 0);
    const bool                    ribbon = missions.series > 0 || missions.coins > 0;
    return (2.0f * kStyle.panel.padding * scale * tuning_.missions_padding) +
           (missions.done_count > 0 ? kStyle.label.size * scale * tuning_.missions_label : 0.0f) +
           (static_cast<f32>(lines) * over.line * scale * over.line_height) +
           (ribbon ? (over.ribbon.height + tuning_.ribbon_gap) * scale : 0.0f);
}

void OverScreen::draw_missions(f32 dy, f32 alpha, f32 since) noexcept {
    if (layout_.missions.size().y <= 0.0f) {
        return;
    }
    const MenuStyle::MissionOver& over     = kStyle.missions.over;
    const OverMissions&           missions = frame_.missions;
    const f32                     s        = layout_.missions_scale;
    const Rect                    card     = moved(layout_.missions, dy);
    const f32                     pad      = kStyle.panel.padding * s;
    const f32                     cx       = card.center().x;
    batch_.box(card, ui::faded(panel(s), alpha));

    f32       y      = card.min.y + (pad * tuning_.missions_padding);
    const f32 size   = over.line * s;
    const f32 line_h = size * over.line_height;
    const f32 star   = size * tuning_.missions_star;
    const f32 indent = tuning_.missions_indent * s;
    const f32 left   = card.min.x + pad + star + indent;
    const f32 room   = card.size().x - (2.0f * pad) - star - indent;
    if (missions.done_count > 0) {
        const f32 label = kStyle.label.size * s;
        centred_text(batch_, font_, missions.done_count > 1 ? over.more : over.one,
                     {cx, y + (label * 0.6f)},
                     ui::faded(text_style(label, kStyle.label.color), alpha));
        y += label * tuning_.missions_label;
    }
    for (usize i = 0; i < missions.done_count; ++i) {
        const std::string_view text = done_.at(i).view();
        mission_star(batch_, {card.min.x + pad + (star * 0.5f), y + (line_h * 0.5f)}, star, true,
                     alpha, s);
        static_cast<void>(
            left_text(batch_, font_, text, {left, y + (line_h * 0.5f)},
                      ui::faded(text_style(fitted_size(font_, text, size, room)), alpha)));
        y += line_h;
    }
    if (missions.challenge > 0) {
        const f32 icon = size * tuning_.missions_star;
        batch_.coin({card.min.x + pad + (icon * 0.5f), y + (line_h * 0.5f)}, icon,
                    ui::faded(coin_style(s), alpha));
        const f32 fitted = fitted_size(font_, challenge_.view(), size, room, ui::Digits::Tabular);
        static_cast<void>(left_text(
            batch_, font_, challenge_.view(), {left, y + (line_h * 0.5f)},
            ui::faded(text_style(fitted, kUiStyle.text.color, ui::Digits::Tabular), alpha)));
        y += line_h;
    }
    if (series_.view().empty()) {
        return;
    }
    // « Série terminée : ×N ! » on a green ribbon, striking a little after
    // the score lands, as the record's does. Leaving, it has landed.
    const MenuStyle::MissionRibbon& ribbon = over.ribbon;
    const MenuStyle::RecordBadge&   badge  = kStyle.over.record.badge;
    const f32                       u =
        clock_.screen == GameScreen::Over ? (since - ribbon.delay) / badge.pop.duration : 1.0f;
    if (u < 0.0f) {
        return;
    }
    const std::string_view text = series_.view();
    const f32 pop     = badge.pop.from + ((1.0f - badge.pop.from) * anim::ease(badge.pop.ease, u));
    const f32 padding = ribbon.padding * s;
    const f32 fitted =
        fitted_size(font_, text, ribbon.size * s, card.size().x - (2.0f * padding)) * pop;
    const Vec2 band{
        ui::measure(font_, text, fitted) + (2.0f * padding * pop),
        ribbon.height * s * pop,
    };
    const Vec2 center{cx, y + (tuning_.ribbon_gap * 0.5f * s) + (ribbon.height * s * 0.5f)};
    const f32  shown = alpha * saturate(u * 4.0f);
    batch_.rotated(radians(badge.tilt), center, [&] {
        batch_.icon(ui::Icon::Ribbon, center, band,
                    ui::faded(
                        ui::IconStyle{
                            .top     = ui::rgba(ribbon.top),
                            .bottom  = ui::rgba(ribbon.bottom),
                            .outline = outline(badge.outline, s),
                        },
                        shown));
        centred_text(batch_, font_, text, center, ui::faded(text_style(fitted), shown));
    });
}

} // namespace g2t::view
