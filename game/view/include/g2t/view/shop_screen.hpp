#pragma once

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
    bool unavailable = false;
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
    std::optional<usize> craft;
};

// The shop's layout and gestures as the gallery's mock-up has them
// (drawShop and its handlers, tools/gallery/menus.js and interface.js): what
// is not a charter value. Lengths in charter points (× the layout scale).
struct ShopTuning {
    // On a wide screen: the column's centre and width (shares of the safe
    // width), the livery's name and tier under the plane (its centre, its
    // widest).
    f32 landscape_column_x     = 0.3f;
    f32 landscape_column_width = 0.56f;
    f32 landscape_detail_x     = 0.78f;
    f32 landscape_detail_width = 0.36f;
    // Upright, the title this far under the balance.
    f32 title_gap = 10.0f;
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
    f32  scale = 1.0f;
    bool wide  = false;
    Rect balance{}; // the coins' pill, top right
    f32  balance_size = 0.0f;
    Vec2 title{}; // the centre of « Hangar »'s capitals
    f32  title_size = 0.0f;
    // Under the title: the row of crafts (C33, one pill each); the plane's
    // room starts under it.
    static constexpr usize       kMaxCrafts = 8;
    std::array<Rect, kMaxCrafts> crafts{};
    f32                          craft_size  = 0.0f; // their names'
    f32                          below_title = 0.0f;
    Rect                         back{}; // « Retour »
    Rect                         back_touch{};
    Rect                         action{}; // the price, greyed, or « Équipée »
    Rect                         action_touch{};
    f32                          missing_y = 0.0f; // « Il manque N » over the action
    Rect                         strip{};          // the cards' row, at rest size
    Vec2                         card{};           // a card's size at rest
    f32                          step = 0.0f;      // from one card's centre to the next
    Vec2                         detail{};         // the livery's name, centred
    f32                          detail_size = 0.0f;
    Vec2                         tier{};    // its tier under it
    Rect                         loading{}; // « Chargement… », or « Indisponible »
    // Where the plane's centre goes, a share of the screen's height (an
    // upright screen, view::FrameContext::plane_at); none on a wide screen
    // (the camera's shift puts it right of the column).
    std::optional<f32> plane_at;
    // The purchase's question.
    Rect confirm{};
    Rect confirm_no{};
    Rect confirm_yes{};
};

// The shop (C15 T5, decisions 6 to 9; the gallery's validated mock-up,
// drawShop), opened by the title's « Hangar » over the hangar's scene (the
// camera glides there: CameraShot::Hangar): the balance at the top right,
// « Hangar », the plane wearing the livery looked at, its name and tier, a
// strip of cards scrolled sideways (a drag, the wheel, the arrows; the
// card looked at in the middle, grown), « Retour » and the action: the
// price to buy (green), greyed with what is missing, or « Équipée ». A
// touch on a card looks at it, and wears it if owned. Buying asks first
// (« Acheter ? » under a veil, the balance after it); Enter buys, Escape
// cancels or leaves. Upright, a column, the plane between the title and
// the cards; on a wide screen the column on the left, the plane on the
// right with its name under it. It arrives as the camera ends its glide to
// the hangar and leaves as it glides back (C15). Never allocates.
//
//     const view::ShopInput touch = shop.feed(event);   // wear, buy: the app's
//     shop.update(flow.screen(), flow.previous(), frame, dt);
//     shop.build(screen);
//     context.plane_at = shop.layout().plane_at;          // the camera
//     shown livery = frame.cards[shop.looked()]           // if it is there
class ShopScreen {
public:
    explicit ShopScreen(ui::Font font, const ShopTuning& tuning = {});

    [[nodiscard]] ShopInput feed(const input::Event& event) noexcept;
    // The screens and what the shop shows this frame; `dt` (s, real time)
    // glides the strip. Each visit starts on the livery worn. `frame`'s
    // cards are kept until the next update.
    void update(GameScreen screen, GameScreen previous, const ShopFrame& frame, f32 dt) noexcept;
    // Lays the screen out and fills the batch (empty unless the shop is up).
    void build(const ui::Screen& screen) noexcept;

    // The card looked at (the plane wears its livery when it is there),
    // among those of the craft shown (C33: `craft()`, the frame's).
    [[nodiscard]] usize looked() const noexcept { return looked_; }
    [[nodiscard]] usize craft() const noexcept { return craft_; }
    // The purchase's question is up.
    [[nodiscard]] bool confirming() const noexcept { return confirm_.has_value(); }
    // The card in the strip's middle (a fractional index while it glides).
    [[nodiscard]] f32 scroll() const noexcept { return scroll_; }

    [[nodiscard]] const ui::Batch&  batch() const noexcept { return batch_; }
    [[nodiscard]] const ShopLayout& layout() const noexcept { return layout_; }

private:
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
    [[nodiscard]] ShopInput key(input::Key key) noexcept;
    [[nodiscard]] ShopInput drag(const input::Event& event) noexcept;
    [[nodiscard]] f32       last_card() const noexcept;
    // The craft shown is not owned yet (C33): the action buys it.
    [[nodiscard]] bool locked() const noexcept;
    // What the action costs for `card`: the craft's price while locked.
    [[nodiscard]] u64 price_of(const ShopCard& card) const noexcept;
    // Another craft of the row (C33), if there is one.
    [[nodiscard]] ShopInput choose_craft(usize craft) const noexcept;
    void                    draw_crafts() noexcept;
    void                    draw_cards() noexcept;
    void                    draw_card(usize index, f32 centre, f32 alpha) noexcept;
    void                    draw_action() noexcept;
    void                    draw_detail() noexcept;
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

    ui::Font            font_;
    ShopTuning          tuning_;
    ScreenClock         clock_;
    ShopFrame           frame_;
    usize               looked_ = 0;
    usize               craft_  = 0;    // the frame's craft last seen (C33)
    f32                 scroll_ = 0.0f; // shown
    f32                 target_ = 0.0f; // where it goes
    std::optional<Drag> drag_;
    std::optional<f32>  confirm_; // seconds since the question popped up
    f32                 pulse_ = 0.0f;
    f32                 alpha_ = 1.0f; // its presence this frame
    f32                 dy_    = 0.0f;
    Vec2                size_{}; // the screen's, in points, for the touches
    ShopLayout          layout_;
    ui::Batch           batch_;
    ui::Buttons         buttons_;
};

} // namespace g2t::view
