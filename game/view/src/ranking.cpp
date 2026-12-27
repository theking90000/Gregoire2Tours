#include <g2t/view/account_screen.hpp>
#include <g2t/view/mission_bricks.hpp>

#include <algorithm>
#include <array>
#include <span>

namespace g2t::view {
namespace {
constexpr u32  kMint   = 0x68FFCF;
constexpr u32  kGold   = kMenuStyle.heading.color;
constexpr u32  kWhite  = kUiStyle.text.color;
constexpr auto kDigits = ui::Digits::Tabular;

constexpr std::array<MenuStyle::Face, 3> kMedals{{
    {0xFFF589, 0xFFA11B, 0xFFF6BF},
    {0xF5FDFF, 0x7FA3D9, 0xE2F3FF},
    {0xFFBD82, 0xD85E28, 0xFFDFB1},
}};

// Columns and vertical bands are fractions of the safe content rectangle.
[[nodiscard]] Rect part(Rect area, f32 left, f32 top, f32 right, f32 bottom) noexcept {
    return {area.min + area.size() * Vec2{left, top}, area.min + area.size() * Vec2{right, bottom}};
}

[[nodiscard]] TextLine grouped(u64 value) noexcept {
    const auto digits = text_line("{}", value);
    TextLine   out;
    for (usize i = 0; i < digits.size; ++i) {
        if (i != 0 && (digits.size - i) % 3 == 0) {
            out.chars.at(out.size++) = ' ';
        }
        out.chars.at(out.size++) = digits.chars.at(i);
    }
    return out;
}

// A drawing context for one frame. Only the two bottom controls are interactive.
struct Board {
    // NOLINTBEGIN(cppcoreguidelines-avoid-const-or-ref-data-members)
    ui::Batch&      batch;
    const ui::Font& font;
    // NOLINTEND(cppcoreguidelines-avoid-const-or-ref-data-members)
    f32 scale;

    void label(std::string_view text, Rect box, f32 size, u32 color,
               ui::Digits digits = ui::Digits::Proportional) const {
        const f32 wanted = std::min(size * scale, box.size().y * 0.78f);
        const f32 fit    = fitted_size(font, text, wanted, box.size().x * 0.94f, digits);
        centred_text(batch, font, text, box.center(), text_style(fit, color, digits));
    }

    void heading(Rect heading, bool split) const {
        const auto size =
            fitted_size(font, "Classement", std::min(56 * scale, heading.size().y * 0.75f),
                        heading.size().x * (split ? 0.73f : 0.9f));
        if (split) {
            const f32 icon = std::min(heading.size().x * 0.105f, heading.size().y * 0.65f);
            batch.icon(ui::Icon::Trophy, part(heading, 0, 0.12f, 0.12f, 1).center(), {icon, icon},
                       trophy_style(icon / 32));
            mission_star(batch, part(heading, 0.88f, 0, 1, 0.84f).center(), icon * 0.83f, true, 1,
                         scale);
        }
        centred_title(batch, font, "Classement", heading.center(), size, 1);
    }

    void trophy(Rect box) const {
        const f32  side   = std::min(box.size().x * 0.49f, box.size().y * 0.9f);
        const auto center = box.center();
        batch.icon(ui::Icon::Trophy, center, {side, side}, trophy_style(side / 40));
        for (const f32 sign : {-1.0f, 1.0f}) {
            mission_star(batch, center + Vec2{sign * 0.71f, 0.07f} * side, side * 0.32f, true, 1,
                         side / 90);
            mission_star(batch, center + Vec2{sign * 0.54f, -0.37f} * side, side * 0.18f, true, 1,
                         side / 140);
        }
    }

    void empty(Rect area, std::string_view status) const {
        batch.box(area, panel(scale));
        trophy(part(area, 0, 0.06f, 1, 0.64f));
        const Rect  strip  = part(area, 0.03f, 0.63f, 0.97f, 0.8f);
        const auto& ribbon = kMenuStyle.logo.ribbon;
        batch.icon(ui::Icon::Ribbon, strip.center(), strip.size(),
                   {.top     = ui::rgba(ribbon.top),
                    .bottom  = ui::rgba(ribbon.bottom),
                    .outline = outline(ribbon.outline, scale)});
        label(status.empty() ? "À vous de jouer !" : status, part(strip, 0.11f, 0, 0.89f, 1), 28,
              kWhite);
        if (status.empty()) {
            label("Aucun score pour le moment.", part(area, 0.02f, 0.82f, 0.98f, 0.95f), 19,
                  kMenuStyle.label.color);
        }
    }

    void badge(Vec2 center, f32 size, u64 rank) const {
        const auto face   = rank <= 3 ? kMedals.at(static_cast<usize>(rank - 1))
                                      : MenuStyle::Face{0x2D497E, 0x1C2752, 0x587CBB};
        const Rect circle = centred(center, {size, size});
        batch.box(circle, {.top     = ui::rgba(face.top),
                           .bottom  = ui::rgba(face.bottom),
                           .radius  = size / 2,
                           .border  = {size * 0.06f, ui::rgba(face.border)},
                           .outline = {size * 0.05f, ui::rgba(kMenuStyle.title.outline.color)}});
        label(text_line("{}", rank).view(), part(circle, 0.1f, 0.07f, 0.9f, 0.93f), 52, kWhite);
    }

    // Medal colours belong to the rank. Turquoise always marks the local player.
    void podium(Rect area, std::span<const RankedScore> top, u64 mine) const {
        const f32 step = 1.0f / static_cast<f32>(top.size());
        for (usize i = 0; i < top.size(); ++i) {
            const auto& entry  = top[i];
            const auto& face   = kMedals.at(i);
            const auto  points = grouped(entry.score);
            // A full podium reads silver, gold, bronze. Fewer finishers stay in rank order.
            constexpr std::array<usize, 3> kOrder{1, 0, 2};
            const usize                    column = top.size() == 3 ? kOrder.at(i) : i;
            const f32                      left   = static_cast<f32>(column) * step;
            constexpr std::array           kTop{0.20f, 0.32f, 0.40f};
            const f32                      y = kTop.at(i);
            const Rect card = part(area, left + 0.009f, y, left + step - 0.009f, 1);
            const bool self = entry.rank == mine;
            const f32  rim  = 3 * scale;
            batch.box(card, {.top     = ui::rgba(face.top),
                             .bottom  = ui::rgba(face.bottom),
                             .radius  = 14 * scale,
                             .border  = {rim, ui::rgba(self ? kMint : face.border)},
                             .outline = outline(kUiStyle.pause.outline, scale),
                             .shadow  = shadow(kUiStyle.pause.shadow, scale)});
            const auto plate = part(card, 0.032f, 0.39f, 0.968f, 0.95f);
            batch.box(
                plate,
                {.top = ui::rgba(0x304884), .bottom = ui::rgba(0x17224F), .radius = 10 * scale});
            const f32 size = std::min(card.size().x * 0.49f, card.size().y * 0.43f);
            badge({card.center().x, card.min.y + card.size().y * 0.12f}, size, entry.rank);
            const f32 text = top.size() == 1 ? 32.0f : 23.0f;
            label(entry.label(), part(plate, 0, 0.03f, 1, 0.47f), text, self ? kMint : kWhite);
            label(points.view(), part(plate, 0, 0.49f, 1, 0.94f), text + 1, face.top, kDigits);
        }
    }

    void row(Rect box, const RankedScore& entry, bool self) const {
        const bool medal = entry.rank <= 3;
        const u32  accent =
            medal ? kMedals.at(static_cast<usize>(entry.rank - 1)).top : kMenuStyle.label.color;
        const u32 blue = entry.rank % 2 == 0 ? 0x375795 : 0x284477;
        batch.box(box, {.top    = ui::rgba(self ? 0x137E87 : blue),
                        .bottom = ui::rgba(self ? 0x105462 : 0x1B2C5D),
                        .radius = box.size().y * 0.25f,
                        .border = {scale * (medal || self ? 2.5f : 1),
                                   ui::rgba(self ? kMint : accent, medal || self ? 1 : 0.22f)}});
        const f32  diameter = std::min(box.size().y * 0.76f, box.size().x * 0.125f);
        const f32  margin   = box.size().x * 0.035f;
        const auto center   = Vec2{box.min.x + margin + diameter / 2, box.center().y};
        badge(center, diameter, entry.rank);
        const auto points = grouped(entry.score);
        const f32  start  = center.x + diameter / 2 + margin;
        const f32  end    = box.max.x - margin;
        const f32  room   = end - start;
        const f32  size   = std::min((medal ? 23.0f : 20.0f) * scale, box.size().y * 0.58f);
        const bool stack  = ui::measure(font, entry.label(), size) +
                                ui::measure(font, points.view(), size, kDigits) >
                            room * 1.25f;
        const f32  shift  = stack ? box.size().y * 0.22f : 0;
        const f32  wanted = stack ? std::min(size, box.size().y * 0.37f) : size;
        const f32  score =
            fitted_size(font, points.view(), wanted, stack ? room : room * 0.47f, kDigits);
        const f32 used = right_text(batch, font, points.view(), {end, center.y + shift},
                                    text_style(score, self ? kMint : accent, kDigits));
        const f32 name =
            fitted_size(font, entry.label(), wanted, stack ? room : room - used - margin);
        left_text(batch, font, entry.label(), {start, center.y - shift},
                  text_style(name, self ? kMint : kWhite));
    }

    void scores(Rect area, std::span<const RankedScore> players, u64 mine) const {
        const f32 step  = std::min(area.size().y / static_cast<f32>(players.size()), 70 * scale);
        const f32 start = area.center().y - step * static_cast<f32>(players.size()) * 0.5f;
        for (usize i = 0; i < players.size(); ++i) {
            const auto& entry = players[i];
            const f32   y     = start + (static_cast<f32>(i) + 0.5f) * step;
            row(centred({area.center().x, y}, {area.size().x, step * 0.9f}), entry,
                entry.rank == mine);
        }
    }

    void winners(Rect area, std::span<const RankedScore> top, u64 mine) const {
        const f32  width   = area.size().x / static_cast<f32>(top.size()) * 0.80f;
        const bool compact = std::ranges::any_of(top, [&](const RankedScore& player) {
            return ui::measure(font, player.label(), 14 * scale) > width ||
                   ui::measure(font, grouped(player.score).view(), 14 * scale, kDigits) > width;
        });
        if (compact) {
            scores(area, top, mine);
        } else {
            podium(area, top, mine);
        }
    }

    // Up to six finishers fit together. Keep the extra rows next to the podium
    // and spend the remaining space on the cup, even when only one row is needed.
    void short_list(Rect area, std::span<const RankedScore> players, u64 mine,
                    bool portrait) const {
        if (players.size() > 3) {
            const auto rest = players.subspan(3);
            const f32 step = std::min(area.size().y / static_cast<f32>(players.size()), 70 * scale);
            const f32 cut  = area.max.y - step * static_cast<f32>(rest.size());
            scores({{area.min.x, cut}, area.max}, rest, mine);
            area.max.y = cut - 8 * scale;
            players    = players.first(3);
        }
        if (portrait) {
            trophy(part(area, 0, 0, 1, 0.42f));
            area = part(area, 0, 0.41f, 1, 0.97f);
        }
        winners(area, players, mine);
    }

    void personal(Rect area, const AccountFrame& frame, std::string_view status) const {
        const auto* me =
            frame.ranking && !frame.ranking->me.name.empty() ? &frame.ranking->me : nullptr;
        const bool linked = me != nullptr || !frame.name.empty();
        auto       style  = panel(scale);
        if (linked) {
            style.border = {2 * scale, ui::rgba(kMint)};
        }
        batch.box(area, style);
        if (frame.ranking && !frame.ranking->top.empty() && !status.empty()) {
            label(status, part(area, 0, 0.65f, 1, 0.96f), 15, kGold);
            area = part(area, 0, 0, 1, 0.68f);
        }
        const Rect upper = part(area, 0.02f, 0.06f, 0.98f, 0.49f);
        const Rect lower = part(area, 0.02f, 0.49f, 0.98f, 0.92f);
        if (!linked) {
            if (frame.guest_score != 0) {
                const auto points = grouped(frame.guest_score);
                label(text_line("Créez un compte pour envoyer {} pts", points.view()).view(), upper,
                      18, kWhite);
            } else {
                label("Créez ou liez un compte pour participer", upper, 18, kWhite);
            }
            label("Réglages · Compte", lower, 18, kGold);
            return;
        }
        const auto& fallback = frame.username.empty() ? frame.name : frame.username;
        const auto  name     = me != nullptr ? me->label() : std::string_view(fallback);
        label(text_line("Vous · {}", name).view(), upper, 21, kMint);
        if (me != nullptr && me->rank != 0) {
            label(text_line("Rang {} · {} points", me->rank, grouped(me->score).view()).view(),
                  lower, 20, kWhite, kDigits);
        } else if (me != nullptr && status.empty()) {
            label("Terminez un vol pour entrer.", lower, 18, kWhite);
        }
    }
};
} // namespace

void AccountScreen::build_ranking(ui::Batch& batch, const ui::Screen& screen,
                                  const AccountFrame& frame) noexcept {
    const auto  room    = screen.safe.size();
    const bool  wide    = room.x > room.y * 1.15f;
    const Vec2  minimum = wide ? Vec2{760, 340} : Vec2{370, 655};
    const Vec2  maximum = wide ? Vec2{980, 490} : Vec2{480, 810};
    const f32   s       = std::min({screen.scale, room.x / minimum.x, room.y / minimum.y});
    const Vec2  extent{std::min(room.x - 28 * s, maximum.x * s),
                       std::min(room.y - 36 * s, maximum.y * s)};
    const Rect  area = centred(screen.safe.center(), extent);
    const Rect  main = wide ? part(area, 0, 0, 0.49f, 1) : area;
    const Rect  side = part(area, 0.51f, 0, 1, 1);
    const Board board{batch, font_, s};
    batch.box({.max = screen.size}, veil());
    const auto players     = frame.ranking ? std::span<const RankedScore>(frame.ranking->top)
                                           : std::span<const RankedScore>{};
    const bool split       = players.size() > 6;
    const auto mine        = frame.ranking ? frame.ranking->me.rank : 0;
    const f32  title       = wide ? 0.17f : 0.09f;
    const f32  wide_footer = players.empty() ? 0.42f : 0.62f;
    const f32  footer      = wide ? wide_footer : 0.79f;
    const f32  buttons     = wide ? 0.845f : 0.92f;
    const auto heading     = part(main, 0, 0, 1, wide && players.empty() ? 0.39f : title);
    board.heading(heading, split);
    const Rect body   = part(main, 0, title + 0.02f, 1, footer - 0.02f);
    const auto status = frame.ranking_status.empty() ? frame.score_status : frame.ranking_status;
    if (players.empty()) {
        board.empty(wide ? side : body, status);
    } else if (split) {
        board.winners(wide ? body : part(body, 0, 0, 1, 0.36f), players.first(3), mine);
        board.scores(wide ? side : part(body, 0, 0.38f, 1, 1), players.subspan(3), mine);
    } else {
        if (wide) {
            board.trophy(body);
        }
        board.short_list(wide ? side : body, players, mine, !wide);
    }
    board.personal(part(main, 0, footer, 1, buttons - 0.025f), frame, status);
    const auto control = [&](AccountAction action, std::string_view text, Rect rect,
                             MenuStyle::Face color) {
        const auto id = static_cast<ui::ButtonId>(action);
        buttons_.add(id, screen.normalized(rect));
        const bool held = buttons_.held(id);
        const Rect face = moved(rect, button_sink(held, kMenuStyle.button.held.sink, s));
        batch.box(face, button(menu_face(color), face.size().y * 0.3f, held, s));
        board.label(text, face, 24, kWhite);
    };
    control(AccountAction::Back, "Retour", part(main, 0, buttons, 0.39f, 1),
            kMenuStyle.button.colors.blue);
    control(AccountAction::Ranking, "Actualiser", part(main, 0.43f, buttons, 1, 1),
            kMenuStyle.button.colors.green);
}
} // namespace g2t::view
