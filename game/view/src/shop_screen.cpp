#include <g2t/core/math/scalar.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/ui/text.hpp>
#include <g2t/view/debug_overlay.hpp>
#include <g2t/view/hud.hpp>
#include <g2t/view/mission_bricks.hpp>
#include <g2t/view/shop_screen.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace g2t::view {
namespace {

constexpr const MenuStyle&       kStyle = kMenuStyle;
constexpr const MenuStyle::Shop& kShop  = kMenuStyle.shop;

constexpr ui::ButtonId kBack = 0;
constexpr ui::ButtonId kBuy  = 1;
constexpr ui::ButtonId kNo   = 2;
constexpr ui::ButtonId kYes  = 3;
// The carousel's arrows (C33 T5).
constexpr ui::ButtonId kPrevious   = 4;
constexpr ui::ButtonId kNext       = 5;
constexpr ui::ButtonId kCraftTab   = 6;
constexpr ui::ButtonId kBonusTab   = 7;
constexpr ui::ButtonId kFirstBonus = 8;
constexpr ui::ButtonId kCarpet     = kFirstBonus + world::kPowerUpCount;
constexpr std::array<std::string_view, world::kPowerUpCount + 1> kNames{
    "Postcombustion", "Aimant", "Score ×2", "Super-saut", "Bouclier", "Hoverboard"};
constexpr std::array<std::string_view, kNames.size()> kDescriptions{
    "Survolez les obstacles à pleine vitesse.", "Attirez les pièces des trois couloirs.",
    "Doublez les points gagnés en vol.",        "Sautez plus haut pour atteindre les toits.",
    "Absorbez un seul choc avant la fin.",      "Évitez un accident pendant 15 s."};

[[nodiscard]] TextLine duration_text(const ShopBonus& bonus) noexcept {
    if (bonus.price == 0) {
        return text_line("{} s", bonus.seconds);
    }
    return text_line("{} s  à  {} s   (+{} s)", bonus.seconds, bonus.next_seconds,
                     bonus.next_seconds - bonus.seconds);
}

// The other crafts' arrows and dots: dimmed, past the ends.
constexpr f32 kArrowOff = 0.35f;

constexpr SquareButton kBackButton{
    .face  = kStyle.button.colors.blue,
    .icon  = ui::Icon::Back,
    .label = "Retour",
};

// The wide buttons' gap between the coin and the number; the missing
// coins' and a card's price's.
constexpr f32 kCoinGap    = 8.0f;
constexpr f32 kPriceGap   = 5.0f;
constexpr f32 kMissingGap = 6.0f;

// What an event did: the shop's or not, and what for.
[[nodiscard]] ShopInput taken(bool claimed = true) noexcept {
    ShopInput input;
    input.claimed = claimed;
    return input;
}
[[nodiscard]] ShopInput leaving() noexcept {
    ShopInput input = taken();
    input.intent    = FlowIntent::Back;
    return input;
}
[[nodiscard]] ShopInput bought(usize card) noexcept {
    ShopInput input = taken();
    input.buy       = card;
    return input;
}

[[nodiscard]] u32 tier_color(ShopTier tier) noexcept {
    switch (tier) {
    case ShopTier::Free: return kShop.tiers.free;
    case ShopTier::Common: return kShop.tiers.common;
    case ShopTier::Fine: return kShop.tiers.fine;
    case ShopTier::Rare: return kShop.tiers.rare;
    }
    return kShop.tiers.free;
}

void place_craft_title(ShopLayout& layout, const ui::Font& font, const ShopFrame& frame,
                       Rect column) noexcept {
    if (frame.crafts.size() <= 1 || frame.craft >= frame.crafts.size()) {
        return;
    }
    const MenuStyle::Crafts& look   = kShop.crafts;
    const f32                s      = layout.scale;
    const f32                top    = layout.room.min.y;
    const bool               single = frame.cards.size() == 1;
    const ShopCraft&         shown  = frame.crafts[frame.craft];
    const MenuStyle::Chip&   chip   = look.chip;
    // Its price beside its name while it is not bought: a padlock, our
    // coin, the number.
    const TextLine price        = text_line("{}", shown.price);
    const bool     chip_visible = !shown.owned && !single;
    const f32      chip_h       = chip.height * s;
    const f32      chip_w =
        !chip_visible ? 0.0f
                      : (chip.padding * s * 2.0f) + (chip_h * 0.55f) + (2.0f * chip.gap * s) +
                            (chip.size * s * 1.05f) +
                            ui::measure(font, price.view(), chip.size * s, ui::Digits::Tabular);
    const f32  beside      = chip_visible ? chip_w + (look.gap * s * 1.5f) : 0.0f;
    const bool in_column   = single && layout.wide;
    const Rect title       = in_column ? column : layout.room;
    const f32  title_x     = title.center().x;
    const f32  title_width = title.size().x;
    layout.craft_size      = fitted_size(font, shown.name, look.name * s, title_width - beside);
    const f32 name_h       = layout.craft_size * font.metrics().cap_height;
    const f32 title_y      = in_column ? column.center().y : top + (name_h * 0.5f);
    layout.craft           = {title_x - (beside * 0.5f), title_y};
    if (chip_visible) {
        const f32 group  = ui::measure(font, shown.name, layout.craft_size) + beside;
        const f32 chip_x = title_x + (group * 0.5f) - chip_w;
        layout.chip      = {
            .min = {chip_x, layout.craft.y - (chip_h * 0.5f)},
            .max = {chip_x + chip_w, layout.craft.y + (chip_h * 0.5f)},
        };
    }
    const f32 dot        = look.dot.size * s;
    const f32 below_name = in_column ? title_y + (name_h * 0.5f) : top + std::max(name_h, chip_h);
    layout.dots          = {title_x, below_name + (look.gap * s) + (dot * 0.5f)};
    if (!in_column) {
        layout.room.min.y = layout.dots.y + (dot * 0.5f) + (look.gap * s);
    }
}

} // namespace

ShopScreen::ShopScreen(ui::Font font, const ShopTuning& tuning)
    : font_{std::move(font)}, tuning_{tuning} {
}

f32 ShopScreen::last_card() const noexcept {
    return frame_.cards.empty() ? 0.0f : static_cast<f32>(frame_.cards.size() - 1);
}

bool ShopScreen::locked() const noexcept {
    return frame_.craft < frame_.crafts.size() && !frame_.crafts[frame_.craft].owned;
}

u64 ShopScreen::price_of(const ShopCard& card) const noexcept {
    return locked() ? frame_.crafts[frame_.craft].price : card.price;
}

ShopInput ShopScreen::choose_craft(usize craft) const noexcept {
    ShopInput input = taken();
    if (craft < frame_.crafts.size() && craft != frame_.craft) {
        input.craft = craft;
    }
    return input;
}

ShopInput ShopScreen::look_at(usize card) noexcept {
    if (card >= frame_.cards.size()) {
        return taken();
    }
    looked_         = card;
    target_         = static_cast<f32>(card);
    ShopInput input = taken();
    if (frame_.cards[card].owned) {
        input.wear = card; // worn at once (decision 9)
    }
    return input;
}

void ShopScreen::change_tab(bool bonuses) noexcept {
    bonuses_ = bonuses;
    drag_.reset();
    swipe_.reset();
}

void ShopScreen::move_bonus(bool down) noexcept {
    if (down && selected_ + 1 < kNames.size()) {
        ++selected_;
    } else if (!down && selected_ > 0) {
        --selected_;
    }
    glow_ = {};
}

u64 ShopScreen::bonus_price() const noexcept {
    return carpet_selected() ? frame_.carpet_price : frame_.bonuses.at(selected_).price;
}

bool ShopScreen::can_buy_bonus() const noexcept {
    const auto price = bonus_price();
    return price > 0 && frame_.balance >= price && (!carpet_selected() || frame_.carpet_writable);
}

ShopInput ShopScreen::confirm() noexcept {
    confirm_.reset();
    if (!bonuses_) {
        return bought(looked_);
    }
    ShopInput input = taken();
    if (carpet_selected()) {
        input.buy_carpet = can_buy_bonus();
        return input;
    }
    input.upgrade = UpgradeOrder{.power_up = static_cast<world::PowerUp>(selected_),
                                 .target   = frame_.bonuses.at(selected_).level + 1};
    return input;
}

void ShopScreen::ask() noexcept {
    if (bonuses_) {
        if (can_buy_bonus()) {
            confirm_ = 0.0f;
        }
        return;
    }
    if (looked_ >= frame_.cards.size()) {
        return;
    }
    const ShopCard& card = frame_.cards[looked_];
    if ((locked() || !card.owned) && frame_.balance >= price_of(card)) {
        confirm_ = 0.0f;
        drag_.reset();
    }
}

ShopInput ShopScreen::key(input::Key key) noexcept {
    using input::Key;
    if (confirm_) {
        if (key == Key::Enter || key == Key::Space) {
            return confirm();
        }
        if (key == Key::Escape) {
            confirm_.reset();
        }
        return taken();
    }
    if (key == Key::Tab) {
        change_tab(!bonuses_);
        return taken();
    }
    if (bonuses_) {
        switch (key) {
        case Key::Up:
        case Key::Down: move_bonus(key == Key::Down); break;
        case Key::Left:
        case Key::Right: break;
        case Key::Enter:
        case Key::Space: ask(); break;
        case Key::Escape: return leaving();
        default: return {};
        }
        return taken();
    }
    switch (key) {
    case Key::Left: return looked_ > 0 ? look_at(looked_ - 1) : taken();
    case Key::Right: return look_at(looked_ + 1);
    // Up and down: the row of crafts over the plane (C33).
    case Key::Up: return frame_.craft > 0 ? choose_craft(frame_.craft - 1) : taken();
    case Key::Down: return choose_craft(frame_.craft + 1);
    case Key::Enter:
    case Key::Space: ask(); return taken();
    case Key::Escape: return leaving();
    default: return {};
    }
}

ShopInput ShopScreen::drag(const input::Event& event) noexcept {
    const Vec2 at = event.position * size_;
    switch (event.type) {
    case input::EventType::PointerDown:
        if (drag_ || !layout_.strip.contains(at)) {
            return {};
        }
        drag_ = Drag{.kind = event.kind, .pointer = event.pointer, .x = at.x, .scroll = scroll_};
        return taken();
    case input::EventType::PointerMove:
    case input::EventType::PointerUp:
    case input::EventType::PointerCancel: {
        if (!drag_ || drag_->kind != event.kind || drag_->pointer != event.pointer) {
            return {};
        }
        Drag&     held  = *drag_;
        const f32 moved = at.x - held.x;
        if (event.type == input::EventType::PointerMove) {
            held.sliding = held.sliding || std::abs(moved) > tuning_.drag_slop * layout_.scale;
            if (held.sliding && layout_.step > 0.0f && !layout_.fixed) {
                // The strip follows the finger without looking at a card.
                scroll_ = clamp(held.scroll - (moved / layout_.step), 0.0f, last_card());
                target_ = scroll_;
            }
            return taken();
        }
        const bool tap = !held.sliding && event.type == input::EventType::PointerUp;
        drag_.reset();
        if (!tap) {
            target_ = std::round(scroll_);
            return taken();
        }
        // A touch on a card: the one under it, if it is not fading out.
        if (layout_.step <= 0.0f || frame_.cards.empty()) {
            return taken();
        }
        const f32 scroll = strip_scroll();
        const f32 index  = std::round(scroll + ((at.x - layout_.strip.center().x) / layout_.step));
        const f32 centre = layout_.strip.center().x + ((index - scroll) * layout_.step);
        const f32 shown  = layout_.fixed ? 1.0f
                                         : saturate(((layout_.strip.size().x * 0.5f) -
                                                     std::abs(centre - layout_.strip.center().x)) /
                                                    (layout_.card.x * 0.5f));
        if (index < 0.0f || index > last_card() || shown <= 0.5f ||
            std::abs(at.x - centre) > layout_.card.x * 0.5f) {
            return taken();
        }
        return look_at(static_cast<usize>(index));
    }
    default: return {};
    }
}

ShopInput ShopScreen::feed(const input::Event& event) noexcept {
    const ui::ButtonResult result = buttons_.feed(event);
    if (!up()) {
        return taken(result.claimed);
    }
    if (clock_.time < tuning_.enter) {
        // Not there yet (the camera glides to the hangar): only Escape,
        // which turns the camera back; the rest is kept from the game and
        // the screens (Enter would leave).
        if (event.type == input::EventType::KeyDown) {
            return event.key == input::Key::Escape ? leaving() : taken();
        }
        return taken(event.is_pointer() || event.type == input::EventType::Scroll);
    }
    if (event.type == input::EventType::KeyDown) {
        if (event.repeat && (event.key == input::Key::Tab || event.key == input::Key::Enter ||
                             event.key == input::Key::Space)) {
            return taken();
        }
        return key(event.key);
    }
    if (confirm_) {
        // Under the veil, only its two buttons answer.
        ShopInput input = taken(event.is_pointer() || event.type == input::EventType::Scroll);
        if (result.pressed == kYes) {
            return confirm();
        }
        if (result.pressed == kNo) {
            confirm_.reset();
        }
        return input;
    }
    return pointer_event(event, result);
}

ShopInput ShopScreen::pointer_event(const input::Event&     event,
                                    const ui::ButtonResult& result) noexcept {
    if (result.claimed) {
        ShopInput input = taken();
        if (result.pressed == kBack) {
            input.intent = FlowIntent::Back;
        } else if (result.pressed == kBuy) {
            ask();
        } else if (result.pressed == kCraftTab || result.pressed == kBonusTab) {
            change_tab(result.pressed == kBonusTab);
        } else if (bonuses_) {
            if (result.pressed && *result.pressed >= kFirstBonus && *result.pressed <= kCarpet) {
                selected_ = static_cast<usize>(*result.pressed - kFirstBonus);
                glow_     = {};
            }
        } else if (result.pressed == kPrevious && frame_.craft > 0) {
            return choose_craft(frame_.craft - 1);
        } else if (result.pressed == kNext) {
            return choose_craft(frame_.craft + 1);
        }
        return input;
    }
    if (bonuses_) {
        if (event.type == input::EventType::Scroll && event.scroll.y != 0.0f) {
            move_bonus(event.scroll.y < 0);
            return taken();
        }
        return taken(event.is_pointer());
    }
    if (event.type == input::EventType::Scroll) {
        // The wheel slides the strip a card a notch, without looking.
        target_ = clamp(target_ - event.scroll.y - event.scroll.x, 0.0f, last_card());
        return taken();
    }
    if (const ShopInput swiped = swipe(event); swiped.claimed) {
        return swiped;
    }
    return frame_.cards.size() > 1 ? drag(event) : ShopInput{};
}

ShopInput ShopScreen::swipe(const input::Event& event) noexcept {
    if (frame_.crafts.size() <= 1) {
        return {};
    }
    const Vec2 at = event.position * size_;
    if (event.type == input::EventType::PointerDown) {
        if (swipe_ || drag_ || !layout_.room.contains(at)) {
            return {};
        }
        swipe_ = Swipe{.kind = event.kind, .pointer = event.pointer, .x = at.x};
        return taken();
    }
    if (!swipe_ || swipe_->kind != event.kind || swipe_->pointer != event.pointer) {
        return {};
    }
    if (event.type == input::EventType::PointerMove) {
        return taken();
    }
    const f32 moved = at.x - swipe_->x;
    swipe_.reset();
    if (event.type != input::EventType::PointerUp ||
        std::abs(moved) < tuning_.swipe * layout_.scale) {
        return taken();
    }
    // Drawn to the left: the next craft comes in from the right.
    if (moved < 0.0f) {
        return choose_craft(frame_.craft + 1);
    }
    return frame_.craft > 0 ? choose_craft(frame_.craft - 1) : taken();
}

void ShopScreen::update_bonus(const ShopFrame& frame, f32 dt) noexcept {
    if (carpet_selected()) {
        if (frame.carpet_price != frame_.carpet_price || frame.carpet_price > frame.balance ||
            !frame.carpet_writable || frame.carpets != frame_.carpets) {
            confirm_.reset();
        }
        return;
    }

    const auto& offer = frame.bonuses.at(selected_);
    const auto& shown = frame_.bonuses.at(selected_);
    if (offer.level > shown.level) {
        glow_ = {.from = 1.0f, .to = 0.0f, .duration = 0.45f, .ease = anim::Ease::QuadOut};
    }
    if (offer.level != shown.level || offer.price != shown.price || offer.price > frame.balance) {
        confirm_.reset(); // A stale offer cannot be confirmed.
    }
    glow_.update(dt);
}

void ShopScreen::update(GameScreen screen, GameScreen previous, const ShopFrame& frame, f32 dt,
                        ShopTab entry) noexcept {
    const bool arriving = screen == GameScreen::Shop && !up();
    clock_.update(screen, previous, dt);
    if (arriving) {
        bonuses_  = entry == ShopTab::Bonuses;
        selected_ = 0;
        for (usize i = 0; i < frame.bonuses.size(); ++i) {
            if (frame.bonuses.at(i).price > 0) {
                selected_ = i;
                break;
            }
        }
        glow_ = {};
    } else if (bonuses_ && screen == GameScreen::Shop) {
        update_bonus(frame, dt);
    }
    frame_ = frame;
    if (screen == GameScreen::Shop && (clock_.time == 0.0f || frame.craft != craft_)) {
        // Each visit, and each craft (C33), starts on the livery worn,
        // centred; on a craft not flown, its first.
        craft_  = frame.craft;
        looked_ = frame.worn < frame.cards.size() ? frame.worn : 0;
        target_ = static_cast<f32>(looked_);
        scroll_ = target_;
        confirm_.reset();
        drag_.reset();
        swipe_.reset();
    }
    if (screen != GameScreen::Shop) {
        confirm_.reset();
        drag_.reset();
        swipe_.reset();
        return;
    }
    looked_ = std::min(looked_, frame.cards.empty() ? 0 : frame.cards.size() - 1);
    target_ = clamp(target_, 0.0f, last_card());
    if (!drag_ || !drag_->sliding) {
        // At rest on a card, whatever the wheel's steps (a trackpad's are
        // a tenth of a notch).
        const f32 rest = std::round(target_);
        scroll_ += (rest - scroll_) * (1.0f - std::exp(-tuning_.glide_rate * dt));
    }
    if (confirm_) {
        *confirm_ += dt;
    }
    pulse_ = std::fmod(pulse_ + dt, tuning_.loading_period);
}

ShopLayout ShopScreen::layout_on(const ui::Screen& screen) const noexcept {
    const f32  s      = screen.scale;
    const Rect area   = screen.safe;
    const f32  width  = area.size().x;
    const f32  margin = kUiStyle.margin * s;
    const f32  cap    = font_.metrics().cap_height;
    ShopLayout layout;
    layout.scale    = s;
    layout.wide     = screen.size.x > screen.size.y;
    const bool wide = layout.wide;

    // Two tabs over the craft (over the whole column in portrait).
    // Keep an unusually large balance from pushing them off the screen.
    const MenuStyle::TopBar& bar        = kStyle.top_bar;
    const TextLine           coins      = text_line("{}", frame_.balance);
    const f32                height     = bar.height * s;
    const f32                left_limit = wide ? area.center().x + margin : area.min.x + margin;
    const f32                room       = std::max(0.0f, area.max.x - left_limit - 2.0f * margin);
    const f32                fixed      = (bar.padding * 2 + bar.icon + bar.gap) * s;
    const f32                text_room  = std::max(1.0f, room * 0.49f - fixed);
    layout.balance_size =
        fitted_size(font_, coins.view(), bar.size * s, text_room, ui::Digits::Tabular);
    const f32 pill_width =
        fixed + ui::measure(font_, coins.view(), layout.balance_size, ui::Digits::Tabular);
    layout.balance      = ui::anchored(area, ui::Anchor::TopRight, {pill_width, height}, margin);
    const f32 tabs      = std::max(0.0f, std::min(228.0f * s, room - pill_width));
    const f32 start     = wide ? layout.balance.min.x - margin - tabs : left_limit;
    const f32 tab_width = std::max(0.0f, tabs - 6.0f * s);
    layout.craft_tab    = {{start, layout.balance.min.y},
                           {start + tab_width * 0.59f, layout.balance.max.y}};
    layout.bonus_tab    = {{start + tabs - tab_width * 0.41f, layout.balance.min.y},
                           {start + tabs, layout.balance.max.y}};

    const f32 cx     = wide ? area.min.x + (width * tuning_.landscape_column_x) : area.center().x;
    const f32 column = wide ? width * tuning_.landscape_column_width : width - (2.0f * margin);

    // From the bottom: « Retour » and the action, side by side.
    const f32 size     = square_size(false, s);
    const f32 hang     = label_hang(font_, false, s);
    const f32 gap      = kStyle.button.gap * s;
    const f32 row_cy   = area.max.y - margin - hang - (size * 0.5f);
    const f32 action_w = std::min(kShop.action.width * s, column - size - gap);
    const f32 action_h = kShop.action.height * s;
    const f32 left     = cx - ((size + gap + action_w) * 0.5f);
    layout.back        = {
        .min = {left, row_cy - (size * 0.5f)},
        .max = {left + size, row_cy + (size * 0.5f)},
    };
    layout.back_touch  = inflated(layout.back, tuning_.touch_slop * s);
    const f32 action_x = left + size + gap;
    layout.action      = {
        .min = {action_x, row_cy - (action_h * 0.5f)},
        .max = {action_x + action_w, row_cy + (action_h * 0.5f)},
    };
    layout.action_touch = inflated(layout.action, tuning_.touch_slop * s);
    const f32 missing   = kStyle.label.size * s;
    layout.missing_y    = layout.action.min.y - (missing * 0.9f);

    // The cards over it: all of them still when they fit (a craft's
    // three), shrunk a little if need be; otherwise a strip that scrolls.
    const MenuStyle::Card& card  = kShop.card;
    Vec2                   cards = {card.width * s, (wide ? card.wide_height : card.height) * s};
    f32                    step  = cards.x + (card.gap * s);
    const auto             count = static_cast<f32>(frame_.cards.size());
    if (count > 0.0f) {
        const f32 k = column / (((count - 1.0f) * step) + (cards.x * card.selected.grow));
        if (k >= tuning_.min_fit) {
            layout.fixed = true;
            cards        = cards * std::min(1.0f, k);
            step         = step * std::min(1.0f, k);
        }
    }
    layout.card        = cards;
    layout.step        = step;
    const f32 strip_cy = layout.missing_y - (missing * 0.9f) - (6.0f * s) -
                         (layout.card.y * card.selected.grow * 0.5f);
    layout.strip       = {
        .min = {cx - (column * 0.5f), strip_cy - (layout.card.y * 0.5f)},
        .max = {cx + (column * 0.5f), strip_cy + (layout.card.y * 0.5f)},
    };

    // The livery looked at, over the strip: its name, its tier.
    const std::string_view name =
        looked_ < frame_.cards.size() ? frame_.cards[looked_].name : std::string_view{};
    const MenuStyle::Detail& detail = kShop.detail;
    layout.detail_size              = fitted_size(font_, name, detail.size * s, column);
    const f32 tier_size             = detail.tier * s;
    const f32 tier_cy = layout.strip.min.y - (layout.card.y * (card.selected.grow - 1.0f) * 0.5f) -
                        (detail.gap * s) - (tier_size * 0.6f);
    layout.tier       = {cx, tier_cy};
    layout.detail     = {
        cx,
        tier_cy - (tier_size * 0.7f) - (detail.gap * s) - (layout.detail_size * cap * 0.5f),
    };
    // On a wide screen the column holds it from its top: shrunk to fit
    // there on a short one.
    const f32 under_bar = area.min.y + margin;
    if (wide && layout.detail.y - (layout.detail_size * cap * 0.5f) < under_bar) {
        const f32 over   = under_bar - (layout.detail.y - (layout.detail_size * cap * 0.5f));
        const f32 least  = detail.size * s * tuning_.min_fit;
        const f32 fitted = std::max(least, layout.detail_size - (over / cap));
        layout.detail.y += (layout.detail_size - fitted) * cap * 0.5f;
        layout.detail_size = fitted;
    }
    // A single included look leaves the whole space above the action for
    // the preview. In landscape the name can use the empty left column.
    const bool single = frame_.cards.size() == 1;
    const f32  detail_top =
        single ? layout.missing_y - missing : layout.detail.y - (layout.detail_size * cap);

    // The craft's room: between the top bar and the livery's name upright,
    // right of the column on a wide screen; its name, price and dots at
    // its top (C33 T5).
    const MenuStyle::Crafts& look      = kShop.crafts;
    const f32                room_left = wide ? cx + (column * 0.5f) + margin : area.min.x + margin;
    const f32                room_right  = area.max.x - margin;
    const f32                room_cx     = (room_left + room_right) * 0.5f;
    const f32                top         = layout.balance.max.y + (look.gap * s * 2.0f);
    const f32                room_bottom = wide ? area.max.y - margin : detail_top - (look.gap * s);
    layout.room             = {.min = {room_left, top}, .max = {room_right, room_bottom}};
    const Rect title_column = {.min = {layout.strip.min.x, area.min.y},
                               .max = {layout.strip.max.x, detail_top}};
    place_craft_title(layout, font_, frame_, title_column);
    layout.room.max.y = std::max(layout.room.min.y, room_bottom);
    if (frame_.crafts.size() > 1) {
        // The arrows on its sides, half-way down.
        const f32 arrow = look.arrow * s;
        const f32 cy    = layout.room.center().y;
        layout.previous = centred({room_left + (arrow * 0.5f), cy}, {arrow, arrow});
        layout.next     = centred({room_right - (arrow * 0.5f), cy}, {arrow, arrow});
    }

    const MenuStyle::Loading& loading   = kShop.loading;
    const f32                 loading_h = loading.height * s;
    const std::string_view    waiting   = frame_.unavailable ? loading.unavailable : loading.text;
    const f32                 loading_w =
        ui::measure(font_, waiting, loading.size * s) + (2.0f * loading.padding * s);
    const f32 loading_y = layout.room.max.y - loading_h - (6.0f * s);
    layout.loading      = {
        .min = {room_cx - (loading_w * 0.5f), loading_y},
        .max = {room_cx + (loading_w * 0.5f), loading_y + loading_h},
    };

    // The purchase's question in the middle of the safe area.
    const f32  pad     = kStyle.panel.padding * s;
    const f32  button  = kShop.confirm.button * s;
    const f32  line    = tuning_.confirm_gap * s;
    const f32  panel_w = std::min(kShop.confirm.width * s, width - (2.0f * margin));
    const f32  panel_h = pad + (tuning_.confirm_name * s) + line + (kShop.swatch.size * s) + line +
                         missing + (line * 1.5f) + button + pad;
    const Vec2 middle  = area.center();
    layout.confirm     = centred(middle, {panel_w, panel_h});
    const f32 half     = (panel_w - (2.0f * pad) - line) * 0.5f;
    const f32 button_y = layout.confirm.max.y - pad - button;
    layout.confirm_no  = {
        .min = {layout.confirm.min.x + pad, button_y},
        .max = {layout.confirm.min.x + pad + half, button_y + button},
    };
    layout.confirm_yes = {
        .min = {layout.confirm_no.max.x + line, button_y},
        .max = {layout.confirm_no.max.x + line + half, button_y + button},
    };
    if (bonuses_) {
        lay_out_bonuses(layout, area);
    }
    return layout;
}

std::optional<Rect> ShopScreen::plane_room() const noexcept {
    if (size_.x <= 0.0f || size_.y <= 0.0f || layout_.room.size().y <= 0.0f) {
        return std::nullopt;
    }
    // Between the arrows: the craft never under them.
    const f32  inset = layout_.previous.size().x * 0.6f;
    const Rect room  = {
        .min = {layout_.room.min.x + inset, layout_.room.min.y},
        .max = {layout_.room.max.x - inset, layout_.room.max.y},
    };
    const Vec2 per{1.0f / size_.x, 1.0f / size_.y};
    return Rect{.min = room.min * per, .max = room.max * per};
}

void ShopScreen::put_box(const Rect& rect, const ui::BoxStyle& style) noexcept {
    batch_.box(moved(rect, dy_), ui::faded(style, alpha_));
}

void ShopScreen::put_coin(Vec2 center, f32 diameter, const ui::CoinStyle& style) noexcept {
    batch_.coin(center + Vec2{0.0f, dy_}, diameter, ui::faded(style, alpha_));
}

void ShopScreen::put_text(std::string_view line, Vec2 center, const ui::TextStyle& style) noexcept {
    centred_text(batch_, font_, line, center + Vec2{0.0f, dy_}, ui::faded(style, alpha_));
}

void ShopScreen::put_title(std::string_view line, Vec2 center, f32 size, f32 alpha,
                           ui::Digits digits, f32 tilt) noexcept {
    centred_title(batch_, font_, line, center + Vec2{0.0f, dy_}, size, alpha * alpha_, digits,
                  tilt);
}

void ShopScreen::build(const ui::Screen& screen) noexcept {
    batch_.clear();
    buttons_.clear();
    size_   = screen.size;
    layout_ = layout_on(screen);
    // It arrives as the camera ends its glide to the hangar, and leaves as
    // it starts gliding back (C15).
    const f32 slide = kStyle.transition.slide * screen.scale;
    Presence  look;
    if (up()) {
        look = presence(clock_.time, tuning_.enter, 1e9f, {.slide = slide});
    } else if (clock_.screen == GameScreen::Title && clock_.previous == GameScreen::Shop &&
               clock_.time < kStyle.transition.leave.duration) {
        look = presence(clock_.time, -1.0f, 0.0f, {.slide = slide});
    } else {
        return;
    }
    alpha_ = look.alpha;
    dy_    = look.dy;
    if (alpha_ <= 0.0f) {
        return;
    }
    const f32 s = layout_.scale;

    // The balance.
    const MenuStyle::TopBar& bar      = kStyle.top_bar;
    const TextLine           coins    = text_line("{}", frame_.balance);
    const Rect&              bar_rect = layout_.balance;
    put_box(bar_rect, pill(bar_rect, s));
    const f32 icon = bar.icon * s;
    put_coin({bar_rect.min.x + (bar.padding * s) + (icon * 0.5f), bar_rect.center().y}, icon,
             coin_style(s));
    const f32 coins_w = ui::measure(font_, coins.view(), layout_.balance_size, ui::Digits::Tabular);
    put_text(coins.view(),
             {
                 bar_rect.min.x + (bar.padding * s) + icon + (bar.gap * s) + (coins_w * 0.5f),
                 bar_rect.center().y,
             },
             text_style(layout_.balance_size, kUiStyle.text.color, ui::Digits::Tabular));

    draw_tabs();
    if (bonuses_) {
        draw_bonuses();
    } else {
        draw_aircraft();
    }
    // Its buttons once it is there.
    if (!up() || clock_.time < tuning_.enter) {
        return;
    }
    if (confirm_) {
        draw_confirm(*confirm_);
        buttons_.add(kNo, screen.normalized(inflated(layout_.confirm_no, tuning_.touch_slop * s)));
        buttons_.add(kYes,
                     screen.normalized(inflated(layout_.confirm_yes, tuning_.touch_slop * s)));
        return;
    }
    buttons_.add(kBack, screen.normalized(layout_.back_touch));
    buttons_.add(kCraftTab, screen.normalized(layout_.craft_tab));
    buttons_.add(kBonusTab, screen.normalized(layout_.bonus_tab));
    if (bonuses_) {
        for (usize i = 0; i < layout_.bonus_rows.size(); ++i) {
            buttons_.add(static_cast<ui::ButtonId>(kFirstBonus + i),
                         screen.normalized(layout_.bonus_rows.at(i)));
        }
        buttons_.add(kCarpet, screen.normalized(layout_.carpet_row));
        if (can_buy_bonus()) {
            buttons_.add(kBuy, screen.normalized(layout_.action_touch));
        }
        return;
    }
    if (looked_ < frame_.cards.size()) {
        const ShopCard& card = frame_.cards[looked_];
        if ((locked() || !card.owned) && frame_.balance >= price_of(card)) {
            buttons_.add(kBuy, screen.normalized(layout_.action_touch));
        }
    }
    add_arrows(screen);
}

void ShopScreen::draw_tabs() noexcept {
    const f32  s   = layout_.scale;
    const auto tab = [&](const Rect& rect, std::string_view text, ui::ButtonId id, bool active) {
        const bool  held = !confirm_ && buttons_.held(id);
        const auto& face = active ? kStyle.button.colors.blue : kStyle.settings.track.off;
        const Rect  lit  = moved(rect, button_sink(held, kStyle.button.held.sink, s));
        put_box(lit, button(menu_face(face), lit.size().y * 0.3f, held, s));
        const f32 em = fitted_size(font_, text, kStyle.label.size * s,
                                   std::max(0.0f, rect.size().x - 14.0f * s));
        put_text(text, lit.center(),
                 text_style(em, active ? kStyle.button.label.color : kUiStyle.text.color,
                            ui::Digits::Proportional, kStyle.title.outline));
    };
    tab(layout_.craft_tab, "Appareils", kCraftTab, !bonuses_);
    tab(layout_.bonus_tab, "Bonus", kBonusTab, bonuses_);
}

void ShopScreen::lay_out_bonuses(ShopLayout& layout, const Rect& area) const noexcept {
    // Match the Missions menu: one list, a short description and the same
    // bottom row of actions. No change to the aircraft's camera room.
    const auto& style  = kStyle.missions;
    const f32   s      = layout.scale;
    const f32   margin = kUiStyle.margin * s;
    const bool  wide   = layout.wide;
    const f32   column =
        wide ? std::min(style.panel.wide_width * s, area.size().x * 0.5f - 1.5f * margin)
             : std::min(style.panel.width * s, area.size().x - 2.0f * margin);
    const f32 offset     = wide ? (column + margin) * 0.5f : 0.0f;
    const f32 list_x     = area.center().x - offset;
    const f32 detail_x   = area.center().x + offset;
    const f32 gap        = style.panel.gap * s;
    const f32 top        = layout.balance.max.y + gap;
    const f32 bottom     = area.max.y - margin;
    const f32 size       = square_size(false, s);
    const f32 button_gap = std::min(kStyle.button.gap * s, column * 0.09f);
    const f32 button_y   = bottom - label_hang(font_, false, s) - size * 0.5f;
    const f32 action     = std::min(style.challenge.width * s, column - button_gap - size);
    const f32 left       = detail_x - (size + button_gap + action) * 0.5f;
    layout.back          = centred({left + size * 0.5f, button_y}, {size, size});
    layout.action        = centred({left + size + button_gap + action * 0.5f, button_y},
                                   {action, style.challenge.height * s});
    layout.back_touch    = inflated(layout.back, tuning_.touch_slop * s);
    layout.action_touch  = inflated(layout.action, tuning_.touch_slop * s);

    const f32     room      = layout.back.min.y - gap - top;
    const f32     detail_h  = wide ? std::min(154.0f * s, room) : std::min(96.0f * s, room * 0.22f);
    const f32     first     = wide ? area.min.y + margin : top;
    const f32     available = wide ? bottom - first : room - detail_h - gap;
    constexpr f32 kRows     = static_cast<f32>(kNames.size());
    const f32     title_room = std::clamp(available - 354.0f * s, 0.0f, 72.0f * s);
    const f32     title_h    = title_room >= 46.0f * s ? title_room : 0.0f;
    const f32     list_h    = std::min(available - title_h, (style.row.height * kRows + 16.0f) * s);
    const f32     list_y    = first + (available - list_h + title_h) * 0.5f;
    layout.bonus_title      = {list_x, list_y - title_h * 0.56f};
    layout.bonus_title_size = title_h * 0.72f;
    layout.bonus_panel      = centred({list_x, list_y + list_h * 0.5f}, {column, list_h});
    const f32 detail_y      = wide ? top + room * 0.5f : list_y + list_h + gap + detail_h * 0.5f;
    layout.bonus_detail     = centred({detail_x, detail_y}, {column, detail_h});

    const f32 pad       = 8.0f * s;
    const f32 step      = (list_h - 2.0f * pad) / kRows;
    const f32 face      = std::min(44.0f * s, step * 0.72f);
    const f32 row_left  = layout.bonus_panel.min.x + pad;
    const f32 row_right = layout.bonus_panel.max.x - pad;
    const f32 gauge_x   = row_left + face + style.row.gap * s + pad;
    // Fixed column for the most expensive upgrade, including its coin.
    const f32 gauge_end = row_right - pad - 74.0f * s;
    const f32 gauge_h   = std::min(style.bar.height * s, step * 0.22f);
    for (usize i = 0; i < layout.bonus_rows.size(); ++i) {
        const f32 y              = list_y + pad + step * static_cast<f32>(i);
        const f32 cy             = y + step * 0.5f;
        layout.bonus_rows.at(i)  = {{row_left, y + s}, {row_right, y + step - s}};
        layout.bonus_faces.at(i) = centred({row_left + pad + face * 0.5f, cy}, {face, face});
        const f32 gauge_y        = cy + std::min(14.0f * s, step * 0.21f);
        layout.bonus_gauges.at(i) =
            centred({(gauge_x + gauge_end) * 0.5f, gauge_y}, {gauge_end - gauge_x, gauge_h});
    }
    layout.carpet_row = moved(layout.bonus_rows.back(), step);
}

void ShopScreen::draw_bonus_gauge(usize i) noexcept {
    const f32   s     = layout_.scale;
    const auto& bonus = frame_.bonuses.at(i);
    const auto& gauge = layout_.bonus_gauges.at(i);
    const f32   gap   = 3.0f * s;
    const f32   step  = (gauge.size().x + gap) / 6.0f;
    for (u32 j = 0; j < 6; ++j) {
        const f32  x = gauge.min.x + static_cast<f32>(j) * step;
        const Rect segment{{x, gauge.min.y}, {x + step - gap, gauge.max.y}};
        progress_bar(batch_, moved(segment, dy_), j < bonus.level ? 1.0f : 0.0f, alpha_, s);
        if (i == selected_ && j == bonus.level) {
            // The stroke marks the next segment. Only paid steps are lit.
            put_box(segment,
                    {.radius = gauge.size().y * 0.5f,
                     .border = {.width = 1.8f * s, .color = ui::rgba(kStyle.button.label.color)}});
        }
        if (i == selected_ && j + 1 == bonus.level && glow_.value() > 0) {
            put_box(segment, {.top    = ui::rgba(kUiStyle.text.color, glow_.value() * 0.8f),
                              .bottom = ui::rgba(kStyle.button.label.color, glow_.value()),
                              .radius = gauge.size().y * 0.5f});
        }
    }
}

void ShopScreen::draw_bonus_row(usize i) noexcept {
    const f32   s      = layout_.scale;
    const auto& bonus  = frame_.bonuses.at(i);
    const auto& row    = layout_.bonus_rows.at(i);
    const auto& gauge  = layout_.bonus_gauges.at(i);
    const bool  active = selected_ == i;
    if (active || buttons_.held(static_cast<ui::ButtonId>(kFirstBonus + i))) {
        const auto& blue = kStyle.button.colors.blue;
        put_box(row, {.top    = ui::rgba(blue.top, 0.28f),
                      .bottom = ui::rgba(blue.bottom, 0.18f),
                      .radius = 16.0f * s});
    }
    power_up_badge(batch_, font_, static_cast<world::PowerUp>(i),
                   moved(layout_.bonus_faces.at(i), dy_), 1.0f, alpha_);
    draw_bonus_gauge(i);

    const f32  end     = row.max.x - 8.0f * s;
    const f32  y       = row.center().y - std::min(12.0f * s, row.size().y * 0.19f) + dy_;
    const f32  size    = std::min(kStyle.missions.row.text * s, row.size().y * 0.36f);
    const auto seconds = text_line("{} s", bonus.seconds);
    const f32  time_w =
        right_text(batch_, font_, seconds.view(), {end, y},
                   ui::faded(text_style(size, kStyle.label.color, ui::Digits::Tabular), alpha_));
    const auto name = kNames.at(i);
    const f32  em   = fitted_size(font_, name, size, end - time_w - 8.0f * s - gauge.min.x);
    left_text(batch_, font_, name, {gauge.min.x, y},
              ui::faded(text_style(em, active ? kStyle.button.label.color : kUiStyle.text.color),
                        alpha_));

    const f32 amount_size = std::min(size, kStyle.missions.bar.count * s);
    const f32 cy          = gauge.center().y;
    if (bonus.price == 0) {
        right_text(batch_, font_, "MAX", {end, cy + dy_},
                   ui::faded(text_style(amount_size, kShop.status.equipped_color), alpha_));
        return;
    }
    const auto price = text_line("{}", bonus.price);
    const f32  coin  = amount_size * 1.12f;
    put_coin({end - coin * 0.5f, cy}, coin, coin_style(s));
    right_text(
        batch_, font_, price.view(), {end - coin - 4.0f * s, cy + dy_},
        ui::faded(text_style(amount_size, kUiStyle.text.color, ui::Digits::Tabular), alpha_));
}

void ShopScreen::draw_carpet_row() noexcept {
    const auto& row = layout_.carpet_row;
    const f32   s   = layout_.scale;
    const f32   y   = row.center().y + dy_;
    if (carpet_selected() || buttons_.held(kCarpet)) {
        const auto& blue = kStyle.button.colors.blue;
        put_box(row, {.top    = ui::rgba(blue.top, 0.28f),
                      .bottom = ui::rgba(blue.bottom, 0.18f),
                      .radius = 16.0f * s});
    }
    const auto& face = layout_.bonus_faces.back();
    carpet_badge(batch_, centred({face.center().x, y}, face.size()), 1.0f, alpha_);
    const auto& slot = layout_.bonus_gauges.back();
    const f32   size = std::min(kStyle.missions.row.text * s, row.size().y * 0.36f);
    const f32   gap  = std::min(12.0f * s, row.size().y * 0.19f);
    const f32   em   = fitted_size(font_, kNames.back(), size, slot.size().x);
    left_text(batch_, font_, kNames.back(), {slot.min.x, y - gap},
              ui::faded(text_style(em, carpet_selected() ? kStyle.button.label.color
                                                         : kUiStyle.text.color),
                        alpha_));
    const auto stock = text_line("{} en stock", frame_.carpets);
    const f32  count = fitted_size(font_, stock.view(), std::min(size, 16 * s), slot.size().x);
    left_text(batch_, font_, stock.view(), {slot.min.x, y + gap},
              ui::faded(text_style(count, kStyle.label.color), alpha_));
    const f32 coin = 18 * s;
    put_coin({row.max.x - 8 * s - coin * 0.5f, row.center().y}, coin, coin_style(s));
    const auto price = text_line("{}", frame_.carpet_price);
    right_text(batch_, font_, price.view(), {row.max.x - 12 * s - coin, y},
               ui::faded(text_style(16 * s, kUiStyle.text.color, ui::Digits::Tabular), alpha_));
}

void ShopScreen::draw_bonuses() noexcept {
    const f32 s = layout_.scale;
    if (layout_.bonus_title_size > 0.0f) {
        put_title("Bonus", layout_.bonus_title, layout_.bonus_title_size, 1.0f);
    }
    put_box(layout_.bonus_panel, panel(s));
    for (usize i = 0; i < frame_.bonuses.size(); ++i) {
        draw_bonus_row(i);
    }
    draw_carpet_row();
    const auto& detail = layout_.bonus_detail;
    put_box(detail, panel(s));
    const auto price = bonus_price();
    const bool poor  = price > frame_.balance;
    const bool maxed = price == 0;
    const auto text  = [&](std::string_view value, f32 share, f32 size, u32 color) {
        const f32 em = fitted_size(font_, value, std::min(size * s, detail.size().y * 0.24f),
                                   detail.size().x - 24.0f * s);
        put_text(value, {detail.center().x, detail.min.y + share * detail.size().y},
                 text_style(em, color));
    };
    const f32 head = layout_.wide ? 0.26f : 0.0f;
    if (layout_.wide) {
        text(kNames.at(selected_), 0.18f, kStyle.missions.header.size, kStyle.button.label.color);
    }
    const f32 step = (1.0f - head) / (poor ? 3.0f : 2.0f);
    text(kDescriptions.at(selected_), head + step * 0.58f, 17.0f, kUiStyle.text.color);
    const auto info = carpet_selected() ? text_line("À zéro, achat en vol à {} pièces", price)
                                        : duration_text(frame_.bonuses.at(selected_));
    text(info.view(), head + step * 1.45f, 24.0f, kShop.status.equipped_color);
    if (poor) {
        const auto missing = text_line("{}{} pièces", kShop.action.missing, price - frame_.balance);
        text(missing.view(), head + step * 2.41f, 17.0f, kStyle.button.label.color);
    }
    square_button(batch_, font_, moved(layout_.back, dy_), kBackButton,
                  !confirm_ && buttons_.held(kBack), alpha_, s);
    const auto label = maxed
                           ? text_line("Niveau max.")
                           : text_line("{} {}", carpet_selected() ? "Acheter" : "Améliorer", price);
    const auto& action  = layout_.action;
    const bool  enabled = can_buy_bonus();
    wide_button(action, enabled ? kStyle.button.colors.green : kStyle.settings.track.off,
                label.view(), !maxed,
                fitted_size(font_, label.view(), 22.0f * s,
                            action.size().x - (maxed ? 14.0f : 46.0f) * s, ui::Digits::Tabular),
                enabled && !confirm_ && buttons_.held(kBuy), 1.0f, 1.0f);
}

void ShopScreen::draw_aircraft() noexcept {
    const f32 s = layout_.scale;
    draw_crafts();

    const bool asking = confirm_.has_value();
    square_button(batch_, font_, moved(layout_.back, dy_), kBackButton,
                  !asking && buttons_.held(kBack), alpha_, s);
    if (!frame_.cards.empty()) {
        draw_action();
        if (frame_.cards.size() > 1) {
            draw_cards();
            draw_detail();
        }
    }
    if (frame_.loading || frame_.unavailable) {
        // « Chargement… » pulses; « Indisponible » stays (C15 T6).
        const MenuStyle::Loading& loading = kShop.loading;
        const f32                 wave    = std::sin(kTau * pulse_ / tuning_.loading_period);
        const f32                 alpha =
            frame_.unavailable ? 1.0f : 1.0f - (tuning_.loading_pulse * (1.0f - wave) * 0.5f);
        put_box(layout_.loading, pill(layout_.loading, s));
        put_text(frame_.unavailable ? loading.unavailable : loading.text, layout_.loading.center(),
                 ui::faded(text_style(loading.size * s, kStyle.label.color), alpha));
    }
}

void ShopScreen::add_arrows(const ui::Screen& screen) noexcept {
    // The carousel's, but past its ends.
    const f32 slop = tuning_.touch_slop * layout_.scale;
    if (frame_.crafts.size() > 1 && frame_.craft > 0) {
        buttons_.add(kPrevious, screen.normalized(inflated(layout_.previous, slop)));
    }
    if (frame_.crafts.size() > 1 && frame_.craft + 1 < frame_.crafts.size()) {
        buttons_.add(kNext, screen.normalized(inflated(layout_.next, slop)));
    }
}

void ShopScreen::priced(std::string_view text, Vec2 center, f32 size, f32 icon,
                        f32 alpha) noexcept {
    const f32 gap   = kPriceGap * layout_.scale;
    const f32 wide  = ui::measure(font_, text, size, ui::Digits::Tabular);
    const f32 total = icon + gap + wide;
    const f32 left  = center.x - (total * 0.5f);
    put_coin({left + (icon * 0.5f), center.y}, icon, ui::faded(coin_style(layout_.scale), alpha));
    put_text(text, {left + icon + gap + (wide * 0.5f), center.y},
             ui::faded(text_style(size, kUiStyle.text.color, ui::Digits::Tabular), alpha));
}

void ShopScreen::wide_button(const Rect& rect, const MenuStyle::Face& face, std::string_view text,
                             bool coin, f32 size, bool held, f32 alpha, f32 content) noexcept {
    const f32  s   = layout_.scale;
    const Rect lit = moved(rect, button_sink(held, kStyle.button.held.sink, s));
    put_box(lit, ui::faded(button(menu_face(face), rect.size().y * 0.3f, held, s), alpha));
    content *= alpha;
    const f32 icon  = size * 1.1f;
    const f32 gap   = kCoinGap * s;
    const f32 wide  = ui::measure(font_, text, size, ui::Digits::Tabular);
    const f32 total = (coin ? icon + gap : 0.0f) + wide;
    const f32 left  = lit.center().x - (total * 0.5f);
    if (coin) {
        put_coin({left + (icon * 0.5f), lit.center().y}, icon, ui::faded(coin_style(s), content));
    }
    put_text(text, {left + (coin ? icon + gap : 0.0f) + (wide * 0.5f), lit.center().y},
             ui::faded(text_style(size, kUiStyle.text.color, ui::Digits::Tabular), content));
}

void ShopScreen::padlock(Vec2 center, f32 size, f32 alpha) noexcept {
    // A shackle (a ring open at the bottom, hidden by the body), then the
    // body: the charter's yellow, its dark outline.
    const MenuStyle::Lock& lock    = kShop.crafts.lock;
    const f32              s       = layout_.scale;
    const f32              outline = std::max(1.0f, 1.5f * s);
    const f32              body_h  = size * 0.58f;
    const f32              body_w  = size * 0.78f;
    const f32              ring_w  = size * 0.52f;
    const f32              ring_h  = size * 0.62f;
    const f32              thick   = size * 0.13f;
    const Vec2             top{center.x, center.y - (size * 0.5f)};
    const Rect             ring = {
        .min = {top.x - (ring_w * 0.5f), top.y},
        .max = {top.x + (ring_w * 0.5f), top.y + ring_h},
    };
    put_box(ring, ui::faded(
                      ui::BoxStyle{
                          .radius  = ring_w * 0.5f,
                          .border  = {.width = thick, .color = ui::rgba(lock.shackle)},
                          .outline = {.width = outline, .color = ui::rgba(lock.outline)},
                      },
                      alpha));
    const Rect body = {
        .min = {center.x - (body_w * 0.5f), center.y + (size * 0.5f) - body_h},
        .max = {center.x + (body_w * 0.5f), center.y + (size * 0.5f)},
    };
    put_box(body, ui::faded(
                      ui::BoxStyle{
                          .top     = ui::rgba(lock.body),
                          .bottom  = ui::rgba(lock.body),
                          .radius  = size * 0.12f,
                          .outline = {.width = outline, .color = ui::rgba(lock.outline)},
                      },
                      alpha));
}

void ShopScreen::draw_crafts() noexcept {
    if (frame_.crafts.size() <= 1 || frame_.craft >= frame_.crafts.size()) {
        return;
    }
    const f32                s     = layout_.scale;
    const MenuStyle::Crafts& look  = kShop.crafts;
    const ShopCraft&         shown = frame_.crafts[frame_.craft];
    put_title(shown.name, layout_.craft, layout_.craft_size, 1.0f, ui::Digits::Proportional, 0.0f);
    if (layout_.chip.size().x > 0) {
        // Its price, a padlock first: what the action buys.
        const Rect& chip = layout_.chip;
        put_box(chip, pill(chip, s));
        const f32 lock = chip.size().y * 0.55f;
        f32       x    = chip.min.x + (look.chip.padding * s);
        padlock({x + (lock * 0.5f), chip.center().y}, lock, 1.0f);
        x += lock + (look.chip.gap * s);
        const f32 text = look.chip.size * s;
        const f32 icon = text * 1.05f;
        put_coin({x + (icon * 0.5f), chip.center().y}, icon, coin_style(s));
        x += icon + (look.chip.gap * s);
        const TextLine price = text_line("{}", shown.price);
        const f32      wide  = ui::measure(font_, price.view(), text, ui::Digits::Tabular);
        put_text(price.view(), {x + (wide * 0.5f), chip.center().y},
                 text_style(text, kUiStyle.text.color, ui::Digits::Tabular));
    }
    // A dot per craft, its own full.
    const f32   dot   = look.dot.size * s;
    const f32   gap   = look.dot.gap * s;
    const usize count = frame_.crafts.size();
    const f32   left =
        layout_.dots.x -
        (((static_cast<f32>(count) * dot) + (static_cast<f32>(count - 1) * gap)) * 0.5f);
    for (usize i = 0; i < count; ++i) {
        const f32 x = left + (static_cast<f32>(i) * (dot + gap)) + (dot * 0.5f);
        put_box(centred({x, layout_.dots.y}, {dot, dot}),
                ui::faded(
                    ui::BoxStyle{
                        .top    = ui::rgba(kUiStyle.text.color),
                        .bottom = ui::rgba(kUiStyle.text.color),
                        .radius = dot * 0.5f,
                        .outline =
                            {
                                .width = std::max(1.0f, 1.5f * s),
                                .color = ui::rgba(kUiStyle.pause.outline.color),
                            },
                    },
                    i == frame_.craft ? 1.0f : look.dot.off));
    }
    // The arrows: round, blue, a dark « play » on each; dimmed past the ends.
    const ui::Rgba ink = ui::rgba(kStyle.button.icon.color, kStyle.button.icon.opacity);
    for (const i32 side : {-1, 1}) {
        const bool  there = side < 0 ? frame_.craft > 0 : frame_.craft + 1 < count;
        const Rect& rect  = side < 0 ? layout_.previous : layout_.next;
        const bool  held  = there && !confirm_ && buttons_.held(side < 0 ? kPrevious : kNext);
        const f32   alpha = there ? 1.0f : kArrowOff;
        const Rect  lit   = moved(rect, button_sink(held, kStyle.button.held.sink, s));
        put_box(lit, ui::faded(button(menu_face(kStyle.button.colors.blue), rect.size().y * 0.5f,
                                      held, s),
                               alpha));
        const f32  icon = rect.size().x * kStyle.button.icon.size;
        const Vec2 at   = lit.center() + Vec2{static_cast<f32>(side) * icon * 0.06f, dy_};
        batch_.rotated(side < 0 ? kPi : 0.0f, at, [&] {
            batch_.icon(ui::Icon::Play, at, {icon, icon},
                        ui::faded(ui::IconStyle{.top = ink, .bottom = ink}, alpha * alpha_));
        });
    }
}

void ShopScreen::draw_action() noexcept {
    const f32       s      = layout_.scale;
    const ShopCard& card   = frame_.cards[looked_];
    const bool      owned  = card.owned && !locked();
    const u64       cost   = price_of(card);
    const bool      poor   = !owned && frame_.balance < cost;
    const bool      single = frame_.cards.size() == 1;
    const f32       size   = kShop.action.size * s;
    const Rect&     rect   = layout_.action;
    if (owned) {
        ui::BoxStyle look = pill(rect, s);
        look.radius       = rect.size().y * 0.3f;
        put_box(rect, look);
        put_text(single ? "Équipé" : kShop.status.equipped, rect.center(),
                 text_style(size, kShop.status.equipped_color));
        return;
    }
    const TextLine price = text_line("{}", cost);
    if (locked() && !poor) {
        put_text(single ? "Acheter le skin" : kShop.crafts.buy,
                 {rect.center().x, layout_.missing_y},
                 text_style(kStyle.label.size * s, kStyle.label.color));
    }
    if (locked() && !single) {
        // With several liveries the button specifies that the craft is bought first.
        const bool held    = !poor && !confirm_ && buttons_.held(kBuy);
        const f32  content = poor ? kShop.status.poor : 1.0f;
        wide_button(rect, poor ? kStyle.settings.track.off : kStyle.button.colors.green, {}, false,
                    size, held, 1.0f, content);
        const Rect             lit  = moved(rect, button_sink(held, kStyle.button.held.sink, s));
        const std::string_view name = frame_.crafts[frame_.craft].name;
        const f32 small = fitted_size(font_, name, size * 0.62f, rect.size().x - (24.0f * s));
        const f32 h     = rect.size().y;
        put_text(name, {lit.center().x, lit.min.y + (h * 0.3f)},
                 ui::faded(text_style(small), content));
        const f32 number = size * 0.82f;
        const f32 icon   = number * 1.1f;
        const f32 wide   = ui::measure(font_, price.view(), number, ui::Digits::Tabular);
        const f32 total  = icon + (kCoinGap * s) + wide;
        const f32 left   = lit.center().x - (total * 0.5f);
        const f32 cy     = lit.min.y + (h * 0.68f);
        put_coin({left + (icon * 0.5f), cy}, icon, ui::faded(coin_style(s), content));
        put_text(price.view(), {left + icon + (kCoinGap * s) + (wide * 0.5f), cy},
                 ui::faded(text_style(number, kUiStyle.text.color, ui::Digits::Tabular), content));
    } else if (poor) {
        wide_button(rect, kStyle.settings.track.off, price.view(), true, size, false, 1.0f,
                    kShop.status.poor);
    } else {
        wide_button(rect, kStyle.button.colors.green, price.view(), true, size,
                    !confirm_ && buttons_.held(kBuy), 1.0f, 1.0f);
    }
    if (poor) {
        // What is missing, over the greyed price.
        const f32      label   = kStyle.label.size * s;
        const TextLine missing = text_line("{}{}", kShop.action.missing, cost - frame_.balance);
        const f32      icon    = label * 1.05f;
        const f32      wide    = ui::measure(font_, missing.view(), label, ui::Digits::Tabular);
        const f32      total   = wide + (kMissingGap * s) + icon;
        const f32      left    = rect.center().x - (total * 0.5f);
        put_text(missing.view(), {left + (wide * 0.5f), layout_.missing_y},
                 text_style(label, kStyle.label.color, ui::Digits::Tabular));
        put_coin({left + total - (icon * 0.5f), layout_.missing_y}, icon, coin_style(s));
    }
}

void ShopScreen::swatches(const ShopCard& card, Vec2 center, f32 alpha) noexcept {
    const MenuStyle::Swatch& swatch = kShop.swatch;
    const f32                s      = layout_.scale;
    const f32                d      = swatch.size * s;
    const f32                gap    = swatch.gap * s;
    for (usize i = 0; i < card.colors.size(); ++i) {
        const f32 x = center.x + ((static_cast<f32>(i) - 1.0f) * (d + gap));
        put_box(centred({x, center.y}, {d, d}),
                ui::faded(
                    ui::BoxStyle{
                        .top    = ui::rgba(card.colors.at(i)),
                        .bottom = ui::rgba(card.colors.at(i)),
                        .radius = d * 0.5f,
                        .outline =
                            {
                                .width = swatch.outline * s,
                                .color = ui::rgba(kUiStyle.pause.outline.color),
                            },
                    },
                    alpha));
    }
}

f32 ShopScreen::strip_scroll() const noexcept {
    return layout_.fixed ? last_card() * 0.5f : scroll_;
}

void ShopScreen::draw_cards() noexcept {
    const f32 cx     = layout_.strip.center().x;
    const f32 half   = layout_.strip.size().x * 0.5f;
    const f32 scroll = strip_scroll();
    for (usize i = 0; i < frame_.cards.size(); ++i) {
        const f32 centre = cx + ((static_cast<f32>(i) - scroll) * layout_.step);
        // Fading out at the strip's ends: gone when half out of it.
        const f32 shown = layout_.fixed
                              ? 1.0f
                              : saturate((half - std::abs(centre - cx)) / (layout_.card.x * 0.5f));
        if (shown > 0.01f) {
            draw_card(i, centre, shown);
        }
    }
}

void ShopScreen::draw_card(usize index, f32 centre, f32 alpha) noexcept {
    const f32              s      = layout_.scale;
    const MenuStyle::Card& look   = kShop.card;
    const ShopCard&        card   = frame_.cards[index];
    const bool             chosen = index == looked_;
    const f32              grow   = chosen ? look.selected.grow : 1.0f;
    const Vec2             size   = layout_.card * grow;
    const Rect             rect   = centred({centre, layout_.strip.center().y}, size);
    ui::BoxStyle           box    = panel(s);
    box.radius                    = look.radius * s;
    if (chosen) {
        box.border = {.width = look.selected.border * s, .color = ui::rgba(look.selected.color)};
    }
    put_box(rect, ui::faded(box, alpha));

    const f32 pad = look.padding * s * grow;
    swatches(card, {centre, rect.min.y + pad + (kShop.swatch.size * s * 0.5f)}, alpha);
    const f32 name =
        fitted_size(font_, card.name, kShop.name.size * s, size.x - (2.0f * look.padding * s));
    // A craft not bought (C33 T5): its liveries locked, the first coming
    // with it.
    const bool shut = locked();
    put_text(card.name, {centre, rect.center().y + (2.0f * s)}, ui::faded(text_style(name), alpha));

    const f32  status = kShop.status.size * s;
    const Vec2 at{
        centre,
        rect.max.y - (look.padding * s) - (status * font_.metrics().cap_height * 0.5f),
    };
    const auto word = [&](std::string_view text, u32 color) {
        const f32 fitted = fitted_size(font_, text, status * 0.85f, size.x - (look.padding * s));
        put_text(text, at, ui::faded(text_style(fitted, color), alpha));
    };
    if (shut && card.price == 0) {
        word(kShop.crafts.included, kStyle.label.color);
    } else if (shut) {
        const f32 lock = status * 0.95f;
        padlock(at, lock, alpha);
    } else if (index == frame_.worn) {
        word(kShop.status.equipped, kShop.status.equipped_color);
    } else if (card.owned) {
        word(kShop.status.owned, kStyle.label.color);
    } else {
        const TextLine price = text_line("{}", card.price);
        const f32      dim   = frame_.balance < card.price ? kShop.status.poor : 1.0f;
        priced(price.view(), at, status, status, alpha * dim);
    }
}

void ShopScreen::draw_detail() noexcept {
    const ShopCard& card = frame_.cards[looked_];
    put_title(card.name, layout_.detail, layout_.detail_size, 1.0f, ui::Digits::Proportional, 0.0f);
    put_text(card.tier_name, layout_.tier,
             text_style(kShop.detail.tier * layout_.scale, tier_color(card.tier)));
}

void ShopScreen::draw_confirm(f32 time) noexcept {
    const f32      s     = layout_.scale;
    const Presence look  = presence(time, 0.0f, 1e9f, {.slide = kStyle.transition.slide * s});
    const f32      alpha = look.alpha;
    const f32      dy    = look.dy;
    // A craft not bought comes with its first livery: its colours (C33).
    const ShopCard* card = bonuses_ ? nullptr : &frame_.cards[locked() ? 0 : looked_];
    batch_.box({.min = {}, .max = size_}, ui::faded(veil(), alpha * alpha_));
    const Rect panel_rect = moved(layout_.confirm, dy);
    const f32  title      = kStyle.title.size * s * 0.85f;
    put_title(kShop.confirm.title, {panel_rect.center().x, panel_rect.min.y - (title * 0.6f)},
              title, alpha);
    put_box(panel_rect, ui::faded(panel(s), alpha));

    const f32      pad   = kStyle.panel.padding * s;
    const f32      line  = tuning_.confirm_gap * s;
    const f32      name  = tuning_.confirm_name * s;
    const f32      cx    = panel_rect.center().x;
    const TextLine after = text_line("{}{}", kShop.confirm.after, frame_.balance);
    const f32      label =
        fitted_size(font_, after.view(), kStyle.label.size * s,
                    panel_rect.size().x - 2.0f * pad - 29.0f * s, ui::Digits::Tabular);
    f32 y = panel_rect.min.y + pad + (name * 0.45f);
    // A craft not owned yet is what is bought (C33).
    const TextLine upgrade = carpet_selected() ? text_line("1 Hoverboard")
                                               : text_line("{} · Niveau {}", kNames.at(selected_),
                                                           frame_.bonuses.at(selected_).level + 1);
    std::string_view what  = upgrade.view();
    if (card != nullptr) {
        what = locked() ? frame_.crafts[frame_.craft].name : card->name;
    }
    const u64 cost = bonuses_ ? bonus_price() : price_of(*card);
    put_text(
        what, {cx, y},
        ui::faded(text_style(fitted_size(font_, what, name, panel_rect.size().x - (2.0f * pad))),
                  alpha));
    y += (name * 0.55f) + line + (kShop.swatch.size * s * 0.5f);
    if (bonuses_) {
        const auto change = carpet_selected() ? text_line("{} en stock", frame_.carpets)
                                              : duration_text(frame_.bonuses.at(selected_));
        const f32  size =
            fitted_size(font_, change.view(), 22.0f * s, panel_rect.size().x - 2.0f * pad);
        put_text(change.view(), {cx, y},
                 ui::faded(text_style(size, kShop.status.equipped_color), alpha));
    } else {
        swatches(*card, {cx, y}, alpha);
    }
    y += (kShop.swatch.size * s * 0.5f) + line + (label * 0.5f);
    const TextLine remaining =
        text_line("{}{}", kShop.confirm.after, frame_.balance >= cost ? frame_.balance - cost : 0);
    const f32 icon  = label * 1.05f;
    const f32 wide  = ui::measure(font_, remaining.view(), label, ui::Digits::Tabular);
    const f32 total = wide + (kMissingGap * s) + icon;
    put_text(remaining.view(), {cx - (total * 0.5f) + (wide * 0.5f), y},
             ui::faded(text_style(label, kStyle.label.color, ui::Digits::Tabular), alpha));
    put_coin({cx + (total * 0.5f) - (icon * 0.5f), y}, icon, ui::faded(coin_style(s), alpha));

    const f32      size  = kShop.action.size * s * 0.85f;
    const Rect     no    = moved(layout_.confirm_no, dy);
    const Rect     yes   = moved(layout_.confirm_yes, dy);
    const TextLine price = text_line("{}", cost);
    wide_button(no, kStyle.button.colors.violet, kShop.confirm.no, false,
                fitted_size(font_, kShop.confirm.no, size, no.size().x - (16.0f * s)),
                buttons_.held(kNo), alpha, 1.0f);
    wide_button(yes, kStyle.button.colors.green, price.view(), true, size, buttons_.held(kYes),
                alpha, 1.0f);
}

} // namespace g2t::view
