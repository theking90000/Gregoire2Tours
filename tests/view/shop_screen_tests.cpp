#include <g2t/platform/display.hpp>
#include <g2t/view/shop_screen.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/shop_data.hpp>
#include <support/ui_data.hpp>

#include <array>
#include <memory>
#include <string_view>
#include <vector>

using namespace g2t;
using input::EventType;
using input::Key;
using view::GameScreen;

namespace {

// A phone of `points` at three pixels a point, its safe area the margins
// in points (as title_screen_tests.cpp).
[[nodiscard]] ui::Screen phone(Vec2 points, platform::SafeArea margins) {
    constexpr f32            kPixels     = 3.0f;
    const Vec2               framebuffer = points * kPixels;
    const platform::SafeArea pixels{
        .top    = margins.top * kPixels,
        .right  = margins.right * kPixels,
        .bottom = margins.bottom * kPixels,
        .left   = margins.left * kPixels,
    };
    return ui::Screen::of(framebuffer, kPixels, platform::normalized_safe_rect(pixels, framebuffer),
                          view::kUiStyle.scale);
}

const ui::Screen portrait = phone({393.0f, 852.0f}, {.top = 59.0f, .bottom = 34.0f});
const ui::Screen landscape =
    phone({852.0f, 393.0f}, {.right = 59.0f, .bottom = 21.0f, .left = 59.0f});
const ui::Screen small_phone = phone({320.0f, 568.0f}, {.top = 20.0f});
const ui::Screen desktop     = phone({1280.0f, 720.0f}, {});

[[nodiscard]] bool inside(const Rect& inner, const Rect& outer) {
    return inner.min.x >= outer.min.x - 1e-3f && inner.min.y >= outer.min.y - 1e-3f &&
           inner.max.x <= outer.max.x + 1e-3f && inner.max.y <= outer.max.y + 1e-3f;
}

// The game's liveries (assets/liveries.json), as the app shows them:
// Aerolis free, Pivoine bought, the others for sale (Altivo 400, …,
// Obsidia and Dorane 3 500).
[[nodiscard]] view::ShopTier tier_of(std::string_view tier) {
    if (tier == "common") {
        return view::ShopTier::Common;
    }
    if (tier == "fine") {
        return view::ShopTier::Fine;
    }
    return tier == "rare" ? view::ShopTier::Rare : view::ShopTier::Free;
}

// Built on first use, inside a test (the catalog is read with checks).
[[nodiscard]] const std::vector<view::ShopCard>& game_cards() {
    static const std::vector<view::ShopCard> made = [] {
        std::vector<view::ShopCard> cards;
        for (const progress::Livery& livery : testing::game_liveries().liveries()) {
            cards.push_back({
                .name      = livery.name,
                .tier_name = livery.tier_name,
                .tier      = tier_of(livery.tier),
                .price     = livery.price,
                .colors    = livery.colors,
                .owned     = livery.price == 0 || livery.id == "pivoine",
            });
        }
        return cards;
    }();
    return made;
}

[[nodiscard]] view::ShopFrame frame(u64 balance, usize worn = 0, bool loading = false) {
    return {
        .balance     = balance,
        .cards       = game_cards(),
        .worn        = worn,
        .crafts      = {},
        .craft       = 0,
        .loading     = loading,
        .unavailable = false,
    };
}

// The shop on `screen`, opened `time` seconds ago.
[[nodiscard]] std::unique_ptr<view::ShopScreen>
opened(const ui::Screen& screen, const view::ShopFrame& shown, f32 time = 2.0f) {
    auto shop = std::make_unique<view::ShopScreen>(testing::game_font().font);
    shop->update(GameScreen::Shop, GameScreen::Title, shown, 0.0f);
    shop->update(GameScreen::Shop, GameScreen::Title, shown, time);
    shop->build(screen);
    return shop;
}

[[nodiscard]] input::Event touch(const ui::Screen& screen, EventType type, Vec2 points) {
    return {
        .type     = type,
        .kind     = input::PointerKind::Touch,
        .pointer  = 1,
        .position = points * Vec2{1.0f / screen.size.x, 1.0f / screen.size.y},
        .screen   = screen.size,
    };
}

[[nodiscard]] input::Event press(Key key) {
    return {.type = EventType::KeyDown, .key = key};
}

// A touch down and up at `points`: what the up did.
view::ShopInput tap(view::ShopScreen& shop, const ui::Screen& screen, Vec2 points) {
    static_cast<void>(shop.feed(touch(screen, EventType::PointerDown, points)));
    return shop.feed(touch(screen, EventType::PointerUp, points));
}

// A few frames for the strip to glide, then laid out again.
void settle(view::ShopScreen& shop, const ui::Screen& screen, const view::ShopFrame& shown) {
    for (int i = 0; i < 60; ++i) {
        shop.update(GameScreen::Shop, GameScreen::Title, shown, 1.0f / 60.0f);
    }
    shop.build(screen);
}

} // namespace

TEST_CASE("shop: its parts in the safe area, the cards over the action, the plane's room upright") {
    for (const ui::Screen& screen : {portrait, landscape, small_phone, desktop}) {
        const auto              shop   = opened(screen, frame(2350));
        const view::ShopLayout& layout = shop->layout();
        CAPTURE(screen.size.x);
        CHECK(inside(layout.balance, screen.safe));
        CHECK(inside(layout.back_touch, screen.safe));
        CHECK(inside(layout.action, screen.safe));
        CHECK(inside(layout.strip, screen.safe));
        CHECK(layout.back.max.x < layout.action.min.x); // « Retour », then the action
        CHECK(layout.strip.max.y < layout.missing_y);
        CHECK(layout.missing_y < layout.action.min.y);
        CHECK(layout.back.size().x >= 44.0f); // the charter's smallest button
        CHECK(layout.action.size().y >= 44.0f);
        // The tabs in the top bar, beside the balance (C33 T5); the
        // livery's name over the strip.
        CHECK(layout.craft_tab.center().y == doctest::Approx(layout.balance.center().y));
        CHECK(layout.detail.y < layout.strip.min.y);
        CHECK(inside(layout.room, screen.safe));
        CHECK(layout.room.min.y >= layout.balance.max.y);
        if (screen.size.x > screen.size.y) {
            // The livery's column on the left; the craft on the right.
            CHECK(layout.strip.max.x <= screen.size.x * 0.65f);
            CHECK(layout.room.min.x > layout.strip.max.x);
            CHECK(layout.craft_tab.center().x > layout.room.min.x);
            CHECK(layout.detail.y - (layout.detail_size * 0.5f) > screen.safe.min.y);
        } else {
            // The craft between the top bar and the livery's name.
            CHECK(layout.craft_tab.center().x < layout.balance.min.x);
            CHECK(layout.room.max.y < layout.detail.y);
            CHECK(layout.room.size().y > screen.size.y * 0.2f);
        }
        const std::optional<Rect> room = shop->plane_room();
        REQUIRE(room.has_value());
        CHECK(room.value_or(Rect{}).min.x >= 0.0f);
        CHECK(room.value_or(Rect{}).max.y <= 1.0f);
        CHECK_FALSE(shop->batch().quads().empty());
        CHECK(shop->batch().dropped() == 0);
    }
}

TEST_CASE("shop: it arrives as the camera ends its glide, and leaves as it glides back (C15)") {
    const view::ShopTuning tuning{};
    // Not yet there early in the glide; its buttons only once it is.
    auto early = opened(portrait, frame(2350), tuning.enter * 0.5f);
    CHECK(early->batch().quads().empty());
    CHECK_FALSE(tap(*early, portrait, early->layout().back.center()).intent);
    CHECK(tuning.enter > 0.4f * static_cast<f32>(view::HangarCameraSettings{}.glide));
    CHECK(tuning.enter < static_cast<f32>(view::HangarCameraSettings{}.glide));
    // Arriving: drawn, moved, faded.
    const auto  coming = opened(portrait, frame(2350), tuning.enter + 0.05f);
    const auto  there  = opened(portrait, frame(2350));
    const usize quads  = there->batch().quads().size();
    CHECK(coming->batch().quads().size() == quads);
    CHECK(coming->batch().quads().front().rect.min.y != there->batch().quads().front().rect.min.y);
    // Leaving with the camera, then gone.
    auto leaving = opened(portrait, frame(2350));
    leaving->update(GameScreen::Title, GameScreen::Shop, frame(2350), 0.0f);
    leaving->update(GameScreen::Title, GameScreen::Shop, frame(2350), 0.05f);
    leaving->build(portrait);
    CHECK(leaving->batch().quads().size() == quads);
    leaving->update(GameScreen::Title, GameScreen::Shop, frame(2350), 1.0f);
    leaving->build(portrait);
    CHECK(leaving->batch().quads().empty());
}

TEST_CASE("shop: nothing acts before it is there but Escape, which turns back (C15)") {
    const view::ShopTuning tuning{};
    auto                   shop = opened(portrait, frame(2350), tuning.enter * 0.5f);
    shop->build(portrait);
    const view::ShopLayout& layout = shop->layout();
    // A touch on a card (unseen yet), the arrows, Enter: taken, nothing done.
    const view::ShopInput card =
        tap(*shop, portrait, {layout.strip.center().x + layout.step, layout.strip.center().y});
    CHECK(card.claimed);
    CHECK_FALSE(card.wear);
    CHECK(shop->looked() == 0);
    for (const Key key : {Key::Right, Key::Down, Key::Enter, Key::Space}) {
        const view::ShopInput pressed = shop->feed(press(key));
        CHECK(pressed.claimed); // not left to the screens (Enter would leave)
        CHECK_FALSE(pressed.intent);
        CHECK_FALSE(pressed.wear);
    }
    CHECK(shop->looked() == 0);
    CHECK_FALSE(shop->confirming());
    const input::Event wheel{.type = EventType::Scroll, .scroll = {0.0f, -2.0f}};
    CHECK(shop->feed(wheel).claimed);
    settle(*shop, portrait, frame(2350));
    CHECK(shop->scroll() == doctest::Approx(0.0f));
    // Escape turns the camera back.
    auto early = opened(portrait, frame(2350), tuning.enter * 0.5f);
    CHECK(early->feed(press(Key::Escape)).intent == view::FlowIntent::Back);
}

TEST_CASE("shop: a trackpad's small steps leave the strip on a card") {
    const view::ShopFrame shown = frame(2350);
    auto                  shop  = opened(portrait, shown);
    // A tenth of a notch at a time (event.hpp): 1.3 notches in all.
    const input::Event swipe{.type = EventType::Scroll, .scroll = {0.0f, -0.1f}};
    for (int i = 0; i < 13; ++i) {
        CHECK(shop->feed(swipe).claimed);
        shop->update(GameScreen::Shop, GameScreen::Title, shown, 1.0f / 60.0f);
    }
    settle(*shop, portrait, shown);
    CHECK(shop->scroll() == doctest::Approx(1.0f).epsilon(0.01));
    CHECK(shop->looked() == 0); // without looking
}

TEST_CASE("shop: each visit starts on the livery worn; nothing drawn off the shop") {
    const auto shop = opened(portrait, frame(2350, 1));
    CHECK(shop->looked() == 1);
    CHECK(shop->scroll() == doctest::Approx(1.0f));
    auto title = std::make_unique<view::ShopScreen>(testing::game_font().font);
    title->update(GameScreen::Title, GameScreen::Shop, frame(2350), 0.0f);
    title->update(GameScreen::Title, GameScreen::Shop, frame(2350), 1.0f); // gone by then
    title->build(portrait);
    CHECK(title->batch().quads().empty());
    CHECK_FALSE(
        title->feed(touch(portrait, EventType::PointerDown, portrait.safe.center())).claimed);
    CHECK_FALSE(title->feed(press(Key::Escape)).claimed);
}

TEST_CASE("shop: a touch on a card looks at it, and wears it if owned (decision 9)") {
    const view::ShopFrame   shown  = frame(2350);
    auto                    shop   = opened(portrait, shown);
    const view::ShopLayout& layout = shop->layout();
    const Vec2              next{layout.strip.center().x + layout.step, layout.strip.center().y};
    // Pivoine, owned: looked at and worn.
    const view::ShopInput owned = tap(*shop, portrait, next);
    CHECK(owned.claimed);
    CHECK(shop->looked() == 1);
    CHECK(owned.wear == 1u);
    CHECK_FALSE(owned.buy);
    settle(*shop, portrait, shown);
    CHECK(shop->scroll() == doctest::Approx(1.0f).epsilon(0.01));
    // Altivo, not owned: looked at, not worn.
    const view::ShopInput other = tap(*shop, portrait, next);
    CHECK(shop->looked() == 2);
    CHECK_FALSE(other.wear);
    // The arrows look at the next and the one before.
    CHECK(shop->feed(press(Key::Right)).claimed);
    CHECK(shop->looked() == 3);
    const view::ShopInput back = shop->feed(press(Key::Left));
    CHECK(shop->looked() == 2);
    CHECK_FALSE(back.wear);
    CHECK(shop->feed(press(Key::Left)).wear == 1u);
}

TEST_CASE("shop: a drag slides the strip without looking; the wheel too") {
    const view::ShopFrame shown = frame(2350);
    auto                  shop  = opened(portrait, shown);
    const Rect            strip = shop->layout().strip;
    const f32             step  = shop->layout().step;
    const Vec2            from  = strip.center();
    CHECK(shop->feed(touch(portrait, EventType::PointerDown, from)).claimed);
    CHECK(shop->feed(touch(portrait, EventType::PointerMove, from - Vec2{step * 0.6f, 0.0f}))
              .claimed);
    CHECK(shop->feed(touch(portrait, EventType::PointerMove, from - Vec2{step * 2.2f, 0.0f}))
              .claimed);
    CHECK(shop->scroll() == doctest::Approx(2.2f));
    const view::ShopInput up =
        shop->feed(touch(portrait, EventType::PointerUp, from - Vec2{step * 2.2f, 0.0f}));
    CHECK(up.claimed);
    CHECK_FALSE(up.wear);
    CHECK(shop->looked() == 0); // still the one looked at
    settle(*shop, portrait, shown);
    CHECK(shop->scroll() == doctest::Approx(2.0f).epsilon(0.01)); // on a card
    // Never past the ends.
    const input::Event wheel{
        .type     = EventType::Scroll,
        .position = {0.5f, 0.5f},
        .scroll   = {0.0f, -9.0f},
    };
    CHECK(shop->feed(wheel).claimed);
    settle(*shop, portrait, shown);
    CHECK(shop->scroll() ==
          doctest::Approx(static_cast<f32>(game_cards().size() - 1)).epsilon(0.01));
    CHECK(shop->looked() == 0);
}

TEST_CASE("shop: buying asks first, then the purchase goes to the app; Escape cancels or leaves") {
    const view::ShopFrame shown = frame(2350);
    auto                  shop  = opened(portrait, shown);
    static_cast<void>(shop->feed(press(Key::Right)));
    static_cast<void>(shop->feed(press(Key::Right))); // Altivo, 400: affordable
    REQUIRE(shop->looked() == 2);
    shop->build(portrait);
    // The green price asks.
    const view::ShopInput asked = tap(*shop, portrait, shop->layout().action.center());
    CHECK(asked.claimed);
    CHECK_FALSE(asked.buy);
    CHECK(shop->confirming());
    shop->update(GameScreen::Shop, GameScreen::Title, shown, 0.5f);
    shop->build(portrait);
    // Under the veil, « Retour » no longer answers; « Annuler » closes.
    const view::ShopInput veiled = tap(*shop, portrait, shop->layout().back.center());
    CHECK(veiled.claimed);
    CHECK_FALSE(veiled.intent);
    CHECK(shop->confirming());
    CHECK_FALSE(tap(*shop, portrait, shop->layout().confirm_no.center()).buy);
    CHECK_FALSE(shop->confirming());
    // Enter asks, Escape cancels, Enter again then the price buys.
    shop->build(portrait);
    CHECK(shop->feed(press(Key::Enter)).claimed);
    CHECK(shop->confirming());
    CHECK_FALSE(shop->feed(press(Key::Escape)).intent);
    CHECK_FALSE(shop->confirming());
    CHECK_FALSE(shop->feed(press(Key::Enter)).buy);
    shop->build(portrait);
    const view::ShopInput bought = tap(*shop, portrait, shop->layout().confirm_yes.center());
    CHECK(bought.buy == 2u);
    CHECK_FALSE(shop->confirming());
    // By the keys.
    static_cast<void>(shop->feed(press(Key::Enter)));
    CHECK(shop->feed(press(Key::Enter)).buy == 2u);
    // Escape, without the question, leaves.
    CHECK(shop->feed(press(Key::Escape)).intent == view::FlowIntent::Back);
    shop->build(portrait);
    CHECK(tap(*shop, portrait, shop->layout().back.center()).intent == view::FlowIntent::Back);
}

TEST_CASE("shop: short of coins, nothing to buy; owned, nothing to buy either") {
    const view::ShopFrame poor = frame(300);
    auto                  shop = opened(portrait, poor);
    static_cast<void>(shop->feed(press(Key::Right)));
    static_cast<void>(shop->feed(press(Key::Right))); // Altivo, 400: 100 missing
    shop->build(portrait);
    const usize quads = shop->batch().quads().size();
    CHECK_FALSE(tap(*shop, portrait, shop->layout().action.center()).buy);
    CHECK(shop->feed(press(Key::Enter)).claimed);
    CHECK_FALSE(shop->confirming());
    CHECK(quads > 0);
    // Owned: « Équipée » in its place.
    static_cast<void>(shop->feed(press(Key::Left)));
    shop->build(portrait);
    CHECK_FALSE(tap(*shop, portrait, shop->layout().action.center()).buy);
    CHECK_FALSE(shop->confirming());
}

TEST_CASE("shop: « Indisponible » when the livery could not be read; it can still be bought") {
    view::ShopFrame shown = frame(2350);
    auto            shop  = opened(portrait, shown);
    static_cast<void>(shop->feed(press(Key::Right)));
    static_cast<void>(shop->feed(press(Key::Right))); // Altivo, 400: not owned
    shop->build(portrait);
    const usize without = shop->batch().quads().size();
    const Rect  waiting = [&] {
        shop->update(GameScreen::Shop, GameScreen::Title, frame(2350, 0, true), 0.1f);
        shop->build(portrait);
        return shop->layout().loading;
    }();
    shown.unavailable = true;
    shop->update(GameScreen::Shop, GameScreen::Title, shown, 0.1f);
    shop->build(portrait);
    CHECK(shop->batch().quads().size() > without);
    // Its own words, in a pill of their own width.
    CHECK(shop->layout().loading.size().x != doctest::Approx(waiting.size().x));
    CHECK(shop->layout().loading.center().x == doctest::Approx(waiting.center().x));
    static_cast<void>(shop->feed(press(Key::Enter)));
    CHECK(shop->feed(press(Key::Enter)).buy == 2u);
}

TEST_CASE("shop: « Chargement… » while the livery arrives; a frame never allocates") {
    auto        shop    = opened(landscape, frame(2350));
    const usize without = shop->batch().quads().size();
    shop->update(GameScreen::Shop, GameScreen::Title, frame(2350, 0, true), 0.1f);
    shop->build(landscape);
    CHECK(shop->batch().quads().size() > without);

    const usize before = testing::allocation_count();
    for (int i = 0; i < 20; ++i) {
        shop->update(GameScreen::Shop, GameScreen::Title,
                     frame(2350 + static_cast<u64>(i), 0, i % 2 == 0), 0.03f);
        static_cast<void>(shop->feed(press(i % 3 == 0 ? Key::Right : Key::Left)));
        shop->build(i % 2 == 0 ? landscape : portrait);
    }
    CHECK(testing::allocation_count() == before);
}

// The craft (C33 T4, a carousel since T5): its name over it, its price
// while it is not bought, a dot each, an arrow each side; buying a craft
// not owned before its liveries.

namespace {

const std::array<view::ShopCraft, 4> craft_row{
    view::ShopCraft{.name = "Avion de ligne", .price = 0, .owned = true},
    view::ShopCraft{.name = "Biplan", .price = 2000, .owned = false},
    view::ShopCraft{.name = "Hélicoptère", .price = 3000, .owned = false},
    view::ShopCraft{.name = "Aile volante", .price = 4500, .owned = false},
};

// A craft's three liveries (assets/crafts.json's biplane): the first comes
// with it.
const std::array<view::ShopCard, 3> biplane_cards{
    view::ShopCard{.name = "Coquelicot", .tier_name = "Offerte", .price = 0},
    view::ShopCard{
        .name      = "Mimosa",
        .tier_name = "Commune",
        .tier      = view::ShopTier::Common,
        .price     = 400,
    },
    view::ShopCard{
        .name      = "Vermeil",
        .tier_name = "Rare",
        .tier      = view::ShopTier::Rare,
        .price     = 3500,
    },
};

// The shop on the craft `craft`: the airliner's eight liveries, another
// craft's three (none owned: it is locked).
[[nodiscard]] view::ShopFrame with_crafts(u64 balance, usize craft) {
    view::ShopFrame shown = frame(balance, craft == 0 ? 0 : 99);
    shown.crafts          = craft_row;
    shown.craft           = craft;
    if (craft != 0) {
        shown.cards = biplane_cards;
    }
    return shown;
}

} // namespace

TEST_CASE("shop: the craft's name, price, dots and arrows around its room, in the safe area") {
    for (const ui::Screen& screen : {portrait, landscape, small_phone, desktop}) {
        CAPTURE(screen.size.x);
        for (const usize craft : {0u, 2u}) {
            CAPTURE(craft);
            const auto              shop   = opened(screen, with_crafts(2350, craft));
            const view::ShopLayout& layout = shop->layout();
            CHECK(layout.craft_size > 0.0f);
            CHECK(layout.craft.y > layout.balance.max.y);
            CHECK(layout.dots.y > layout.craft.y);
            CHECK(layout.room.min.y > layout.dots.y);
            // Arrows a finger can press, on the room's sides, apart.
            for (const Rect& arrow : {layout.previous, layout.next}) {
                CHECK(inside(arrow, screen.safe));
                CHECK(arrow.size().y >= 44.0f);
                CHECK(arrow.center().y == doctest::Approx(layout.room.center().y));
            }
            CHECK(layout.previous.max.x < layout.next.min.x);
            if (craft == 0) {
                CHECK(layout.chip.size().x == 0.0f); // bought: no price
            } else {
                CHECK(inside(layout.chip, screen.safe));
                CHECK(layout.chip.min.x > layout.craft.x);
                // Its three cards all shown, still.
                CHECK(layout.fixed);
                CHECK(layout.strip.max.x - layout.strip.min.x >= 2.0f * layout.step);
            }
            CHECK(shop->batch().dropped() == 0);
        }
    }
    // The airliner's eight: a strip that scrolls.
    CHECK_FALSE(opened(portrait, with_crafts(2350, 0))->layout().fixed);
}

TEST_CASE("shop: an arrow, a finger drawn across the craft, up and down choose the next craft") {
    view::ShopFrame shown = with_crafts(2350, 0);
    auto            shop  = opened(portrait, shown);
    static_cast<void>(shop->feed(press(Key::Right)));
    REQUIRE(shop->looked() == 1);
    const view::ShopLayout layout = shop->layout();
    // Nothing before the first; the next.
    CHECK_FALSE(tap(*shop, portrait, layout.previous.center()).craft);
    const view::ShopInput next = tap(*shop, portrait, layout.next.center());
    CHECK(next.craft == 1u);
    CHECK_FALSE(next.wear);
    // Drawn to the left across the room: the next; a short move, nothing.
    const Vec2 middle = layout.room.center();
    static_cast<void>(shop->feed(touch(portrait, EventType::PointerDown, middle)));
    static_cast<void>(shop->feed(touch(portrait, EventType::PointerMove, middle - Vec2{30, 0})));
    CHECK(shop->feed(touch(portrait, EventType::PointerUp, middle - Vec2{80, 0})).craft == 1u);
    CHECK_FALSE(tap(*shop, portrait, middle).craft);
    static_cast<void>(shop->feed(touch(portrait, EventType::PointerDown, middle)));
    CHECK_FALSE(shop->feed(touch(portrait, EventType::PointerUp, middle + Vec2{80, 0})).craft);
    // A drag on the strip is the strip's.
    static_cast<void>(shop->feed(touch(portrait, EventType::PointerDown, layout.strip.center())));
    CHECK_FALSE(
        shop->feed(touch(portrait, EventType::PointerUp, layout.strip.center() - Vec2{80, 0}))
            .craft);
    CHECK(shop->feed(press(Key::Down)).craft == 1u);
    CHECK_FALSE(shop->feed(press(Key::Up)).craft); // none before the first
    // The app shows the biplane: the cards start on its first.
    shown = with_crafts(2350, 1);
    shop->update(GameScreen::Shop, GameScreen::Title, shown, 1.0f / 60.0f);
    shop->build(portrait);
    CHECK(shop->craft() == 1);
    CHECK(shop->looked() == 0);
    CHECK(tap(*shop, portrait, shop->layout().previous.center()).craft == 0u);
    static_cast<void>(shop->feed(touch(portrait, EventType::PointerDown, middle)));
    CHECK(shop->feed(touch(portrait, EventType::PointerUp, middle + Vec2{80, 0})).craft == 0u);
    CHECK(shop->feed(press(Key::Up)).craft == 0u);
    CHECK(shop->feed(press(Key::Down)).craft == 2u);
    // The last: no arrow past it.
    shown = with_crafts(2350, 3);
    shop->update(GameScreen::Shop, GameScreen::Title, shown, 1.0f / 60.0f);
    shop->build(portrait);
    CHECK_FALSE(tap(*shop, portrait, shop->layout().next.center()).craft);
}

TEST_CASE("shop: a craft not owned is bought first, at its price, asking first; its cards locked") {
    const view::ShopFrame shown = with_crafts(2350, 1); // the biplane, 2 000
    auto                  shop  = opened(portrait, shown);
    static_cast<void>(shop->feed(press(Key::Right))); // Mimosa's card: not this craft's yet
    shop->build(portrait);
    const view::ShopInput asked = tap(*shop, portrait, shop->layout().action.center());
    CHECK_FALSE(asked.buy);
    CHECK(shop->confirming());
    shop->update(GameScreen::Shop, GameScreen::Title, shown, 0.5f);
    shop->build(portrait);
    CHECK(tap(*shop, portrait, shop->layout().confirm_yes.center()).buy == 1u);
    // A card touched shows that livery, nothing worn (none owned).
    const view::ShopInput looked =
        tap(*shop, portrait, shop->layout().strip.center() + Vec2{shop->layout().step, 0});
    CHECK(shop->looked() == 2);
    CHECK_FALSE(looked.wear);
    // Too poor for the flying wing (4 500): greyed, nothing asked.
    const view::ShopFrame poor = with_crafts(2350, 3);
    auto                  wing = opened(portrait, poor);
    CHECK_FALSE(tap(*wing, portrait, wing->layout().action.center()).buy);
    CHECK_FALSE(wing->confirming());
    CHECK(wing->feed(press(Key::Enter)).claimed);
    CHECK_FALSE(wing->confirming());
}

TEST_CASE("shop: upgrading a bonus keeps the locked craft preview and asks before spending (C43)") {
    auto shown = with_crafts(450, 1);
    shown.bonuses.fill({.level = 1, .price = 150, .seconds = 20, .next_seconds = 22});
    shown.bonuses.front() = {.level = 6, .price = 0, .seconds = 22, .next_seconds = 22};
    for (const auto& screen : {portrait, landscape, small_phone, desktop, phone({280, 500}, {}),
                               phone({568, 320}, {})}) {
        CAPTURE(screen.size.x);
        auto        shop   = opened(screen, shown);
        const auto& layout = shop->layout();
        CHECK(inside(layout.craft_tab, screen.safe));
        CHECK(inside(layout.bonus_tab, screen.safe));
        CHECK(layout.craft_tab.max.x < layout.bonus_tab.min.x);
        CHECK(layout.bonus_tab.max.x < layout.balance.min.x);
        CHECK(shop->feed(press(Key::Right)).claimed);
        REQUIRE(shop->looked() == 1);
        CHECK(tap(*shop, screen, layout.bonus_tab.center()).claimed);
        REQUIRE(shop->bonuses());
        CHECK(shop->selected_bonus() == 1);
        shop->build(screen);
        CHECK(inside(layout.bonus_detail, screen.safe));
        CHECK(inside(layout.action, screen.safe));
        CHECK(inside(layout.back, screen.safe));
        CHECK(layout.back.max.x < layout.action.min.x);
        CHECK(layout.bonus_detail.max.y < layout.action.min.y);
        CHECK(inside(layout.bonus_panel, screen.safe));
        CHECK(layout.back.size().x == doctest::Approx(layout.back.size().y));
        CHECK(layout.back.size().x == doctest::Approx(view::square_size(false, screen.scale)));
        if (layout.wide) {
            CHECK(layout.bonus_panel.max.x < layout.bonus_detail.min.x);
            CHECK(layout.bonus_panel.max.x < layout.craft_tab.min.x);
        } else {
            CHECK(layout.bonus_panel.min.y > layout.balance.max.y);
            CHECK(layout.bonus_panel.max.y < layout.bonus_detail.min.y);
        }
        f32 previous = layout.bonus_panel.min.y;
        for (usize i = 0; i < layout.bonus_rows.size(); ++i) {
            const Rect& row   = layout.bonus_rows.at(i);
            const Rect& gauge = layout.bonus_gauges.at(i);
            const Rect& face  = layout.bonus_faces.at(i);
            CHECK(inside(row, layout.bonus_panel));
            CHECK(inside(gauge, row));
            CHECK(inside(face, row));
            CHECK(gauge.min.x > face.max.x);
            CHECK(gauge.size().x > 100.0f);
            CHECK(gauge.size().y >= 8.0f);
            CHECK(row.min.y > previous);
            previous = row.max.y;
        }
        // A maximum level, then the magnet. Neither touching nor changing
        // tabs can ever equip the livery or order the locked craft.
        CHECK(tap(*shop, screen, layout.bonus_rows.front().center()).claimed);
        CHECK(shop->selected_bonus() == 0);
        CHECK(shop->feed(press(Key::Enter)).claimed);
        CHECK_FALSE(shop->confirming());
        CHECK(shop->feed(press(Key::Down)).claimed);
        CHECK(shop->selected_bonus() == 1);
        shop->build(screen);
        CHECK_FALSE(tap(*shop, screen, layout.action.center()).upgrade);
        REQUIRE(shop->confirming());
        auto held   = press(Key::Enter);
        held.repeat = true;
        CHECK_FALSE(shop->feed(held).upgrade);
        CHECK(shop->feed(press(Key::Tab)).claimed);
        CHECK(shop->bonuses());
        REQUIRE(shop->confirming());
        CHECK_FALSE(shop->feed(press(Key::Escape)).intent);
        CHECK_FALSE(shop->confirming());
        CHECK(shop->feed(press(Key::Enter)).claimed);
        settle(*shop, screen, shown);
        CHECK(shop->batch().dropped() == 0);
        const auto order = tap(*shop, screen, layout.confirm_yes.center());
        REQUIRE(order.upgrade);
        CHECK(order.upgrade->power_up == world::PowerUp::Magnet);
        CHECK(order.upgrade->target == 2);
        CHECK_FALSE(order.buy);
        CHECK_FALSE(order.wear);
        CHECK_FALSE(order.craft);
        auto bought          = shown;
        bought.balance       = 300;
        bought.bonuses.at(1) = {.level = 2, .price = 300, .seconds = 22, .next_seconds = 26};
        shop->update(GameScreen::Shop, GameScreen::Title, bought, 0.016f);
        shop->build(screen);
        CHECK(shop->selected_bonus() == 1);
        CHECK(tap(*shop, screen, layout.craft_tab.center()).claimed);
        CHECK_FALSE(shop->bonuses());
        CHECK(shop->looked() == 1);
        CHECK(shop->craft() == 1);
        CHECK(shop->feed(press(Key::Tab)).claimed);
        CHECK(shop->bonuses());
        CHECK(shop->feed(press(Key::Enter)).claimed);
        const auto next = shop->feed(press(Key::Enter));
        REQUIRE(next.upgrade);
        CHECK(next.upgrade->target == 3);
        CHECK(shop->feed(press(Key::Escape)).intent == view::FlowIntent::Back);
    }
}

TEST_CASE("carpet: a separate stock row confirms a unit purchase by touch or keyboard") {
    auto shown         = frame(50);
    shown.carpet_price = 50;
    shown.carpets      = 1'000'000'000;
    for (const auto& screen : {portrait, landscape, phone({280, 500}, {}), phone({500, 280}, {})}) {
        auto        shop   = opened(screen, shown);
        const auto& layout = shop->layout();
        REQUIRE(shop->feed(press(Key::Tab)).claimed);
        shop->build(screen);
        CHECK(inside(layout.carpet_row, layout.bonus_panel));
        CHECK(layout.carpet_row.min.y > layout.bonus_rows.back().max.y);
        // Even a long stock count stays out of the price column.
        const auto& column = layout.bonus_gauges.back();
        for (const auto& quad : shop->batch().quads()) {
            const auto centre = quad.rect.center();
            if (quad.kind == static_cast<f32>(ui::QuadKind::Glyph) &&
                layout.carpet_row.contains(centre)) {
                CHECK(centre.x > column.min.x);
                CHECK((centre.x <= column.max.x || centre.x > column.max.x + 8 * screen.scale));
            }
        }
        REQUIRE(tap(*shop, screen, layout.carpet_row.center()).claimed);
        shop->build(screen);
        REQUIRE(tap(*shop, screen, layout.action.center()).claimed);
        REQUIRE(shop->confirming());
        settle(*shop, screen, shown);
        const auto order = tap(*shop, screen, layout.confirm_yes.center());
        CHECK(order.buy_carpet);
        CHECK_FALSE(order.upgrade);
        CHECK_FALSE(order.buy);
        CHECK(shop->feed(press(Key::Up)).claimed);
        CHECK(shop->feed(press(Key::Down)).claimed);
        CHECK_FALSE(shop->feed(press(Key::Enter)).buy_carpet);
        REQUIRE(shop->confirming());
        CHECK(shop->feed(press(Key::Enter)).buy_carpet);
        auto poor    = shown;
        poor.balance = 49;
        settle(*shop, screen, poor);
        CHECK_FALSE(tap(*shop, screen, layout.action.center()).buy_carpet);
        CHECK_FALSE(shop->confirming());
        CHECK_FALSE(shop->feed(press(Key::Enter)).buy_carpet);
        CHECK_FALSE(shop->confirming());
        CHECK(shop->batch().dropped() == 0);
    }
}

TEST_CASE("shop: an unaffordable upgrade is inert and the bonus list fits a large balance (C43)") {
    auto shown = frame(149);
    shown.bonuses.fill({.level = 1, .price = 150, .seconds = 20, .next_seconds = 22});
    auto shop = opened(small_phone, shown);
    CHECK(shop->feed(press(Key::Tab)).claimed);
    shop->build(small_phone);
    CHECK_FALSE(tap(*shop, small_phone, shop->layout().action.center()).upgrade);
    CHECK_FALSE(shop->confirming());
    CHECK(shop->feed(press(Key::Enter)).claimed);
    CHECK_FALSE(shop->confirming());
    shown.balance      = 1'000'000'000;
    const usize before = testing::allocation_count();
    for (int i = 0; i < 10; ++i) {
        shop->update(GameScreen::Shop, GameScreen::Title, shown, 0.1f);
        shop->build(i % 2 == 0 ? landscape : small_phone);
    }
    CHECK(testing::allocation_count() == before);
    CHECK(shop->batch().dropped() == 0);
    CHECK(shop->layout().bonus_tab.max.x < shop->layout().balance.min.x);
}
