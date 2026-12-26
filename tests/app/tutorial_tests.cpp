#include <g2t/core/fixed_step.hpp>
#include <g2t/platform/storage.hpp>
#include <g2t/save/saves.hpp>

#include "game_flow.hpp"
#include "game_progress.hpp"
#include "game_shop.hpp"
#include <doctest/doctest.h>
#include <support/ui_data.hpp>
#include <support/world_data.hpp>

#include <array>
#include <memory>

using namespace g2t;

TEST_CASE("tutorial: a first departure survives interruption and respects old profiles") {
    const auto storage = platform::make_memory_storage();
    {
        save::Saves saves(*storage, 1);
        saves.load();
        app::GameProgress progress(saves);
        SUBCASE("a first departure, even before a score") {
            CHECK(progress.first_departure());
            CHECK_FALSE(saves.pending());
            CHECK(progress.standing().games == 0);
        }
        SUBCASE("an old profile with a flight but no departure marker") {
            static_cast<void>(progress::record(saves.change_profile(), saves.device(), {}));
            saves.flush();
        }
        CHECK_FALSE(progress.first_departure());
    }
    save::Saves again(*storage, 2);
    again.load();
    CHECK_FALSE(app::GameProgress(again).first_departure());
}

namespace {

enum class Start : u8 { Keyboard, Touch, TouchDevice };

struct FirstFlight {
    std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    save::Saves                        saves{*storage, 1};
    app::GameShop                      shop{saves};
    world::World                       world;
    rules::Game                        game;
    app::GameFlow                      flow{{}};
    FixedStepClock                     clock;
    Seconds                            now   = 0;
    u32                                moves = 0;

    FirstFlight(const world::SegmentLibrary& library, const sim::FlightSettings& flight,
                const world::WorldSettings& settings, Start start = Start::Keyboard)
        : world(library, testing::game_shapes().table, flight, settings),
          game(42, flight, world, {.plane_box = testing::game_shapes().plane_box},
               {.takeoff_time = 0.0}) {
        saves.load();
        if (start == Start::Touch) {
            swipe({}); // tap on the title followed by the browser's click
            swipe({}, input::PointerKind::Mouse);
        } else {
            key(input::Key::Space);
        }
        REQUIRE(flow.take_launch() == app::Launch::Start);
        flow.start_tutorial(world, start == Start::TouchDevice);
        advance(1);
    }

    void advance(int frames) {
        for (int i = 0; i < frames; ++i) {
            now += kStep;
            const u32 steps = clock.advance(flow.flight_frame(world, game, kStep, now));
            flow.update(static_cast<f32>(kStep), game.state().time, game);
            for (u32 j = 0; j < steps; ++j) {
                game.step(kStep, flow.carpet_supply(shop));
                moves += game.simulation().current().moves.count;
                REQUIRE(game.simulation().current().contacts.view().empty());
            }
        }
        REQUIRE(game.state().phase == rules::Phase::Flying);
    }

    void key(input::Key key) {
        flow.route({.type = input::EventType::KeyDown, .time = now, .key = key},
                   game.state().time + clock.accumulated(), nullptr, game);
    }

    void swipe(Vec2 delta, input::PointerKind kind = input::PointerKind::Touch) {
        input::Event event{.type     = input::EventType::PointerDown,
                           .time     = now,
                           .kind     = kind,
                           .pointer  = kind == input::PointerKind::Mouse ? input::kMousePointer : 1,
                           .position = {0.5f, 0.5f},
                           .screen   = {390.0f, 844.0f}};
        flow.route(event, game.state().time, nullptr, game);
        event.type = input::EventType::PointerUp;
        event.position += delta;
        flow.route(event, game.state().time, nullptr, game);
    }

    void await(sim::Command move) {
        for (int i = 0; i < 400 && !flow.hint().move; ++i) {
            advance(1);
        }
        REQUIRE(flow.hint().move == move);
    }
};
} // namespace

TEST_CASE("tutorial: the earliest key and a late swipe clear all three rows in every biome") {
    const auto          library = testing::game_library();
    sim::FlightSettings flight;
    auto                settings = testing::harbor_start(library, flight);
    settings.biomes              = testing::playable_biomes(library);
    for (usize i = 0; i < settings.biomes.size(); ++i) {
        CAPTURE(i);
        settings.first_biome = i;
        for (const bool wait : {false, true}) {
            CAPTURE(wait);
            FirstFlight run(library, flight, settings, wait ? Start::Touch : Start::Keyboard);
            constexpr std::array kKeys{input::Key::Left, input::Key::Up, input::Key::Down};
            constexpr std::array kOffsets{Vec2{-0.2f, 0}, Vec2{0, -0.2f}, Vec2{0, 0.2f}};
            for (usize j = 0; j < kKeys.size(); ++j) {
                CAPTURE(j);
                const auto move = sim::command_for(kKeys.at(j));
                REQUIRE(move);
                run.await(move.value_or(sim::Command::Action));
                CHECK(run.flow.hint().touch == wait);
                if (wait) {
                    run.advance(100);
                    const auto distance = run.game.simulation().current().flight.distance;
                    run.key(input::Key::Right);
                    run.advance(30);
                    REQUIRE(run.game.simulation().current().flight.distance == distance);
                    run.swipe({}, input::PointerKind::Mouse);
                    CHECK(run.flow.hint().touch);
                    run.swipe(kOffsets.at(j));
                } else {
                    run.key(kKeys.at(j));
                }
                CHECK_FALSE(run.flow.hint().move);
                run.key(kKeys.at(j)); // another input must not cancel the accepted one
            }
            run.await(sim::Command::Carpet);
            const auto time = run.game.simulation().current().play_time;
            const auto kind = wait ? input::PointerKind::Touch : input::PointerKind::Mouse;
            run.swipe({}, kind);
            run.advance(8);
            CHECK(run.game.simulation().current().play_time == time);
            run.swipe({}, kind);
            run.advance(2);
            CHECK(run.game.state().carpet.left > 14.0);
            CHECK_FALSE(run.flow.hint().move);
            CHECK(run.flow.carpet_supply(run.shop) == nullptr);
            CHECK_FALSE(run.saves.pending());
            CHECK(run.saves.profile_revision() == 0);
            CHECK(run.moves == 3);
            CHECK(run.game.simulation().current().play_time > world::World::kTutorialRows.back());
            CHECK(run.flow.flight_frame(run.world, run.game, kStep, run.now) == kStep);
        }
    }
}

TEST_CASE("tutorial: the hoverboard lesson never spends a player's stock or balance") {
    const auto          library = testing::game_library();
    sim::FlightSettings flight;
    const auto          settings = testing::harbor_start(library, flight);
    FirstFlight         run(library, flight, settings);
    progress::set_balance(run.saves.change_profile(), run.saves.device(), 100);
    REQUIRE(run.shop.buy_carpet());
    const auto before = run.saves.profile();
    for (const auto key : {input::Key::Left, input::Key::Up, input::Key::Down}) {
        const auto move = sim::command_for(key).value_or(sim::Command::Action);
        run.await(move);
        run.key(input::Key::E); // too soon
        REQUIRE(run.flow.hint().move == move);
        run.key(key);
    }
    run.await(sim::Command::Carpet);
    SUBCASE("the keyboard shortcut also works") {
        run.key(input::Key::E);
        run.advance(2);
        CHECK(run.game.state().carpet.left > 14.0);
    }
    SUBCASE("the same real deadline covers all four prompts") {
        run.now = 31.0;
        run.advance(2);
        run.key(input::Key::E);
        run.advance(1);
        CHECK(run.game.state().carpet.left == 0);
    }
    CHECK_FALSE(run.flow.hint().move);
    CHECK(run.flow.carpet_supply(run.shop) == nullptr);
    CHECK(run.saves.profile() == before);
}

TEST_CASE("tutorial: a pause can resume at the hold, then the real deadline clears the route") {
    const auto          library = testing::game_library();
    sim::FlightSettings flight;
    auto                settings = testing::harbor_start(library, flight);
    FirstFlight         run(library, flight, settings, Start::TouchDevice);
    run.await(sim::Command::Left);
    CHECK(run.flow.hint().touch);
    run.advance(120);
    CHECK(run.flow.offers(run.game, run.shop).left == 0);
    const auto stopped = run.game.simulation().current().flight.distance;
    run.key(input::Key::Escape);
    run.advance(2);
    REQUIRE(run.game.paused());
    run.key(input::Key::Left);
    run.key(input::Key::P);
    run.advance(120);
    CHECK_FALSE(run.game.paused());
    CHECK(run.flow.hint().move == sim::Command::Left);
    CHECK(run.flow.hint().touch);
    CHECK(run.moves == 0);
    run.now = 30.0;
    run.advance(1);
    CHECK(run.flow.hint().move == sim::Command::Left);
    run.advance(2);
    CHECK_FALSE(run.flow.hint().move);
    // The prompts timed out early, but this whole flight is still the tutorial.
    CHECK(run.game.simulation().current().play_time < 8);
    CHECK(run.flow.offers(run.game, run.shop).left == 0);
    CHECK_FALSE(run.flow.can_deploy_carpet(run.game));
    run.key(input::Key::E);
    run.advance(440);
    CHECK(run.game.state().carpet.left == 0);
    CHECK(run.game.simulation().current().flight.distance > stopped + 1000);
    CHECK(run.moves == 0);
}

TEST_CASE("tutorial: the touch hint moves without a simulation step and its pause button works") {
    const auto          library = testing::game_library();
    sim::FlightSettings flight;
    auto                settings = testing::harbor_start(library, flight);
    FirstFlight         run(library, flight, settings);
    run.await(sim::Command::Left);
    run.advance(120);
    const auto     screen = ui::Screen::of({390, 844}, 1, kUnitRect, view::kUiStyle.scale);
    app::Interface ui;
    ui.create(testing::game_font().font);
    const auto draw = [&](bool touch) {
        static_cast<void>(ui.build(run.flow.flow(), run.game, {}, 0.6f, screen,
                                   {.standing = {},
                                    .last     = {},
                                    .shop     = {},
                                    .missions = {},
                                    .hint     = {.move = sim::Command::Left, .touch = touch}}));
        return ui.hud()->batch().quads();
    };
    const usize keyboard = draw(false).size();
    const auto  finger   = draw(true);
    REQUIRE(finger.size() > keyboard);
    const f32 x = finger.back().rect.center().x;
    CHECK(draw(true).back().rect.center().x != x);
    CHECK(ui.hud()->batch().dropped() == 0);
    const Vec2 pause = screen.normalized(ui.hud()->layout().pause).center();
    for (const auto type : {input::EventType::PointerDown, input::EventType::PointerUp}) {
        run.flow.route({.type     = type,
                        .time     = run.now,
                        .kind     = input::PointerKind::Touch,
                        .pointer  = 1,
                        .position = pause,
                        .screen   = screen.size},
                       run.game.state().time, &ui, run.game);
    }
    run.advance(2);
    CHECK(run.flow.flow().screen() == view::GameScreen::Pause);
    CHECK(run.game.paused());
}
