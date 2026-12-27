#include <g2t/core/fixed_step.hpp>
#include <g2t/progress/progress.hpp>
#include <g2t/progress/shop.hpp>
#include <g2t/save/saves.hpp>

#include "game_flow.hpp"
#include "game_progress.hpp"
#include "game_shop.hpp"
#include "leaderboard.hpp"
#include <doctest/doctest.h>
#include <support/test_storage.hpp>
#include <support/ui_data.hpp>

#include <array>

namespace {
using namespace g2t;
using input::EventType;
using input::PointerKind;
using world::PowerUp;

struct Flight {
    testing::TestStorage storage;
    save::Saves          saves{storage, 42};
    app::GameShop        shop{saves};
    app::GameFlow        flow{{.countdown = 0.1f}};
    rules::Game          game{42, {}, sim::Environment{}, {}, {}};
    app::Interface       ui;
    ui::Screen           screen = ui::Screen::of({390, 844}, 1, kUnitRect, view::kUiStyle.scale);

    explicit Flight(u64 coins, app::Launch launch = app::Launch::Start) {
        saves.load();
        progress::set_balance(saves.change_profile(), saves.device(), coins);
        saves.flush();
        ui.create(testing::game_font().font);
        if (launch == app::Launch::Challenge) {
            view::TitleScreen title(testing::game_font().font);
            title.build(screen);
            advance(1);
            advance(90);
            tap(screen.normalized(title.layout().missions).center());
            REQUIRE(flow.flow().screen() == view::GameScreen::Missions);
        }
        key(input::Key::Space);
        REQUIRE(flow.take_launch() == launch);
        REQUIRE(flow.offers(game, shop).left == 0);
        advance(72);
        REQUIRE(flow.offers(game, shop).left == (launch == app::Launch::Start ? 8 : 0));
    }

    void advance(int steps = 1) {
        for (int i = 0; i < steps; ++i) {
            game.step(kStep, flow.carpet_supply(shop));
            flow.buy_offers(game, shop);
            flow.update(static_cast<f32>(kStep), game.state().time, game);
        }
        app::Records records{};
        records.shop   = shop.frame();
        records.offers = flow.offers(game, shop);
        records.hint   = flow.hint();
        REQUIRE(ui.build(flow.flow(), game, {}, static_cast<f32>(steps * kStep), screen, records)
                    .dropped() == 0);
    }

    void key(input::Key key) {
        flow.route({.type = EventType::KeyDown, .key = key}, game.state().time, &ui, game);
    }

    [[nodiscard]] Vec2 button(usize slot) const {
        return screen.normalized(ui.hud()->layout().offers.at(slot)).center();
    }

    void pointer(EventType type, Vec2 at, PointerKind kind = PointerKind::Touch,
                 Seconds delay = 0) {
        const auto time = game.state().time + delay;
        flow.route(
            {.type = type, .time = time, .kind = kind, .position = at, .screen = screen.size}, time,
            &ui, game);
    }

    void tap(Vec2 at, PointerKind kind = PointerKind::Touch) {
        pointer(EventType::PointerDown, at, kind);
        pointer(EventType::PointerUp, at, kind);
    }
};

TEST_CASE(
    "flight offers: taps in one frame share the balance, a synthetic click cannot charge twice") {
    Flight     run(150);
    const auto twice = run.button(0);
    const auto jet   = run.button(1);
    run.tap(twice);
    run.tap(twice, PointerKind::Mouse);
    run.tap(jet);
    run.advance();
    CHECK(run.game.state().score.multiplier == 2);
    CHECK_FALSE(run.game.state().acts(PowerUp::Afterburner));
    CHECK(run.shop.flight_balance() == 100);
    CHECK(run.button(1) == jet);
    const auto offers = run.flow.offers(run.game, run.shop);
    CHECK(offers.slots[0].price == 0);
    CHECK(offers.slots[1].price == 150);
    CHECK_FALSE(offers.slots[1].enabled);
    run.tap(jet);
    run.tap(twice);
    run.advance();
    CHECK(run.saves.profile_revision() == 2);
    save::Saves restored(run.storage, 77);
    restored.load();
    CHECK(restored.profile().total(progress::keys::kCoinsSpent) == 50);
}

TEST_CASE("flight offers: a swipe flies even when it ends on the button, cancel never buys") {
    Flight     run(250);
    const auto at = run.button(1);
    run.pointer(EventType::PointerDown, at);
    run.pointer(EventType::PointerMove, at - Vec2{0.2f, 0});
    run.pointer(EventType::PointerUp, at);
    run.pointer(EventType::PointerDown, at);
    run.pointer(EventType::PointerCancel, at);
    run.advance();
    CHECK(run.game.simulation().current().flight.lane == 0);
    CHECK_FALSE(run.game.state().acts(PowerUp::Afterburner));
    CHECK(run.shop.flight_balance() == 250);
}

TEST_CASE("flight offers: pause freezes the window, the release time decides on the last frame") {
    Flight run(50);
    run.advance(478);
    const auto at = run.button(0);
    run.key(input::Key::P);
    run.advance(600);
    CHECK(run.flow.offers(run.game, run.shop).left == 0);
    run.tap(at);
    run.key(input::Key::P);
    for (int i = 0; i < 10 && run.game.paused(); ++i) {
        run.advance();
    }
    REQUIRE_FALSE(run.game.paused());
    REQUIRE(run.shop.flight_balance() == 50);
    REQUIRE(run.button(0) == at);
    run.pointer(EventType::PointerDown, at);
    SUBCASE("a last tap is valid") {
        run.pointer(EventType::PointerUp, at, PointerKind::Touch, kStep * 0.9);
        run.advance();
        CHECK(run.game.state().acts(PowerUp::Double));
        CHECK(run.shop.flight_balance() == 0);
    }
    SUBCASE("a late release on the old HUD is ignored") {
        run.pointer(EventType::PointerUp, at, PointerKind::Touch, kStep);
        run.advance();
        CHECK_FALSE(run.game.state().acts(PowerUp::Double));
        CHECK(run.shop.flight_balance() == 50);
    }
    CHECK(run.flow.offers(run.game, run.shop).left == 0);
}

TEST_CASE(
    "flight offers: both effects last beyond the offers, a refill is free and the score counts") {
    Flight            run(250);
    app::GameProgress progress(run.saves);
    run.tap(run.button(1), PointerKind::Mouse);
    run.tap(run.button(0));
    run.advance();
    CHECK(run.shop.flight_balance() == 50);
    CHECK(run.game.state().power_ups.at(static_cast<usize>(PowerUp::Afterburner)) == 12);
    run.advance(480);
    REQUIRE(run.flow.offers(run.game, run.shop).left == 0);
    CHECK(run.game.state().acts(PowerUp::Afterburner));
    CHECK(run.game.state().acts(PowerUp::Double));
    run.game.activate(PowerUp::Double);
    CHECK(run.game.state().power_ups.at(static_cast<usize>(PowerUp::Double)) == 20);
    CHECK(run.game.state().score.multiplier == 2);
    CHECK(run.shop.flight_balance() == 50);
    run.game.crash_now();
    run.advance();
    const auto result = progress.step(run.game);
    REQUIRE(result.has_value());
    const auto flight = result.value_or(progress::FinishedGame{});
    CHECK(flight.score == progress.standing().best_score);
    app::ScoreQueue guest;
    guest.identify(run.storage, {});
    const int writes = run.storage.writes;
    guest.record(run.storage, flight, run.game.simulation().current().play_time,
                 run.game.state().score.base);
    CHECK(run.storage.writes == writes + 1);
    CHECK_FALSE(guest.next(0));
    run.advance(130);
    run.key(input::Key::Enter);
    REQUIRE(run.flow.take_launch() == app::Launch::Replay);
    run.advance(72);
    CHECK_FALSE(run.game.state().acts(PowerUp::Double));
    CHECK_FALSE(run.game.state().acts(PowerUp::Afterburner));
    const auto offers = run.flow.offers(run.game, run.shop);
    CHECK(offers.slots[0].enabled);
    CHECK_FALSE(offers.slots[1].enabled);
    run.tap(run.button(0));
    run.advance();
    CHECK(run.shop.flight_balance() == 0);
}

TEST_CASE("hud: the mission banner clears the gauges and the timer in portrait") {
    Flight run(100);
    run.game.activate(PowerUp::Magnet);
    run.tap(run.button(0));
    run.key(input::Key::E);
    run.advance();
    const std::array banners{
        view::BannerItem{.text = view::MissionText::of("Ramassez 30 pièces en une partie")}};
    app::Records records{};
    records.banners    = banners;
    const auto& frame  = run.ui.build(run.flow.flow(), run.game, {}, 0.5f, run.screen, records);
    const auto& hud    = *run.ui.hud();
    const auto  banner = frame.quads().subspan(hud.batch().quads().size());
    REQUIRE_FALSE(banner.empty());
    REQUIRE(hud.layout().carpet_label.size().y > 0);
    CHECK(banner.front().rect.min.x > hud.layout().power_ups.at(1).max.x);
    CHECK(banner.front().rect.min.y > hud.layout().carpet_label.max.y);
}

TEST_CASE("flight offers: the daily challenge stays free of offers on replay") {
    Flight run(250, app::Launch::Challenge);
    CHECK_FALSE(run.flow.can_deploy_carpet(run.game));
    run.game.crash_now();
    run.advance(130);
    run.key(input::Key::Enter);
    REQUIRE(run.flow.take_launch() == app::Launch::Replay);
    run.advance(73);
    CHECK(run.game.state().phase == rules::Phase::Flying);
    CHECK(run.flow.offers(run.game, run.shop).left == 0);
    run.key(input::Key::E);
    run.advance();
    CHECK(run.game.state().carpet.left == 0);
}

TEST_CASE("carpet: two nearby taps or clicks deploy it, but a synthetic click is not a tap") {
    Flight         run(50);
    constexpr Vec2 kCentre{0.5f, 0.5f};
    SUBCASE("touch") {
        run.tap(kCentre);
        run.tap(kCentre, PointerKind::Mouse);
        run.advance(10);
        CHECK(run.flow.can_deploy_carpet(run.game));
        run.tap(kCentre + Vec2{0.03f, 0.0f});
    }
    SUBCASE("mouse") {
        run.tap(kCentre, PointerKind::Mouse);
        run.advance(20);
        run.tap(kCentre, PointerKind::Mouse);
        run.advance();
        CHECK(run.flow.can_deploy_carpet(run.game));
        run.tap(kCentre, PointerKind::Mouse);
    }
    SUBCASE("keyboard") {
        run.key(input::Key::E);
    }
    run.advance();
    CHECK(run.game.state().carpet.left > 0);
    CHECK(run.shop.flight_balance() == 0);
    CHECK_FALSE(run.flow.can_deploy_carpet(run.game));
}

TEST_CASE("carpet: HUD taps, swipes and a pause cannot form a pair") {
    Flight run(50);
    REQUIRE(run.shop.buy_carpet());
    run.advance();
    constexpr Vec2 kCentre{0.5f, 0.5f};
    const Vec2     disabled = run.button(0);
    const Vec2     score    = run.screen.normalized(run.ui.hud()->layout().score).center();
    for (const Vec2 at : {disabled, score}) {
        run.tap(at);
        run.tap(at);
    }
    run.tap(kCentre);
    run.tap(kCentre + Vec2{0, 0.05f}); // too far on the long side
    run.pointer(EventType::PointerDown, disabled);
    run.pointer(EventType::PointerMove, disabled - Vec2{0.2f, 0});
    run.advance();
    CHECK(run.game.simulation().current().flight.lane == 0); // before release
    run.pointer(EventType::PointerUp, disabled);
    run.tap(kCentre + Vec2{0, 0.05f});
    run.advance();
    CHECK(run.flow.can_deploy_carpet(run.game));
    run.key(input::Key::P);
    run.advance();
    run.key(input::Key::E);
    run.key(input::Key::P);
    run.key(input::Key::E);
    run.advance(10);
    REQUIRE_FALSE(run.game.paused());
    run.tap(kCentre + Vec2{0, 0.05f});
    run.advance();
    CHECK(run.flow.can_deploy_carpet(run.game));
    CHECK(run.shop.frame().carpets == 1);
}

TEST_CASE("carpet: use stock before buying in flight, never renew automatically") {
    Flight run(150);
    REQUIRE(run.shop.buy_carpet());
    REQUIRE(run.shop.buy_carpet());
    CHECK(run.shop.frame().carpets == 2);
    CHECK(run.shop.flight_balance() == 50);
    run.key(input::Key::E);
    run.key(input::Key::E);
    run.advance();
    CHECK(run.shop.frame().carpets == 1);
    CHECK(run.shop.flight_balance() == 50);
    run.key(input::Key::E);
    run.advance(900);
    CHECK(run.game.state().carpet.left == 0);
    CHECK(run.shop.frame().carpets == 1);
    run.key(input::Key::E);
    run.advance();
    CHECK(run.shop.frame().carpets == 0);
    CHECK(run.shop.flight_balance() == 50);
    run.game.bump_now();
    run.advance(60);
    run.game.bump_now();
    run.advance();
    REQUIRE(run.game.state().carpet.broke > 0);
    run.key(input::Key::E);
    run.advance();
    CHECK(run.game.state().carpet.left > 0);
    CHECK(run.shop.flight_balance() == 0);
    CHECK(run.shop.frame().carpets == 0);
    save::Saves loaded(run.storage, 9);
    loaded.load();
    CHECK(loaded.profile().total(progress::keys::kCarpetsBought) == 3);
    CHECK(loaded.profile().total(progress::keys::kCarpetsUsed) == 3);
}

TEST_CASE("carpet: a replay carries the remaining stock but no active carpet or free refill") {
    Flight run(100);
    REQUIRE(run.shop.buy_carpet());
    REQUIRE(run.shop.buy_carpet());
    run.key(input::Key::E);
    run.advance();
    run.game.crash_now();
    run.advance(130);
    run.key(input::Key::Enter);
    run.advance(73);
    CHECK(run.game.state().carpet.left == 0);
    CHECK(run.shop.frame().carpets == 1);
    run.key(input::Key::E);
    run.advance();
    REQUIRE(run.game.state().carpet.left > 0);
    run.advance(900);
    run.key(input::Key::E);
    run.advance();
    CHECK(run.game.state().carpet.left == 0);
    CHECK(run.shop.frame().carpets == 0);
}

TEST_CASE("carpet: refused requests and failed writes cannot debit the profile") {
    Flight run(100);
    SUBCASE("a full command queue") {
        for (usize i = 0; i < rules::kMaxPendingGameCommands; ++i) {
            REQUIRE(run.game.push({.command = sim::Command::Action}));
        }
    }
    SUBCASE("a pause on the same step") {
        run.key(input::Key::E);
        run.key(input::Key::P);
    }
    SUBCASE("a jetpack") {
        run.game.activate(PowerUp::Afterburner);
    }
    SUBCASE("storage fails on an immediate purchase") {
        run.storage.refuse_writes = true;
        CHECK_FALSE(run.shop.buy_carpet());
    }
    SUBCASE("storage fails when using an existing carpet") {
        REQUIRE(run.shop.buy_carpet());
        run.storage.refuse_writes = true;
    }
    const auto before = run.saves.profile();
    run.key(input::Key::E);
    run.advance();
    CHECK(run.game.state().carpet.left == 0);
    run.storage.refuse_writes = false;
    run.saves.flush();
    save::Saves loaded(run.storage, 9);
    loaded.load();
    CHECK(loaded.profile() == before);
}
} // namespace
