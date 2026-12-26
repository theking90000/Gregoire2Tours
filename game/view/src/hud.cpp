#include <g2t/anim/ease.hpp>
#include <g2t/anim/smooth.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/ui/text.hpp>
#include <g2t/view/debug_overlay.hpp>
#include <g2t/view/hud.hpp>
#include <g2t/view/ui_bricks.hpp>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <memory>
#include <numbers>
#include <utility>

namespace g2t::view {
namespace {

constexpr const UiStyle& kStyle       = kUiStyle;
constexpr ui::ButtonId   kPauseButton = 0;
// The tap zones are either an offer (its power-up id) or display only.
constexpr ui::ButtonId     kDisplayOnly = world::kPowerUpCount;
constexpr std::string_view kTimes       = "×"; // in the font's atlas (U+00D7)
// The multiplier's beat under the x2 (C25 T7): « Touchez pour jouer »'s.
constexpr const MenuStyle::Pulse& kTimesBeat = kMenuStyle.tap_to_play.pulse;
// The record passed in flight (C37).
constexpr const MenuStyle::FlightRecord& kRecord    = kMenuStyle.celebration.flight.record;
constexpr const MenuStyle::Gold&         kGold      = kMenuStyle.celebration.gold;
constexpr u64                            kSparkSeed = 29; // the gallery's

[[nodiscard]] f32 blink(f32 left, const UiStyle::Blink& style) noexcept {
    if (left >= style.last) {
        return 1.0f;
    }
    const f32 wave = 0.5f + (0.5f * std::cos(kTau * left / style.period));
    return lerp(style.low, 1.0f, wave);
}

void gauge(ui::Batch& batch, const Rect& rect, UiStyle::Gradient colors, f32 share,
           f32 alpha) noexcept {
    const auto& style  = kStyle.power_ups;
    const Vec2  center = rect.center();
    const f32   size   = rect.size().x;
    const f32   scale  = size / style.size;
    // A round badge, its shadow under it; the badge a clock that empties
    // clockwise from noon as its time runs out (decision 20): the part
    // left in its power-up's colours, the part spent dark.
    batch.box(rect, ui::faded(
                        ui::BoxStyle{
                            .radius = size * 0.5f,
                            .shadow = shadow(style.face.shadow, scale),
                        },
                        alpha));
    batch.pie(center, size, share,
              ui::faded(
                  ui::PieStyle{
                      .top     = ui::rgba(colors.top),
                      .bottom  = ui::rgba(colors.bottom),
                      .spent   = ui::rgba(style.face.spent.color, style.face.spent.opacity),
                      .border  = outline(style.face.border, scale),
                      .outline = outline(style.face.outline, scale),
                  },
                  alpha));
}

// `value` written into `chars` after `prefix`; the length written.
template <usize N, typename T>
[[nodiscard]] usize format(std::array<char, N>& chars, std::string_view prefix, T value) noexcept {
    char* const start = std::ranges::copy(prefix, chars.data()).out;
    const auto  end   = std::to_chars(start, std::to_address(chars.end()), value).ptr;
    return static_cast<usize>(end - chars.data());
}

} // namespace

f32 Hud::Bump::scale(f32 amount) const noexcept {
    if (time.finished()) {
        return 1.0f;
    }
    return 1.0f + (amount * std::sin(std::numbers::pi_v<f32> * time.progress()));
}

Hud::Hud(ui::Font font, const HudTuning& tuning)
    : font_{std::move(font)}, tuning_{tuning},
      multiplier_bump_{
          .time =
              {
                  .duration = kStyle.score.multiplier.bump.duration,
                  .elapsed  = kStyle.score.multiplier.bump.duration,
              },
      },
      coin_bump_{
          .time = {.duration = kStyle.coins.bump.duration, .elapsed = kStyle.coins.bump.duration},
      } {
}

HudInput Hud::feed(const input::Event& event) noexcept {
    const ui::ButtonResult result = buttons_.feed(event);
    const ui::ButtonResult tap    = tap_zones_.feed(event);
    return {
        .claimed = result.claimed,
        .command =
            result.pressed == kPauseButton ? std::optional(sim::Command::Pause) : std::nullopt,
        .offer  = tap.pressed && *tap.pressed != kDisplayOnly
                      ? std::optional(static_cast<world::PowerUp>(*tap.pressed))
                      : std::nullopt,
        .on_hud = tap.claimed,
    };
}

void Hud::update(const HudFrame& frame, f32 dt) noexcept {
    // The record passed (C37): once a game, never without a record before
    // it; its time waits in the pause.
    cues_.clear();
    hint_time_ =
        frame_ && frame_->hint.move == frame.hint.move && frame.hint.move ? hint_time_ + dt : dt;
    if (!frame_ || frame_->game != frame.game) {
        record_since_.reset();
    }
    if (record_since_) {
        if (!frame.held) {
            *record_since_ += dt;
        }
    } else if (frame.record > 0 && frame.score > static_cast<f64>(frame.record)) {
        record_since_ = 0.0f;
        cues_.add(Cheer::Record);
    }
    if (frame_) {
        if (frame.coins > frame_->coins) {
            coin_bump_.kick();
        }
        if (frame.multiplier != frame_->multiplier) {
            multiplier_bump_.kick();
        }
    }
    // The score rolls up to the game's, and drops at once (a new game).
    shown_score_ = frame_ && frame.score >= shown_score_
                       ? anim::damp(shown_score_, frame.score, tuning_.score_half_life, dt)
                       : frame.score;
    if (frame.score - shown_score_ < 0.5) {
        shown_score_ = frame.score; // the last point, which damping never reaches
    }
    multiplier_bump_.time.update(dt);
    coin_bump_.time.update(dt);
    // The multiplier beats while the x2 acts, the beat fading in and out.
    const bool doubled = frame.power_ups.at(static_cast<usize>(world::PowerUp::Double)) > 0.0f;
    double_beat_  = anim::damp(double_beat_, doubled ? 1.0f : 0.0f, tuning_.double_half_life, dt);
    double_clock_ = double_beat_ > 1e-3f ? beat_clock(double_clock_, dt, kTimesBeat) : 0.0f;
    frame_        = frame;

    score_.size      = format(score_.chars, {}, static_cast<u64>(std::floor(shown_score_)));
    multiplier_.size = format(multiplier_.chars, kTimes, frame.multiplier);
    coins_.size      = format(coins_.chars, {}, frame.coins);
}

HudLayout Hud::layout_on(const ui::Screen& screen) const noexcept {
    const f32   scale  = screen.scale;
    const f32   margin = kStyle.margin * scale;
    const auto& score  = kStyle.score;
    const auto& coins  = kStyle.coins;

    const f32 score_content =
        ((score.star.size + score.star.gap + score.multiplier.gap) * scale) +
        ui::measure(font_, multiplier_.view(), score.multiplier.size * scale) +
        ui::measure(font_, score_.view(), score.size * scale * score_swell(),
                    digits_of(score.tabular_digits));
    const Vec2 score_size{
        std::max(score.min_width * scale, score_content + (2.0f * score.padding * scale)),
        score.height * scale,
    };
    const f32 coins_content =
        ((coins.icon.size + coins.gap) * scale) +
        ui::measure(font_, coins_.view(), coins.size * scale, ui::Digits::Tabular);
    const Vec2 coins_size{
        std::max(coins.min_width * scale, coins_content + (2.0f * coins.padding * scale)),
        coins.height * scale,
    };

    HudLayout layout{.scale = scale};
    layout.score       = ui::anchored(screen.safe, ui::Anchor::TopRight, score_size, margin);
    layout.coins       = ui::below(layout.score, coins_size, kStyle.gap * scale, ui::Align::End);
    layout.pause       = ui::anchored(screen.safe, ui::Anchor::TopLeft,
                                      Vec2{kStyle.pause.size, kStyle.pause.size} * scale, margin);
    layout.pause_touch = inflated(layout.pause, tuning_.touch_slop * scale);

    // The slots in a column under the button, the first a gap and a half
    // under it (as in the mock-up).
    const Vec2 slot  = Vec2{kStyle.power_ups.size, kStyle.power_ups.size} * scale;
    Rect       above = layout.pause;
    f32        gap   = kStyle.gap * 1.5f * scale;
    for (Rect& place : layout.power_ups) {
        place = ui::below(above, slot, gap, ui::Align::Center);
        above = place;
        gap   = kStyle.power_ups.gap * scale;
    }
    return layout;
}

void Hud::build(const ui::Screen& screen) noexcept {
    batch_.clear();
    sparks_.begin();
    buttons_.clear();
    tap_zones_.clear();
    if (!frame_) {
        return;
    }
    const HudFrame& frame = *frame_;
    // Hidden (under the title), or dropping in from above (C13 T4).
    alpha_ = saturate(frame.presence.alpha);
    if (alpha_ <= 0.0f) {
        return;
    }
    ui::Screen dropped = screen;
    dropped.safe.min.y += frame.presence.dy * screen.scale;
    dropped.safe.max.y += frame.presence.dy * screen.scale;
    layout_ = layout_on(dropped);
    draw_score(screen);
    draw_coins(screen);
    draw_record(screen);
    draw_pause_button(screen);
    tap_zones_.add(kDisplayOnly, screen.normalized(layout_.score));
    tap_zones_.add(kDisplayOnly, screen.normalized(layout_.coins));
    draw_power_ups(screen, frame);
    draw_carpet(frame);
    draw_offers(screen, frame.offers);
    if (frame.hint.move) {
        draw_hint(screen, frame.hint);
    }
    if (!frame.paused) {
        buttons_.add(kPauseButton, screen.normalized(layout_.pause_touch));
    }
}

namespace {

constexpr const auto& kHint = kStyle.tutorial;

// Draw the outside of the glove first so the fingers join without seams.
void gesture_hand(ui::Batch& batch, Vec2 tip, f32 unit, f32 alpha) noexcept {
    const auto ink = ui::rgba(kHint.ink);
    for (const f32 edge : {0.12f, 0.0f}) {
        const auto color = edge > 0 ? ink : ui::rgba(kHint.ivory);
        const auto part  = [&](Vec2 offset, Vec2 size) {
            const Vec2 span = (size + Vec2{edge, edge}) * unit;
            batch.box(
                centred(tip + offset * unit, span),
                ui::faded(ui::BoxStyle{.top = color, .bottom = color, .radius = span.x * 0.46f},
                          alpha));
        };
        part({0.21f, 0.62f}, {0.66f, 0.61f});
        part({0, 0.29f}, {0.23f, 0.79f});
        part({0.21f, 0.44f}, {0.22f, 0.31f});
        const Vec2 thumb = tip + Vec2{-0.13f, 0.62f} * unit;
        batch.rotated(-0.67f, thumb, [&] { part({-0.13f, 0.62f}, {0.22f, 0.49f}); });
    }
    const auto cuff = centred(tip + Vec2{0.20f, 0.93f} * unit, Vec2{0.52f, 0.15f} * unit);
    batch.box(cuff, ui::faded(ui::BoxStyle{.top     = ui::rgba(kStyle.pause.top),
                                           .bottom  = ui::rgba(kStyle.pause.bottom),
                                           .radius  = unit * 0.05f,
                                           .outline = {unit * 0.05f, ink}},
                              alpha));
}

// The two impacts are 240 ms apart, inside the actual double-tap window.
// The hand, badge and rings all follow these same two instants.
void double_tap_hint(ui::Batch& batch, Vec2 center, f32 scale, f32 time, f32 alpha) noexcept {
    constexpr std::array kTaps{0.32f, 0.56f};
    f32                  press = 0.0f;
    for (const f32 tap : kTaps) {
        const f32 age = time - tap;
        press += anim::ease(anim::Ease::SineInOut, (age + 0.11f) / 0.11f) -
                 anim::ease(anim::Ease::SineInOut, age / 0.12f);
    }
    const f32 size = kHint.arrow * scale * (0.94f - 0.11f * press);
    carpet_badge(batch, centred(center, {size, size}), 1.0f, alpha);
    for (const f32 tap : kTaps) {
        const f32 age = (time - tap) / 0.36f;
        if (age < 0 || age >= 1) {
            continue;
        }
        const f32  radius  = lerp(29.0f, 46.0f, anim::ease(anim::Ease::QuadOut, age)) * scale;
        const f32  opacity = alpha * (1.0f - anim::ease(anim::Ease::SineIn, age));
        const auto ring    = [&](f32 r, f32 width, u32 color) {
            batch.box(centred(center, {2 * r, 2 * r}),
                      {.radius = r, .border = {width * scale, ui::rgba(color, opacity)}});
        };
        ring(radius + scale, 4.5f, kHint.ink);
        ring(radius, 2.5f, kHint.sun);
    }
    const f32  show = anim::ease(anim::Ease::QuadOut, time / 0.19f) -
                      anim::ease(anim::Ease::SineInOut, (time - 0.71f) / 0.30f);
    const Vec2 tip  = center + lerp(Vec2{21, 21}, Vec2{10, 5}, press) * scale;
    gesture_hand(batch, tip, kHint.finger * (0.90f - 0.07f * press) * scale, alpha * show);
}

void swipe_hint(ui::Batch& batch, Vec2 center, f32 scale, f32 time, f32 alpha, sim::Command move,
                bool touch) noexcept {
    const bool horizontal = move == sim::Command::Left;
    const Vec2 direction =
        horizontal ? Vec2{-1, 0} : Vec2{0, move == sim::Command::Up ? -1.0f : 1.0f};
    const f32  angle = -direction.y * kPi * 0.5f;
    const f32  phase = time / kHint.period;
    const f32  sweep = anim::ease(anim::Ease::SineInOut, (phase - 0.10f) / 0.41f);
    const f32  reset = anim::ease(anim::Ease::SineInOut, (phase - 0.63f) / 0.37f);
    const Vec2 arrow = center + direction * ((sweep - reset - 0.5f) * kHint.travel * scale);
    const auto ink   = ui::rgba(kHint.ink);
    // Keep the bevel above the gold face even when the arrow points down.
    const auto layer = [&](f32 dy, u32 top, u32 bottom, f32 stroke) {
        const Vec2 at = arrow + Vec2{0, dy * scale};
        batch.rotated(angle, at, [&] {
            batch.icon(ui::Icon::Back, at, Vec2{kHint.arrow, kHint.arrow} * scale,
                       ui::faded(ui::IconStyle{.top     = ui::rgba(top),
                                               .bottom  = ui::rgba(bottom),
                                               .outline = {stroke * scale, ink}},
                                 alpha));
        });
    };
    layer(kHint.relief + 1, kStyle.coins.icon.groove, kStyle.coins.icon.groove, kHint.stroke);
    layer(0, kHint.ivory, kHint.sun, kHint.stroke);
    layer(1.7f, kHint.sun, kHint.amber, 0);

    // A short wake behind the tail, gone before the arrow glides back.
    const f32 trail = anim::ease(anim::Ease::QuadOut, (phase - 0.18f) / 0.16f) -
                      anim::ease(anim::Ease::SineInOut, (phase - 0.42f) / 0.17f);
    if (trail > 0) {
        const Vec2 across{-direction.y, direction.x};
        for (const f32 side : {-1.0f, 1.0f}) {
            const f32  length = (side < 0 ? 13.0f : 8.0f) * trail;
            const Vec2 at =
                arrow + (across * (side * 4) - direction * (32 + 0.5f * length)) * scale;
            batch.rotated(angle, at, [&] {
                batch.box(centred(at, Vec2{length, 3} * scale),
                          ui::faded(ui::BoxStyle{.top     = ui::rgba(kHint.ivory),
                                                 .bottom  = ui::rgba(kHint.sun),
                                                 .radius  = 1.5f * scale,
                                                 .outline = {1.5f * scale, ink}},
                                    alpha * trail));
            });
        }
    }
    if (touch) {
        const f32  show   = anim::ease(anim::Ease::SineOut, phase / 0.13f) -
                            anim::ease(anim::Ease::SineInOut, (phase - 0.54f) / 0.22f);
        const Vec2 offset = horizontal ? Vec2{7, 12} : Vec2{20, -8};
        const Vec2 tip    = center + (offset + direction * ((sweep - 0.5f) * kHint.finger)) * scale;
        gesture_hand(batch, tip, kHint.finger * 0.88f * scale, alpha * show);
    }
}

} // namespace

// The action and the matching control float together above the flight path.
void Hud::draw_hint(const ui::Screen& screen, const FlightHint& hint) noexcept {
    constexpr std::array<std::string_view, 4> kLabels{"Changez de voie", "Sautez", "Baissez-vous",
                                                      "Hoverboard"};
    constexpr std::array<std::string_view, 4> kKeys{"Flèche gauche", "Flèche du haut",
                                                    "Flèche du bas", "Double clic"};
    constexpr std::array<std::string_view, 4> kSwipes{"Glissez à gauche", "Glissez vers le haut",
                                                      "Glissez vers le bas", "Double tap"};
    usize                                     stage = 0;
    if (hint.move == sim::Command::Up) {
        stage = 1;
    } else if (hint.move == sim::Command::Down) {
        stage = 2;
    } else if (hint.move == sim::Command::Carpet) {
        stage = 3;
    }
    const auto  text    = kLabels.at(stage);
    const auto& look    = kStyle.tutorial;
    const auto  control = (hint.touch ? kSwipes : kKeys).at(stage);
    // Reserve room for the entire sweep, so the two lines stay fixed.
    const f32 icon = look.arrow + look.travel * 0.5f;
    const f32 width =
        icon + look.gap +
        std::max(ui::measure(font_, text, look.size), ui::measure(font_, control, look.input_size));
    const f32 scale = std::min(screen.scale, screen.safe.size().x / (width + 2.0f * kStyle.margin));
    const f32 enter = hint_time_ / look.enter;
    const f32 alpha = alpha_ * anim::ease(anim::Ease::QuadOut, enter);
    const f32 height = screen.size.x > screen.size.y ? look.landscape : look.portrait;
    const f32 y      = std::max(lerp(screen.safe.min.y, screen.safe.max.y, height),
                                layout_.coins.max.y + (look.leading + kStyle.gap) * scale);
    const Vec2 origin{screen.safe.center().x, y};
    const Vec2 label = origin + Vec2{(icon + look.gap) * 0.5f, 0} * scale;
    const auto line  = [&](std::string_view words, f32 size, f32 offset, u32 color, u32 bottom) {
        auto style          = text_style(size * scale, color);
        style.bottom        = ui::rgba(bottom);
        style.outline.color = ui::rgba(look.ink);
        style.shadow.color  = ui::rgba(look.ink, kStyle.text.shadow.opacity);
        centred_text(batch_, font_, words, label + Vec2{0, offset * scale},
                     ui::faded(style, alpha));
    };
    line(text, look.size, -look.leading * 0.44f, look.ivory, kStyle.coins.icon.star);
    line(control, look.input_size, look.leading * 0.57f, look.sun, look.amber);

    const Vec2 center = origin - Vec2{(width - icon) * 0.5f, 0} * scale;
    const f32  time   = std::fmod(hint_time_, look.period);
    const f32  zoom   = scale * lerp(0.82f, 1.0f, anim::ease(anim::Ease::BackOut, enter));
    if (hint.move == sim::Command::Carpet) {
        double_tap_hint(batch_, center, zoom, time, alpha);
    } else {
        swipe_hint(batch_, center, zoom, time, alpha, hint.move.value_or(sim::Command::Left),
                   hint.touch);
    }
}

Presence hud_presence(GameScreen screen, f32 time, std::optional<Seconds> takeoff, Seconds lift_off,
                      const HudTuning& tuning) noexcept {
    switch (screen) {
    case GameScreen::Title:
    case GameScreen::Ranking:
    case GameScreen::Account:
    case GameScreen::News:
    case GameScreen::Settings:
    case GameScreen::Credits:
    case GameScreen::Shop:
    case GameScreen::Missions: return {.alpha = 0.0f, .dy = 0.0f};
    case GameScreen::Over:
        // It leaves as the end's title and card arrive (the gallery's).
        return presence(time, -1.0f, 0.0f, {.side = -1.0f, .slide = tuning.drop});
    case GameScreen::Departure: {
        if (!takeoff) {
            return {}; // the game flies: the screens follow next frame
        }
        const MenuStyle::Timing& drop = kMenuStyle.transition.hud;
        const auto               u    = static_cast<f32>((*takeoff - lift_off) / drop.duration);
        if (u < 0.0f) {
            return {.alpha = 0.0f, .dy = 0.0f};
        }
        return {
            .alpha = saturate(u * 3.0f),
            .dy    = -(1.0f - anim::ease(drop.ease, u)) * tuning.drop,
        };
    }
    default: return {};
    }
}

void Hud::line(std::string_view text, f32 x, f32 center_y, const ui::TextStyle& style,
               bool end) noexcept {
    const f32 width    = end ? ui::measure(font_, text, style.size, style.digits) : 0.0f;
    const f32 baseline = center_y + (font_.metrics().cap_height * style.size * 0.5f);
    static_cast<void>(batch_.text(font_, text, {x - width, baseline}, ui::faded(style, alpha_)));
}

void Hud::draw_score(const ui::Screen& screen) noexcept {
    const f32   scale    = screen.scale;
    const auto& score    = kStyle.score;
    const Rect& rect     = layout_.score;
    const f32   pulse    = multiplier_bump_.scale(score.multiplier.bump.amount);
    const f32   padding  = score.padding * scale;
    const f32   center_y = rect.center().y;

    batch_.box(rect, ui::faded(pill(rect, scale), alpha_));
    const f32 star_size = score.star.size * scale;
    const f32 star_x    = rect.min.x + padding + (star_size * 0.5f);
    batch_.star({star_x, center_y}, star_size * pulse,
                ui::faded(
                    ui::StarStyle{
                        .top     = ui::rgba(score.star.top),
                        .bottom  = ui::rgba(score.star.bottom),
                        .inner   = score.star.inner,
                        .outline = outline(score.star.outline, scale),
                    },
                    alpha_));
    // « ×N »: its jump when it changes, times its beat under the x2 (C25
    // T7), about its own centre: it pushes neither the star nor the score.
    const f32 rest_size = score.multiplier.size * scale;
    const f32 size = rest_size * pulse * lerp(1.0f, beat(double_clock_, kTimesBeat), double_beat_);
    const f32 centre_x = star_x + (star_size * 0.5f) + (score.star.gap * scale) +
                         (ui::measure(font_, multiplier_.view(), rest_size) * 0.5f);
    line(multiplier_.view(), centre_x - (ui::measure(font_, multiplier_.view(), size) * 0.5f),
         center_y, text_style(size, score.multiplier.color, ui::Digits::Proportional), false);
    // The score, swelling and gold once the record is passed (C37); sparks
    // around it then.
    const u32 color = record_since_
                          ? mix_rgb(kStyle.text.color, kGold.text, *record_since_ / kGold.fade)
                          : kStyle.text.color;
    const ui::TextStyle digits =
        text_style(score.size * scale * score_swell(), color, digits_of(score.tabular_digits));
    line(score_.view(), rect.max.x - padding, center_y, digits, true);
    if (record_since_) {
        const f32 width = ui::measure(font_, score_.view(), digits.size, digits.digits);
        sparks_.draw(batch_, scale, kMenuStyle.celebration.sparks.chip, kSparkSeed,
                     {rect.max.x - padding - (width * 0.5f), center_y}, *record_since_, alpha_);
    }
}

f32 Hud::score_swell() const noexcept {
    return 1.0f + (record_since_ ? swell_of(kRecord.swell, *record_since_) : 0.0f);
}

// « Record ! » for a moment under the coins' pill (C37), landing from big.
void Hud::draw_record(const ui::Screen& screen) noexcept {
    if (!record_since_ || *record_since_ >= kRecord.show + kRecord.fade) {
        return;
    }
    const f32 since = *record_since_;
    const f32 scale = screen.scale;
    const f32 size  = kRecord.size * scale * pop_of(kRecord.pop, since);
    const f32 shown = 1.0f - (std::max(0.0f, since - kRecord.show) / kRecord.fade);
    const f32 y     = layout_.coins.max.y + (kStyle.gap * scale) +
                      (font_.metrics().cap_height * kRecord.size * scale * 0.5f);
    static_cast<void>(right_text(batch_, font_, kRecord.text, {layout_.score.max.x, y},
                                 ui::faded(text_style(size, kGold.text), alpha_ * shown)));
}

void Hud::draw_coins(const ui::Screen& screen) noexcept {
    const f32   scale   = screen.scale;
    const auto& coins   = kStyle.coins;
    const auto& icon    = coins.icon;
    const Rect& rect    = layout_.coins;
    const f32   pop     = coin_bump_.scale(coins.bump.amount);
    const f32   padding = coins.padding * scale;

    batch_.box(rect, ui::faded(pill(rect, scale), alpha_));
    const f32 icon_size = icon.size * scale;
    batch_.coin(
        {rect.min.x + padding + (icon.offset * scale) + (icon_size * 0.5f), rect.center().y},
        icon_size * pop, ui::faded(coin_style(scale), alpha_));
    line(coins_.view(), rect.max.x - padding, rect.center().y,
         text_style(coins.size * scale * pop, kStyle.text.color, ui::Digits::Tabular), true);
}

void Hud::draw_pause_button(const ui::Screen& screen) noexcept {
    const f32   scale  = screen.scale;
    const auto& button = kStyle.pause;
    const Rect& rect   = layout_.pause;
    // Held, the button sinks onto its shadow, by half its offset.
    const bool held = buttons_.held(kPauseButton);
    const Vec2 sink{0.0f, button_sink(held, 0.5f, scale)};
    const Rect face{.min = rect.min + sink, .max = rect.max + sink};
    batch_.box(face,
               ui::faded(view::button(pause_face(), button.radius * scale, held, scale), alpha_));

    const auto& bars = button.bars;
    const Vec2  bar{bars.width * scale, bars.height * scale};
    const f32   apart = (bars.gap * scale + bar.x) * 0.5f; // from the centre to a bar's
    for (const f32 side : {-1.0f, 1.0f}) {
        const Vec2 center = face.center() + Vec2{side * apart, 0.0f};
        batch_.box({.min = center - (bar * 0.5f), .max = center + (bar * 0.5f)},
                   ui::faded(
                       ui::BoxStyle{
                           .top     = ui::rgba(bars.color),
                           .bottom  = ui::rgba(bars.color),
                           .radius  = bars.radius * scale,
                           .outline = outline(bars.outline, scale),
                       },
                       alpha_));
    }
}

void Hud::draw_carpet(const HudFrame& frame) noexcept {
    if (frame.carpet_left <= 0.0f) {
        return;
    }
    const Rect& slot = layout_.power_ups.front();
    const f32   s    = layout_.scale;
    const Vec2  at{layout_.pause.max.x + 32 * s, slot.center().y};
    layout_.carpet = centred(at, slot.size());
    const f32 share =
        frame.carpet_duration > 0.0f ? saturate(frame.carpet_left / frame.carpet_duration) : 1.0f;
    carpet_badge(batch_, layout_.carpet, share,
                 alpha_ * blink(frame.carpet_left, kStyle.power_ups.blink));
    const auto timer     = text_line("{} s", static_cast<u32>(std::ceil(frame.carpet_left)));
    const Vec2 size      = Vec2{50, 26} * s;
    const auto tag       = ui::below(layout_.carpet, size, 3 * s, ui::Align::Center);
    layout_.carpet_label = tag;
    batch_.box(tag, ui::faded(pill(tag, s), alpha_));
    centred_text(batch_, font_, timer.view(), tag.center(),
                 ui::faded(text_style(17 * s, kStyle.text.color, ui::Digits::Tabular), alpha_));
}

void carpet_badge(ui::Batch& batch, const Rect& rect, f32 share, f32 alpha) noexcept {
    const auto& style = kStyle.power_ups;
    gauge(batch, rect, {kStyle.score.star.top, kStyle.score.star.bottom}, share, alpha);
    const Vec2 at = rect.center();
    const f32  s  = rect.size().x / style.size;
    // Tilt the rug, including its little gold tassels, as a single piece.
    const auto& gold   = kStyle.coins.icon;
    const auto  ink    = ui::rgba(kStyle.text.outline.color);
    const auto  thread = ui::rgba(gold.star);
    batch.rotated(radians(-23), at, [&] {
        for (const f32 end : {-13.0f, 13.0f}) {
            for (const f32 y : {-6.0f, 0.0f, 6.0f}) {
                batch.box(centred(at + Vec2{end, y} * s, Vec2{6, 2} * s),
                          ui::faded(ui::BoxStyle{.top     = thread,
                                                 .bottom  = thread,
                                                 .radius  = s,
                                                 .outline = {s, ink}},
                                    alpha));
            }
        }
        batch.box(centred(at, Vec2{24, 17} * s),
                  ui::faded(ui::BoxStyle{.top     = ui::rgba(style.kinds.magnet.bottom),
                                         .bottom  = ui::rgba(kStyle.tutorial.ink),
                                         .radius  = 2 * s,
                                         .border  = {1.5f * s, thread},
                                         .outline = {2 * s, ink}},
                            alpha));
    });
    batch.rotated(radians(22), at, [&] {
        batch.box(centred(at, Vec2{7, 7} * s),
                  ui::faded(ui::BoxStyle{.top = thread, .bottom = ui::rgba(gold.rim)}, alpha));
    });
}

void Hud::draw_offers(const ui::Screen& screen, const FlightOffers& offers) noexcept {
    if (offers.left <= 0.0f) {
        return;
    }
    const f32  s    = screen.scale;
    const Vec2 size = Vec2{68, 70} * s;
    const Vec2 row{size.x * 2 + kStyle.gap * s, size.y};
    const Rect area  = ui::anchored(screen.safe, ui::Anchor::BottomRight, row, kStyle.margin * s);
    const f32  pulse = alpha_ * blink(offers.left, {.last = 2, .period = 0.5f, .low = 0.55f});
    for (usize i = 0; i < offers.slots.size(); ++i) {
        const FlightOffer& offer = offers.slots.at(i);
        if (offer.price == 0) {
            continue;
        }
        const Rect rect = ui::anchored(area, i == 0 ? ui::Anchor::Left : ui::Anchor::Right, size);
        layout_.offers.at(i) = rect;
        const auto id        = static_cast<ui::ButtonId>(offer.power_up);
        tap_zones_.add(offer.enabled ? id : kDisplayOnly, screen.normalized(rect));
        const bool  held     = offer.enabled && tap_zones_.held(id);
        const Rect  face     = moved(rect, button_sink(held, kMenuStyle.button.held.sink, s));
        const auto& kinds    = kStyle.power_ups.kinds;
        const bool  twice    = offer.power_up == world::PowerUp::Double;
        const auto& gradient = twice ? kinds.times_two : kinds.afterburner;
        const auto  colors = offer.enabled
                                 ? MenuStyle::Face{gradient.top, gradient.bottom, kStyle.text.color}
                                 : kMenuStyle.settings.track.off;
        batch_.box(face,
                   ui::faded(button(menu_face(colors), kStyle.pause.radius * s, held, s), pulse));

        const f32  alpha = pulse * (offer.enabled ? 1.0f : 0.55f);
        const Vec2 symbol{face.center().x, face.min.y + 23 * s};
        if (twice) {
            centred_text(batch_, font_, "×2", symbol, ui::faded(text_style(29 * s), alpha));
        } else {
            const auto          ink = ui::rgba(kStyle.text.color);
            const ui::IconStyle flame{
                .top = ink, .bottom = ink, .outline = {2 * s, ui::rgba(kStyle.text.outline.color)}};
            batch_.icon(ui::Icon::Flame, symbol, Vec2{30, 30} * s, ui::faded(flame, alpha));
        }

        ShortText<12> price;
        price.size       = format(price.chars, {}, offer.price);
        const auto label = text_style(17 * s, kStyle.text.color, ui::Digits::Tabular);
        const f32  width = ui::measure(font_, price.view(), label.size, ui::Digits::Tabular);
        const f32  left  = symbol.x - (width + 21 * s) * 0.5f;
        const f32  y     = face.min.y + 53 * s;
        batch_.coin({left + 8.5f * s, y}, 17 * s, ui::faded(coin_style(s), alpha));
        left_text(batch_, font_, price.view(), {left + 21 * s, y}, ui::faded(label, alpha));
    }
}

void Hud::draw_power_ups(const ui::Screen& screen, const HudFrame& frame) noexcept {
    usize slot = 0;
    for (usize kind = 0; kind < world::kPowerUpCount && slot < layout_.power_ups.size(); ++kind) {
        if (frame.power_ups.at(kind) > 0.0f) {
            tap_zones_.add(kDisplayOnly, screen.normalized(layout_.power_ups.at(slot)));
            draw_power_up(static_cast<world::PowerUp>(kind), layout_.power_ups.at(slot),
                          frame.power_ups.at(kind), frame.durations.at(kind));
            ++slot;
        }
    }
}

void Hud::draw_power_up(world::PowerUp power_up, const Rect& rect, f32 left, f32 full) noexcept {
    const auto& style = kStyle.power_ups;
    const f32   alpha = alpha_ * blink(left, style.blink);
    power_up_badge(batch_, font_, power_up, rect, full > 0.0f ? saturate(left / full) : 0.0f,
                   alpha);
}

void power_up_badge(ui::Batch& batch, const ui::Font& font, world::PowerUp power_up,
                    const Rect& rect, f32 share, f32 alpha) noexcept {
    const auto&                                               style = kStyle.power_ups;
    const f32                                                 scale = rect.size().x / style.size;
    const std::array<UiStyle::Gradient, world::kPowerUpCount> kinds{
        style.kinds.afterburner, style.kinds.magnet, style.kinds.times_two,
        style.kinds.super_jump,  style.kinds.shield,
    };
    const UiStyle::Gradient& colors = kinds.at(static_cast<usize>(power_up));
    const Vec2               center = rect.center();

    gauge(batch, rect, colors, share, alpha);
    const auto&         symbol    = style.symbol;
    const f32           icon_size = symbol.size * scale;
    const ui::IconStyle icon{
        .top     = ui::rgba(symbol.color),
        .bottom  = ui::rgba(symbol.color),
        .outline = outline(symbol.outline, scale),
    };
    const auto text = [&](std::string_view letters, f32 em) {
        centred_text(batch, font, letters, center,
                     ui::faded(
                         ui::TextStyle{
                             .size  = em,
                             .color = ui::rgba(symbol.color),
                             .outline =
                                 {
                                     .width = symbol.outline.width * scale / em,
                                     .color = ui::rgba(symbol.outline.color),
                                 },
                         },
                         alpha));
    };
    switch (power_up) {
    case world::PowerUp::Afterburner:
        batch.icon(ui::Icon::Flame, center, {icon_size, icon_size}, ui::faded(icon, alpha));
        break;
    case world::PowerUp::Magnet:
        batch.icon(ui::Icon::Magnet, center, {icon_size * 1.15f, icon_size * 1.15f},
                   ui::faded(icon, alpha));
        break;
    case world::PowerUp::Double: text("×2", icon_size * 0.95f); break;
    case world::PowerUp::SuperJump:
        batch.rotated(kPi * 0.5f, center, [&] {
            batch.icon(ui::Icon::Back, center, {icon_size, icon_size}, ui::faded(icon, alpha));
        });
        break;
    case world::PowerUp::Shield:
        batch.star(center, icon_size * 1.1f,
                   ui::faded(
                       ui::StarStyle{
                           .top     = ui::rgba(symbol.color),
                           .bottom  = ui::rgba(symbol.color),
                           .outline = outline(symbol.outline, scale),
                       },
                       alpha));
        break;
    }
}

} // namespace g2t::view
