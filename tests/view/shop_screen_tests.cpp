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
        if (screen.size.x > screen.size.y) {
            // A column on the left; the plane, its name and tier on the right.
            CHECK_FALSE(layout.plane_at.has_value());
            CHECK(layout.strip.max.x <= screen.size.x * 0.65f);
            CHECK(layout.detail.x > screen.size.x * 0.6f);
            CHECK(layout.title.y < layout.balance.max.y + layout.title_size);
        } else {
            // The title under the balance, the name over the strip, the
            // plane between them.
            CHECK(layout.title.y > layout.balance.max.y);
            CHECK(layout.detail.y < layout.strip.min.y);
            REQUIRE(layout.plane_at.has_value());
            const f32 plane = *layout.plane_at * screen.size.y;
            CHECK(plane > layout.below_title);
            CHECK(plane < layout.detail.y);
        }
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

// The row of crafts (C33 T4): a pill each under the title, choosing one,
// buying a craft not owned before its liveries.

namespace {

const std::array<view::ShopCraft, 4> craft_row{
    view::ShopCraft{.name = "Avion de ligne", .price = 0, .owned = true},
    view::ShopCraft{.name = "Biplan", .price = 2000, .owned = false},
    view::ShopCraft{.name = "Hélicoptère", .price = 3000, .owned = false},
    view::ShopCraft{.name = "Aile volante", .price = 4500, .owned = false},
};

// The shop on the craft `craft`, its cards the game's liveries (none owned
// while it is locked).
[[nodiscard]] view::ShopFrame with_crafts(u64 balance, usize craft) {
    view::ShopFrame shown = frame(balance, craft == 0 ? 0 : 99);
    shown.crafts          = craft_row;
    shown.craft           = craft;
    return shown;
}

} // namespace

TEST_CASE("shop: the row of crafts under the title, over the plane, in the safe area") {
    for (const ui::Screen& screen : {portrait, landscape, small_phone, desktop}) {
        CAPTURE(screen.size.x);
        const auto              shop   = opened(screen, with_crafts(2350, 0));
        const view::ShopLayout& layout = shop->layout();
        for (usize i = 0; i < craft_row.size(); ++i) {
            CAPTURE(i);
            const Rect& pill = layout.crafts.at(i);
            CHECK(inside(pill, screen.safe));
            CHECK(pill.min.y > layout.title.y);
            CHECK(pill.max.y <= layout.below_title + 1e-3f);
            if (i > 0) {
                CHECK(pill.min.x > layout.crafts.at(i - 1).max.x); // side by side
            }
        }
        CHECK(layout.craft_size > 0.0f);
        if (const std::optional<f32> plane = layout.plane_at) {
            CHECK(plane.value_or(0.0f) * screen.size.y > layout.below_title);
        }
        CHECK(shop->batch().dropped() == 0);
    }
}

TEST_CASE("shop: a touch on a craft, or up and down, chooses it; the cards start on it") {
    view::ShopFrame shown = with_crafts(2350, 0);
    auto            shop  = opened(portrait, shown);
    static_cast<void>(shop->feed(press(Key::Right)));
    REQUIRE(shop->looked() == 1);
    // The pill of the biplane.
    const view::ShopInput chosen = tap(*shop, portrait, shop->layout().crafts.at(1).center());
    CHECK(chosen.craft == 1u);
    CHECK_FALSE(chosen.wear);
    // The one shown: nothing to choose.
    CHECK_FALSE(tap(*shop, portrait, shop->layout().crafts.at(0).center()).craft);
    CHECK(shop->feed(press(Key::Down)).craft == 1u);
    CHECK_FALSE(shop->feed(press(Key::Up)).craft); // none before the first
    // The app shows the biplane: the cards start on its first.
    shown = with_crafts(2350, 1);
    shop->update(GameScreen::Shop, GameScreen::Title, shown, 1.0f / 60.0f);
    CHECK(shop->craft() == 1);
    CHECK(shop->looked() == 0);
    CHECK(shop->feed(press(Key::Up)).craft == 0u);
    CHECK(shop->feed(press(Key::Down)).craft == 2u);
}

TEST_CASE("shop: a craft not owned is bought first, at its price, asking first") {
    const view::ShopFrame shown = with_crafts(2350, 1); // the biplane, 2 000
    auto                  shop  = opened(portrait, shown);
    static_cast<void>(shop->feed(press(Key::Right))); // Pivoine's card: not this craft's yet
    shop->build(portrait);
    const view::ShopInput asked = tap(*shop, portrait, shop->layout().action.center());
    CHECK_FALSE(asked.buy);
    CHECK(shop->confirming());
    shop->update(GameScreen::Shop, GameScreen::Title, shown, 0.5f);
    shop->build(portrait);
    CHECK(tap(*shop, portrait, shop->layout().confirm_yes.center()).buy == 1u);
    // Too poor for the flying wing (4 500): greyed, nothing asked.
    const view::ShopFrame poor = with_crafts(2350, 3);
    auto                  wing = opened(portrait, poor);
    CHECK_FALSE(tap(*wing, portrait, wing->layout().action.center()).buy);
    CHECK_FALSE(wing->confirming());
    CHECK(wing->feed(press(Key::Enter)).claimed);
    CHECK_FALSE(wing->confirming());
}
