#pragma once

#include <g2t/anim/tween.hpp>
#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/buttons.hpp>
#include <g2t/ui/font.hpp>
#include <g2t/ui/layout.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/title_camera.hpp>
#include <g2t/view/ui_bricks.hpp>
#include <g2t/world/power_ups.hpp>

#include <array>
#include <optional>
#include <span>
#include <string_view>

namespace g2t::view {

// A livery's tier (C15 decision 3): the colour of its name under the plane.
enum class ShopTier : u8 { Free, Common, Fine, Rare };

// A card of the shop: a livery as the screen shows it. The app builds them
// from the catalog and the profile (progress::Livery, progress::owns): the
// view never reads the progression. The texts must outlive the frame.
struct ShopCard {
    std::string_view   name;
    std::string_view   tier_name; // « Commune »…
    ShopTier           tier  = ShopTier::Free;
    u64                price = 0;
    std::array<u32, 3> colors{}; // 0xRRGGBB: main, accent, body
    bool               owned = false;
};

// A craft of the hangar's row (C33): its name, its price, whether the
// player owns it. The text must outlive the frame.
struct ShopCraft {
    std::string_view name;
    u64              price = 0;
    bool             owned = false;
};

// In world::PowerUp order. A zero price means the final level.
struct ShopBonus {
    u32 level        = 1;
    u64 price        = 0;
    u32 seconds      = 0;
    u32 next_seconds = 0;
};

struct UpgradeOrder {
    world::PowerUp power_up;
    u32            target;
};

// What the shop shows this frame.
struct ShopFrame {
    u64                       balance = 0;
    std::span<const ShopCard> cards; // the liveries of the craft shown
    // The card of the livery the plane wears; none (past the cards) on a
    // craft not flown.
    usize worn = 0;
    // The hangar's crafts (C33), the row over the plane (none: no row), and
    // the one shown on the deck, whose liveries the cards are. Until it is
    // owned, the action buys it (its price, decision 7).
    std::span<const ShopCraft> crafts;
    usize                      craft = 0;
    // The livery looked at is not on the GPU yet: the plane keeps the one
    // before, « Chargement… » shows.
    bool loading = false;
    // Its model could not be read (a file missing, a download that failed):
    // the plane keeps the one before, « Indisponible » shows. It can still
    // be bought (C15 T6).
    bool                                        unavailable = false;
    std::array<ShopBonus, world::kPowerUpCount> bonuses{};
    // Consumables have a stock, never an upgrade level.
    u64  carpets         = 0;
    u32  carpet_price    = 0;
    bool carpet_writable = true;
};

// What an input event did to the shop.
struct ShopInput {
    bool                      claimed = false;
    std::optional<FlowIntent> intent; // « Retour », Escape
    // A card the player owns was looked at: wear it (decision 9).
    std::optional<usize> wear;
    // The purchase was confirmed: buy this card's livery (or the craft
    // shown, not owned yet: C33), then wear it.
    std::optional<usize> buy;
    // A craft of the row was chosen (C33): show it, fly it if owned.
    std::optional<usize>        craft;
    std::optional<UpgradeOrder> upgrade;
    bool                        buy_carpet = false;
};

// The shop's layout and gestures as the gallery's mock-up has them
// (drawShop and its handlers, tools/gallery/menus.js and interface.js): what
// is not a charter value. Lengths in charter points (× the layout scale).
struct ShopTuning {
    // On a wide screen: the column's centre and width (shares of the safe
    // width); the craft's room right of it.
    f32 landscape_column_x     = 0.27f;
    f32 landscape_column_width = 0.5f;
    // The cards all shown, fixed, when they fit shrunk to no less than
    // this (C33 T5: a craft's three); more scroll at their size.
    f32 min_fit = 0.75f;
    // A finger drawn sideways this far across the craft's room chooses the
    // next or the previous craft (C33 T5).
    f32 swipe = 40.0f;
    // A drag on the strip slides it past this many points (a shorter one is
    // a touch on a card); the strip glides to where it goes at this rate
    // (1 - e^(-rate·dt) of the way a frame).
    f32 drag_slop  = 8.0f;
    f32 glide_rate = 12.0f;
    // « Chargement… » pulses: its opacity 1 - pulse·(1 - sin)/2, a period.
    f32 loading_pulse  = 0.35f;
    f32 loading_period = 0.9f;
    // The purchase's card: the livery's name, the gaps between its lines.
    f32 confirm_name = 30.0f;
    f32 confirm_gap  = 12.0f;
    // Points around a button that still press it (HudTuning::touch_slop).
    f32 touch_slop = 6.0f;
    // It arrives this long after the screen changed: as the camera ends
    // its glide to the hangar (HangarCameraSettings::glide, C15).
    f32 enter = 0.6f * static_cast<f32>(HangarCameraSettings{}.glide);
};

// Where the shop's parts are, in points, at rest.
struct ShopLayout {
    f32                                    scale = 1.0f;
    bool                                   wide  = false;
    Rect                                   balance{}; // the coins' pill, top right
    f32                                    balance_size = 0.0f;
    Rect                                   craft_tab{};
    Rect                                   bonus_tab{};
    Vec2                                   bonus_title{};
    f32                                    bonus_title_size = 0.0f;
    Rect                                   bonus_panel{};
    std::array<Rect, world::kPowerUpCount> bonus_rows{};
    std::array<Rect, world::kPowerUpCount> bonus_faces{};
    std::array<Rect, world::kPowerUpCount> bonus_gauges{};
    Rect                                   carpet_row{};
    Rect                                   bonus_detail{};
    // The craft (C33 T5, a carousel; none with a single craft): its name
    // over its room, the chip of its price beside it while it is not
    // bought, a dot per craft under them, an arrow each side of the room.
    Vec2 craft{};
    f32  craft_size = 0.0f;
    Rect chip{};
    Vec2 dots{}; // their row's centre
    Rect previous{};
    Rect next{};
    // Where the craft is shown, whole: between the craft's name and the
    // livery's upright, right of the column on a wide screen.
    Rect room{};
    Rect back{}; // « Retour »
    Rect back_touch{};
    Rect action{}; // the price, greyed, or « Équipée »
    Rect action_touch{};
    f32  missing_y = 0.0f; // « Il manque N » over the action
    Rect strip{};          // the cards' row, at rest size
    Vec2 card{};           // a card's size at rest
    f32  step  = 0.0f;     // from one card's centre to the next
    bool fixed = false;    // all the cards shown, the strip still (min_fit)
    Vec2 detail{};         // the livery's name, centred
    f32  detail_size = 0.0f;
    Vec2 tier{};    // its tier under it
    Rect loading{}; // « Chargement… », or « Indisponible »
    // The purchase's question.
    Rect confirm{};
    Rect confirm_no{};
    Rect confirm_yes{};
};

// The shop (C15 T5, decisions 6 to 9; the gallery's validated mock-up,
// drawShop), opened by the title's « Hangar » over the hangar's scene (the
// camera glides there: CameraShot::Hangar): the tabs and the balance in
// the top bar; the craft (C33 T5) like a carousel: its name, its price
// while it is not bought, a dot per craft, an arrow each side of it (or a
// finger drawn sideways across it, or up and down); the livery looked at,
// its name and tier, a strip of cards scrolled sideways (a drag, the
// wheel, the arrows; the card looked at in the middle, grown; all of them
// still when they fit), « Retour » and the action: the price to buy
// (green), greyed with what is missing, or « Équipée »; a craft not bought
// is bought first, the action naming it, its cards locked. A touch on a
// card looks at it, and wears it if owned. Buying asks first (« Acheter ? »
// under a veil, the balance after it); Enter buys, Escape cancels or
// leaves. Upright, a column, the craft between its name and the livery's;
// on a wide screen the livery's column on the left, the craft on the
// right. It arrives as the camera ends its glide to the hangar and leaves
// as it glides back (C15). Never allocates.
//
//     const view::ShopInput touch = shop.feed(event);   // wear, buy, craft: the app's
//     shop.update(flow.screen(), flow.previous(), frame, dt, flow.shop_entry());
//     shop.build(screen);
//     context.plane_room = shop.plane_room();             // the camera
//     shown livery = frame.cards[shop.looked()]           // if it is there
class ShopScreen {
public:
    explicit ShopScreen(ui::Font font, const ShopTuning& tuning = {});

    [[nodiscard]] ShopInput feed(const input::Event& event) noexcept;
    // The screens and what the shop shows this frame; `dt` (s, real time)
    // glides the strip. Each visit starts on the livery worn. `frame`'s
    // cards are kept until the next update.
    void update(GameScreen screen, GameScreen previous, const ShopFrame& frame, f32 dt,
                ShopTab entry = ShopTab::Craft) noexcept;
    // Lays the screen out and fills the batch (empty unless the shop is up).
    void build(const ui::Screen& screen) noexcept;

    // The card looked at (the plane wears its livery when it is there),
    // among those of the craft shown (C33: `craft()`, the frame's).
    [[nodiscard]] usize looked() const noexcept { return looked_; }
    [[nodiscard]] usize craft() const noexcept { return craft_; }
    [[nodiscard]] bool  bonuses() const noexcept { return bonuses_; }
    [[nodiscard]] usize selected_bonus() const noexcept { return selected_; }
    // The purchase's question is up.
    [[nodiscard]] bool confirming() const noexcept { return confirm_.has_value(); }
    // The card in the strip's middle (a fractional index while it glides).
    [[nodiscard]] f32 scroll() const noexcept { return scroll_; }

    [[nodiscard]] const ui::Batch&  batch() const noexcept { return batch_; }
    [[nodiscard]] const ShopLayout& layout() const noexcept { return layout_; }
    // The craft's room as a share of the screen (y down), for the camera
    // (view::FrameContext::plane_room); none before the first build.
    [[nodiscard]] std::optional<Rect> plane_room() const noexcept;

private:
    // A finger (or the mouse) on the craft's room (C33 T5).
    struct Swipe {
        input::PointerKind kind    = input::PointerKind::Touch;
        input::PointerId   pointer = 0;
        f32                x       = 0.0f; // points, where it went down
    };
    // A finger (or the mouse) on the strip.
    struct Drag {
        input::PointerKind kind    = input::PointerKind::Touch;
        input::PointerId   pointer = 0;
        f32                x       = 0.0f; // points, where it went down
        f32                scroll  = 0.0f; // the strip's then
        bool               sliding = false;
    };

    [[nodiscard]] bool       up() const noexcept { return clock_.screen == GameScreen::Shop; }
    [[nodiscard]] ShopLayout layout_on(const ui::Screen& screen) const noexcept;
    [[nodiscard]] ShopInput  look_at(usize card) noexcept;
    // Asks before buying the card looked at, if it can be bought.
    void                    ask() noexcept;
    [[nodiscard]] ShopInput confirm() noexcept;
    [[nodiscard]] ShopInput pointer_event(const input::Event&     event,
                                          const ui::ButtonResult& result) noexcept;
    void                    change_tab(bool bonuses) noexcept;
    void                    move_bonus(bool down) noexcept;
    void                    update_bonus(const ShopFrame& frame, f32 dt) noexcept;
    [[nodiscard]] bool      carpet_selected() const noexcept {
        return selected_ == world::kPowerUpCount;
    }
    [[nodiscard]] u64       bonus_price() const noexcept;
    [[nodiscard]] bool      can_buy_bonus() const noexcept;
    void                    draw_tabs() noexcept;
    void                    draw_bonus_gauge(usize i) noexcept;
    void                    draw_bonus_row(usize i) noexcept;
    void                    draw_carpet_row() noexcept;
    void                    draw_bonuses() noexcept;
    void                    draw_aircraft() noexcept;
    void                    lay_out_bonuses(ShopLayout& layout, const Rect& area) const noexcept;
    [[nodiscard]] ShopInput key(input::Key key) noexcept;
    [[nodiscard]] ShopInput drag(const input::Event& event) noexcept;
    [[nodiscard]] ShopInput swipe(const input::Event& event) noexcept;
    // The card in the strip's middle as drawn: still when they all show.
    [[nodiscard]] f32 strip_scroll() const noexcept;
    [[nodiscard]] f32 last_card() const noexcept;
    // The craft shown is not owned yet (C33): the action buys it.
    [[nodiscard]] bool locked() const noexcept;
    // What the action costs for `card`: the craft's price while locked.
    [[nodiscard]] u64 price_of(const ShopCard& card) const noexcept;
    // Another craft of the row (C33), if there is one.
    [[nodiscard]] ShopInput choose_craft(usize craft) const noexcept;
    void                    draw_crafts() noexcept;
    // The carousel's arrows' buttons (C33 T5).
    void add_arrows(const ui::Screen& screen) noexcept;
    // A padlock (C33 T5), `size` points tall.
    void padlock(Vec2 center, f32 size, f32 alpha) noexcept;
    void draw_cards() noexcept;
    void draw_card(usize index, f32 centre, f32 alpha) noexcept;
    void draw_action() noexcept;
    void draw_detail() noexcept;
    // The purchase's question, `time` seconds after it popped up.
    void draw_confirm(f32 time) noexcept;
    void swatches(const ShopCard& card, Vec2 center, f32 alpha) noexcept;
    // A wide button lit like the square ones: our coin (if `coin`) then
    // `text`, centred.
    // `alpha` fades it all, `content` its coin and text more.
    void wide_button(const Rect& rect, const MenuStyle::Face& face, std::string_view text,
                     bool coin, f32 size, bool held, f32 alpha, f32 content) noexcept;
    // The screen's parts as it comes and goes: moved and faded by its
    // presence (alpha_, dy_).
    void put_box(const Rect& rect, const ui::BoxStyle& style) noexcept;
    void put_coin(Vec2 center, f32 diameter, const ui::CoinStyle& style) noexcept;
    void put_text(std::string_view line, Vec2 center, const ui::TextStyle& style) noexcept;
    void put_title(std::string_view line, Vec2 center, f32 size, f32 alpha,
                   ui::Digits digits = ui::Digits::Proportional,
                   f32        tilt   = kMenuStyle.title.tilt) noexcept;
    // Our coin, then a number, centred on `center`.
    void priced(std::string_view text, Vec2 center, f32 size, f32 icon, f32 alpha) noexcept;

    ui::Font             font_;
    ShopTuning           tuning_;
    ScreenClock          clock_;
    ShopFrame            frame_;
    bool                 bonuses_  = false;
    usize                selected_ = 0;
    anim::Tween<f32>     glow_{};
    usize                looked_ = 0;
    usize                craft_  = 0;    // the frame's craft last seen (C33)
    f32                  scroll_ = 0.0f; // shown
    f32                  target_ = 0.0f; // where it goes
    std::optional<Drag>  drag_;
    std::optional<Swipe> swipe_;
    std::optional<f32>   confirm_; // seconds since the question popped up
    f32                  pulse_ = 0.0f;
    f32                  alpha_ = 1.0f; // its presence this frame
    f32                  dy_    = 0.0f;
    Vec2                 size_{}; // the screen's, in points, for the touches
    ShopLayout           layout_;
    ui::Batch            batch_;
    ui::Buttons          buttons_;
};

} // namespace g2t::view
