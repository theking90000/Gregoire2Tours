#include <g2t/assets/library.hpp>
#include <g2t/platform/file.hpp>
#include <g2t/platform/storage.hpp>
#include <g2t/progress/progress.hpp>
#include <g2t/progress/shop.hpp>
#include <g2t/save/saves.hpp>
#include <g2t/view/scene_view.hpp>
#include <g2t/world/runway.hpp>

#include "game_flow.hpp"
#include "game_shop.hpp"
#include "profile_sync.hpp"
#include <doctest/doctest.h>
#include <support/save_data.hpp>
#include <support/shop_data.hpp>
#include <support/ui_data.hpp>

#include <filesystem>
#include <format>
#include <memory>
#include <string>

// The shop's link to the app (C15 T5, T6): the cards from the profile,
// buying and wearing into the save, and the planes' liveries asked for and
// drawn, with the game's catalog and liveries.

using namespace g2t;
using app::GameShop;
using app::PlaneLooks;
using view::GameScreen;
namespace keys = progress::keys;

namespace {

[[nodiscard]] i64 fixed_clock() noexcept {
    return 1'797'271'407; // 2026-12-14T18:03:27Z
}

[[nodiscard]] AssetId model_of(std::string_view livery) {
    const progress::Livery* found = testing::game_liveries().find(livery);
    REQUIRE(found != nullptr);
    return found != nullptr ? found->model_id : AssetId{};
}

[[nodiscard]] usize card_of(std::string_view livery) {
    return testing::game_liveries().index_of(livery).value_or(0);
}

// The game's files, library and save, the shop over them, loaded.
struct Shop {
    std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    save::Saves                        saves{*storage, 42, fixed_clock};
    platform::FileLoader               files;
    assets::Library                    library{files};
    GameShop                           shop{saves};
    f64                                now = 0.0;

    explicit Shop(u64 coins, std::string root = std::string(platform::default_asset_root()))
        : files{std::move(root)} {
        saves.load();
        saves.change_profile().counters[std::string(keys::kCoinsEarned)].add(saves.device(), coins);
        for (int frame = 0;
             frame < 20 && (!shop.ready() || library.startup_state() != assets::LoadState::Ready);
             ++frame) {
            step();
        }
        REQUIRE(shop.ready());
        REQUIRE(library.startup_state() == assets::LoadState::Ready);
    }

    void step() {
        files.update();
        library.update(now);
        shop.load(files);
        now += 1.0 / 60.0;
    }

    // Frames on `screen`, the shop on `looked`, until `done` (or a second).
    template <typename Done>
    PlaneLooks until(GameScreen screen, usize looked, Done done) {
        PlaneLooks models = shop.update(screen, looked, library);
        for (int frame = 0; frame < 60 && !done(models); ++frame) {
            step();
            models = shop.update(screen, looked, library);
        }
        return models;
    }
};

// The game's assets but one file, missing: a mirror of links in a
// directory of the test's own.
[[nodiscard]] std::filesystem::path assets_without(std::string_view missing,
                                                   std::string_view name) {
    namespace fs        = std::filesystem;
    const fs::path from = fs::path(std::string(platform::default_asset_root()));
    const fs::path root = fs::temp_directory_path() / std::string(name);
    fs::remove_all(root);
    fs::create_directories(root); // A file may precede every directory in iteration order.
    for (const fs::directory_entry& entry : fs::recursive_directory_iterator(from)) {
        const fs::path relative = fs::relative(entry.path(), from);
        if (entry.is_directory()) {
            fs::create_directories(root / relative);
        } else if (relative.generic_string() != missing) {
            fs::create_symlink(fs::absolute(entry.path()), root / relative);
        }
    }
    return root;
}

} // namespace

TEST_CASE("game shop: the title shortcuts choose the initial tab without buying or flying") {
    const Shop     shop(2350);
    app::GameFlow  flow{{}};
    app::Interface interface;
    const auto&    font = testing::game_font().font;
    interface.create(font);
    rules::Game       game(42, {}, sim::Environment{}, {}, {});
    const ui::Screen  screen = ui::Screen::of({500, 280}, 1, kUnitRect, view::kUiStyle.scale);
    view::TitleScreen title(font);
    title.build(screen);
    app::Records records{};
    records.shop      = shop.shop.frame();
    const auto settle = [&] {
        for (int i = 0; i < 2; ++i) {
            flow.update(2.0f, 0, game);
            CHECK(interface.build(flow.flow(), game, {}, 2.0f, screen, records).dropped() == 0);
        }
    };
    const auto press = [&](input::Key key) {
        flow.route({.type = input::EventType::KeyDown, .key = key}, 0, &interface, game);
    };
    const auto tap = [&](Vec2 at, input::PointerKind kind) {
        for (const auto type : {input::EventType::PointerDown, input::EventType::PointerUp}) {
            flow.route({.type     = type,
                        .kind     = kind,
                        .position = {at.x / screen.size.x, at.y / screen.size.y},
                        .screen   = screen.size},
                       0, &interface, game);
        }
        REQUIRE(flow.flow().screen() == GameScreen::Shop);
        settle();
    };
    settle();
    // Tap the arrow. A first Enter only asks, so Escape stays in the shop.
    const Rect upgrades = title.layout().upgrades;
    tap({upgrades.min.x + 20, upgrades.center().y}, input::PointerKind::Touch);
    press(input::Key::Enter);
    press(input::Key::Escape);
    CHECK(flow.flow().screen() == GameScreen::Shop);
    press(input::Key::Escape);
    REQUIRE(flow.flow().screen() == GameScreen::Title);
    settle();

    // Hangar starts on the owned craft, even when the last visit ended on Bonus.
    tap(title.layout().hangar.center(), input::PointerKind::Mouse);
    press(input::Key::Tab);
    settle();
    press(input::Key::Enter);
    press(input::Key::Escape);
    CHECK(flow.flow().screen() == GameScreen::Shop);
    press(input::Key::Escape);
    CHECK(flow.flow().screen() == GameScreen::Title);
    CHECK_FALSE(flow.take_launch());
    const auto orders = flow.take_shop();
    CHECK_FALSE(orders.buy);
    CHECK_FALSE(orders.upgrade);
    CHECK_FALSE(orders.wear);
    CHECK_FALSE(orders.craft);
}

TEST_CASE("game shop: the cards from the profile, Aerolis worn from the start") {
    Shop                  shop(500);
    const view::ShopFrame frame = shop.shop.frame();
    CHECK(frame.balance == 500);
    REQUIRE(frame.cards.size() == testing::game_liveries().size());
    CHECK(frame.cards[0].name == "Aerolis");
    CHECK(frame.cards[0].owned);
    CHECK_FALSE(frame.cards[1].owned);
    CHECK(frame.worn == 0);
    const PlaneLooks models = shop.shop.update(GameScreen::Title, 0, shop.library);
    CHECK(models.plane.model == view::kPlaneModel);
    CHECK(models.parked.model == view::kPlaneModel);
}

TEST_CASE("game shop: buying spends the coins and wears the livery; too poor, nothing") {
    Shop        shop(1000);
    const usize pivoine = card_of("pivoine");
    const usize obsidia = card_of("obsidia"); // rare: 3 500
    shop.shop.buy(obsidia);
    CHECK(shop.shop.frame().balance == 1000);
    CHECK_FALSE(shop.shop.frame().cards[obsidia].owned);

    shop.shop.buy(pivoine);
    const view::ShopFrame frame = shop.shop.frame();
    CHECK(frame.balance == 600);
    CHECK(frame.cards[pivoine].owned);
    CHECK(frame.worn == pivoine);
    CHECK(shop.saves.profile().latest_of(keys::kLivery) == "pivoine");
    // Its model arrives (on demand), then the plane wears it.
    const PlaneLooks models = shop.until(GameScreen::Title, 0, [&](const PlaneLooks& drawn) {
        return drawn.plane.model == model_of("pivoine");
    });
    CHECK(models.plane.model == model_of("pivoine"));
    // Wearing Aerolis again: written; the coins are not given back.
    shop.shop.wear(0);
    CHECK(shop.shop.frame().worn == 0);
    CHECK(shop.shop.frame().balance == 600);
}

TEST_CASE("game shop: back from the shop, the parked plane keeps the livery looked at (C15 T6)") {
    Shop        shop(0);
    const usize altivo = card_of("altivo"); // not owned: looked at only
    // The visit's first frame: the screen's card is still the last visit's,
    // the craft flown is parked (C33).
    CHECK(shop.shop.update(GameScreen::Shop, altivo, shop.library).parked.model ==
          view::kPlaneModel);
    CHECK_FALSE(shop.shop.frame().loading);
    // In the shop, « Chargement… » until it is there; the runway's plane
    // keeps the livery worn.
    CHECK(shop.shop.update(GameScreen::Shop, altivo, shop.library).parked.model ==
          view::kPlaneModel);
    CHECK(shop.shop.frame().loading);
    PlaneLooks models = shop.until(GameScreen::Shop, altivo, [&](const PlaneLooks& drawn) {
        return drawn.parked.model == model_of("altivo");
    });
    CHECK(models.parked.model == model_of("altivo"));
    CHECK(models.plane.model == view::kPlaneModel);
    CHECK_FALSE(shop.shop.frame().loading);
    // « Retour »: the camera glides back from the hangar, the parked plane
    // in sight. It keeps the livery looked at (the user's report: it
    // changed at the glide's start); the runway's wears Aerolis.
    int kept = 0;
    for (int frame = 0; frame < 90; ++frame) {
        shop.step();
        models = shop.shop.update(GameScreen::Title, altivo, shop.library);
        kept += models.parked.model == model_of("altivo") &&
                        models.plane.model == view::kPlaneModel && !shop.shop.frame().loading
                    ? 1
                    : 0;
    }
    CHECK(kept == 90);
    // The next visit starts on the livery worn.
    models = shop.shop.update(GameScreen::Shop, 0, shop.library);
    CHECK(models.parked.model == view::kPlaneModel);
}

TEST_CASE("game shop: a livery whose model cannot be read is « Indisponible », still for sale") {
    const std::filesystem::path root =
        assets_without("models/plane-altivo.glb", "g2t-game-shop-missing-livery");
    {
        Shop        shop(1000, root.string() + "/");
        const usize altivo = card_of("altivo");
        // Asked for, missing: the plane keeps Aerolis, and no endless wait.
        const PlaneLooks models = shop.until(GameScreen::Shop, altivo, [&](const PlaneLooks&) {
            return shop.shop.frame().unavailable;
        });
        CHECK(shop.shop.frame().unavailable);
        CHECK_FALSE(shop.shop.frame().loading);
        CHECK(models.parked.model == view::kPlaneModel);
        CHECK(shop.library.state(model_of("altivo")) == assets::LoadState::Failed);
        // The livery exists: it is bought and worn, the plane still in Aerolis.
        shop.shop.buy(altivo);
        CHECK(shop.shop.frame().worn == altivo);
        CHECK(shop.shop.frame().balance == 600);
        CHECK(shop.shop.update(GameScreen::Title, altivo, shop.library).plane.model ==
              view::kPlaneModel);
        // Elsewhere than in the shop, nothing to say.
        CHECK_FALSE(shop.shop.frame().unavailable);
    }
    std::filesystem::remove_all(root);
}

TEST_CASE("game shop: the hangar's variant a alone is asked for (C15 T6)") {
    Shop              shop(0);
    constexpr AssetId kHangar = world::kCimesHangar;
    static_cast<void>(shop.until(GameScreen::Title, 0, [&](const PlaneLooks&) {
        return shop.library.state(kHangar, 0) == assets::LoadState::Ready;
    }));
    CHECK(shop.library.state(kHangar, 0) == assets::LoadState::Ready);
    CHECK(shop.library.state(kHangar, 1) == assets::LoadState::Absent);
}

// The hangar's crafts (C33 T3, T4): the row, buying a craft, its liveries,
// the craft drawn with its own points and parts.

namespace {

[[nodiscard]] const progress::Craft& craft_named(std::string_view id) {
    const progress::Craft* found = testing::game_crafts().find(id);
    REQUIRE(found != nullptr);
    return found != nullptr ? *found : testing::game_crafts().standard();
}

[[nodiscard]] usize craft_index(std::string_view id) {
    return testing::game_crafts().index_of(id).value_or(0);
}

} // namespace

TEST_CASE("game shop: the row of crafts, the airliner shown and flown from the start") {
    Shop                  shop(0);
    const view::ShopFrame frame = shop.shop.frame();
    REQUIRE(frame.crafts.size() == testing::game_crafts().size());
    CHECK(frame.crafts[0].name == "Avion de ligne");
    CHECK(frame.crafts[0].owned);
    CHECK(frame.crafts[1].name == "Biplan");
    CHECK(frame.crafts[1].price == 2000);
    CHECK_FALSE(frame.crafts[1].owned);
    CHECK(frame.craft == 0);
    // Drawn as the view had it before crafts.json: no jump.
    const PlaneLooks looks = shop.shop.update(GameScreen::Title, 0, shop.library);
    CHECK(looks.plane.model == view::kAirlinerLook.model);
    CHECK(looks.plane.trail_count == 2);
    CHECK(looks.plane.part_count == 0);
}

TEST_CASE("game shop: a craft not owned is shown, its cards locked, then bought and flown") {
    Shop shop(2100);
    static_cast<void>(shop.shop.update(GameScreen::Shop, 0, shop.library)); // the visit begins
    const usize biplane = craft_index("biplane");
    shop.shop.choose(biplane);
    view::ShopFrame frame = shop.shop.frame();
    CHECK(frame.craft == biplane);
    REQUIRE(frame.cards.size() == 4);
    CHECK(frame.cards[0].name == "Coquelicot");
    CHECK_FALSE(frame.cards[0].owned);       // the craft first
    CHECK(frame.worn >= frame.cards.size()); // none worn: not flown
    // Choosing it flies nothing: still the airliner.
    CHECK(shop.saves.profile().latest_of(keys::kCraft).empty());
    // On the deck, the biplane in the card looked at (the first, the
    // screen's look still the last craft's for a frame), its propeller.
    const PlaneLooks parked = shop.until(GameScreen::Shop, 1, [&](const PlaneLooks& drawn) {
        return drawn.parked.model == craft_named("biplane").liveries[1].model_id;
    });
    CHECK(parked.parked.model == craft_named("biplane").liveries[1].model_id); // mimosa
    CHECK(parked.parked.part_count == 1);
    CHECK(parked.parked.parts[0].model == craft_named("biplane").liveries[1].parts[0]);
    CHECK(parked.plane.model == view::kAirlinerLook.model);

    // Buying (whatever the card): the craft, with its first livery, flown.
    shop.shop.buy(1);
    frame = shop.shop.frame();
    CHECK(frame.balance == 100);
    CHECK(frame.crafts[biplane].owned);
    CHECK(frame.cards[0].owned);
    CHECK_FALSE(frame.cards[1].owned); // mimosa: 400 more
    CHECK(frame.worn == 0);
    CHECK(shop.saves.profile().latest_of(keys::kCraft) == "biplane");
    CHECK(shop.saves.profile().latest_of("livery.biplane") == "coquelicot");
    // The runway's plane is the biplane once its model has arrived, with
    // its points (decision 6).
    const PlaneLooks flown = shop.until(GameScreen::Title, 0, [&](const PlaneLooks& drawn) {
        return drawn.plane.model == craft_named("biplane").liveries[0].model_id;
    });
    CHECK(flown.plane.model == craft_named("biplane").liveries[0].model_id);
    CHECK(flown.plane.trails[0].x == doctest::Approx(craft_named("biplane").trails[0].x));
    CHECK(flown.plane.explosion.z == doctest::Approx(craft_named("biplane").explosion.z));
    // Too poor for mimosa: nothing.
    shop.shop.buy(1);
    CHECK(shop.shop.frame().balance == 100);
}

TEST_CASE("game shop: a C33 profile keeps its purchases when syncing the expanded fleet") {
    Shop shop(100'000);
    // The remote profile predates the new aircraft and owns all paid C33 looks.
    save::Profile old;
    for (const auto* id : {"biplane", "helicopter", "flying-wing"}) {
        old.sets["crafts"].add(id);
    }
    for (const auto* id :
         {"pivoine", "altivo", "sapinia", "lavandine", "cerisaie", "obsidia", "dorane", "mimosa",
          "vermeil", "menthe", "nocturne", "lagune", "eclipse"}) {
        old.sets["liveries"].add(id);
    }
    old.latest["craft"].set("helicopter", fixed_clock() - 1, testing::kSampleDevice);
    old.latest["livery.helicopter"].set("nocturne", fixed_clock() - 1, testing::kSampleDevice);
    shop.saves.flush();
    app::ProfileSync sync;
    REQUIRE(sync.next(shop.saves, 0).has_value());
    const auto reply = std::format(R"({{"revision":7,"profile":{:?}}})",
                                   save::write_profile(old, testing::sample_info()));
    REQUIRE(sync.receive(shop.saves, 200, reply, 0));
    shop.shop.refresh();
    static_cast<void>(shop.shop.update(GameScreen::Shop, 0, shop.library));
    REQUIRE(shop.shop.frame().craft == craft_index("helicopter"));
    CHECK(shop.shop.frame().worn == craft_named("helicopter").index_of("nocturne").value_or(0));

    u64   balance = 100'000;
    usize looks   = 0;
    for (const auto* id : {"airliner", "biplane", "helicopter", "flying-wing", "aerobatic",
                           "bizjet", "seaplane", "cargo"}) {
        CAPTURE(id);
        const auto& craft = craft_named(id);
        shop.shop.choose(craft_index(id));
        if (!shop.shop.frame().crafts[craft_index(id)].owned) {
            shop.shop.buy(0);
            balance -= craft.price;
        }
        for (usize i = 0; i < craft.liveries.size(); ++i) {
            const auto& look = craft.liveries[i];
            CAPTURE(look.id);
            if (look.price == 0 || old.has("liveries", look.id)) {
                REQUIRE(shop.shop.frame().cards[i].owned);
                shop.shop.wear(i);
            } else {
                shop.shop.buy(i);
                balance -= look.price;
            }
            const auto drawn = shop.until(GameScreen::Shop, i, [&](const PlaneLooks& shown) {
                return shown.plane.model == look.model_id && shown.parked.model == look.model_id;
            });
            CHECK(drawn.plane.model == look.model_id);
            CHECK(drawn.parked.model == look.model_id);
            CHECK(shop.shop.frame().balance == balance);
            CHECK(shop.shop.frame().worn == i);
            ++looks;
        }
    }
    CHECK(looks == 33);
    shop.saves.flush();
    const auto put = sync.next(shop.saves, 1);
    if (!put) {
        FAIL("Expected an upload after merging the hangar");
        return;
    }
    CHECK(put->method == "PUT");
    CHECK(put->body.contains("titanium"));
    CHECK(put->body.contains("nocturne"));
    save::Saves reloaded{*shop.storage, 42, fixed_clock};
    reloaded.load();
    CHECK(reloaded.profile() == shop.saves.profile());
    CHECK(progress::worn(reloaded.profile(), craft_named("seaplane")).id == "lagoon-dusk");
}

TEST_CASE("game shop: each brainrot is previewed, bought once and flown from the saved profile") {
    Shop shop(40'000);
    shop.shop.buy(card_of("pivoine"));
    const auto&            catalog = testing::game_crafts();
    auto                   menu    = std::make_unique<view::ShopScreen>(testing::game_font().font);
    constexpr input::Event kEnter{.type = input::EventType::KeyDown, .key = input::Key::Enter};
    for (const auto* id :
         {"tung", "tralalero", "chimpanzini", "bombardino", "lirili", "patapim", "cappuccina"}) {
        CAPTURE(id);
        const auto& craft = craft_named(id);
        REQUIRE(craft.liveries.size() == 1);
        CHECK(craft.price == 5000);
        const AssetId model = craft.liveries.front().model_id;
        static_cast<void>(shop.shop.update(GameScreen::Shop, 0, shop.library));
        const u64 balance = shop.shop.frame().balance;
        shop.shop.choose(craft_index(id));
        const PlaneLooks preview = shop.until(GameScreen::Shop, 0, [&](const PlaneLooks& drawn) {
            return drawn.parked.model == model;
        });
        CHECK(preview.parked.model == model);
        CHECK_FALSE(shop.shop.frame().loading);
        for (const auto& part : preview.parked.spinning()) {
            CHECK(shop.library.state(part.model) == assets::LoadState::Ready);
        }
        CHECK(preview.plane.model != model);
        CHECK(preview.parked.preview_yaw == craft.preview_yaw);
        CHECK(preview.parked.preview_yaw != 0.0f);
        if (craft.id == "tung") {
            CHECK(preview.parked.body_at.y > 5.0f);
            CHECK(preview.parked.body_at.y < 7.0f);
            CHECK(preview.parked.duck_pitch != 0.0f);
            CHECK(preview.parked.duck_shift == craft.duck_shift);
            CHECK(preview.parked.jump_turn == craft.jump_turn);
            REQUIRE(preview.parked.part_count == 4);
            CHECK(preview.parked.parts[0].swing != 0.0f);
            CHECK(preview.parked.parts[0].swing == -preview.parked.parts[1].swing);
            CHECK(preview.parked.parts[2].parent == 1);
            CHECK(preview.parked.parts[3].parent == 2);
            CHECK(preview.parked.parts[2].fold == craft.parts[2].fold);
            CHECK(preview.parked.parts[2].slide == craft.parts[2].slide);
            CHECK(preview.parked.parts[2].jump_fold == craft.parts[2].jump_fold);
            CHECK(preview.parked.parts[2].jump_slide == craft.parts[2].jump_slide);
        }
        const auto frame = shop.shop.frame();
        REQUIRE(frame.cards.size() == 1);
        CHECK_FALSE(frame.cards.front().owned);
        menu->update(GameScreen::Shop, GameScreen::Title, frame, 0.0f);
        menu->update(GameScreen::Shop, GameScreen::Title, frame, 2.0f);
        for (const Vec2 size : {Vec2{320, 568}, Vec2{568, 320}}) {
            menu->build(ui::Screen::of(size, 1, kUnitRect, view::kUiStyle.scale));
            const auto& layout = menu->layout();
            CHECK(layout.room.size().y > 0);
            CHECK(layout.craft_size > 0);
            CHECK(menu->batch().dropped() == 0);
        }
        CHECK_FALSE(menu->feed(kEnter).buy);
        REQUIRE(menu->confirming());
        const usize card = menu->feed(kEnter).buy.value_or(frame.cards.size());
        REQUIRE(card == 0u);
        shop.shop.buy(card);
        shop.shop.choose(0);
        CHECK(shop.shop.frame().worn == card_of("pivoine"));
        shop.shop.choose(craft_index(id));
        CHECK(shop.shop.frame().balance == balance - craft.price);
        CHECK(shop.shop.update(GameScreen::Title, 0, shop.library).plane.model == model);
        shop.saves.flush();
        save::Saves reloaded{*shop.storage, 42, fixed_clock};
        reloaded.load();
        CHECK(progress::flown(reloaded.profile(), catalog).id == id);
        // Keep all earlier purchases as the new characters are equipped.
        for (const auto& owned :
             catalog.crafts().first(craft_index(id) + 1).subspan(craft_index("tung"))) {
            CHECK(progress::owns(reloaded.profile(), owned));
        }
    }
}

TEST_CASE("game shop: choosing an owned craft flies it in its livery; each visit starts on it") {
    Shop shop(10'000);
    static_cast<void>(shop.shop.update(GameScreen::Shop, 0, shop.library));
    shop.shop.choose(craft_index("helicopter"));
    shop.shop.buy(0);
    shop.shop.buy(2); // nocturne
    CHECK(shop.saves.profile().latest_of("livery.helicopter") == "nocturne");
    shop.shop.choose(0); // the airliner: flown again, in Aerolis
    CHECK(shop.saves.profile().latest_of(keys::kCraft) == "airliner");
    CHECK(shop.shop.frame().worn == 0);
    shop.shop.choose(craft_index("helicopter")); // flown, in nocturne still
    CHECK(shop.saves.profile().latest_of(keys::kCraft) == "helicopter");
    CHECK(shop.shop.frame().worn == 2);
    // Looking at a craft not owned, then out and back in: the row on the
    // helicopter, the craft flown.
    shop.shop.choose(craft_index("flying-wing"));
    CHECK(shop.saves.profile().latest_of(keys::kCraft) == "helicopter");
    static_cast<void>(shop.shop.update(GameScreen::Title, 0, shop.library));
    static_cast<void>(shop.shop.update(GameScreen::Shop, 0, shop.library));
    CHECK(shop.shop.frame().craft == craft_index("helicopter"));
    CHECK(shop.shop.frame().worn == 2);
}

TEST_CASE("game shop: --craft= flies a craft without buying it, nothing written") {
    std::unique_ptr<platform::Storage> storage = platform::make_memory_storage();
    save::Saves                        saves{*storage, 42, fixed_clock};
    saves.load();
    platform::FileLoader files;
    assets::Library      library{files};
    GameShop             shop{saves};
    shop.try_on("helicopter", "menthe");
    for (int frame = 0; frame < 20 && !shop.ready(); ++frame) {
        files.update();
        shop.load(files);
    }
    REQUIRE(shop.ready());
    const progress::Craft& helicopter = craft_named("helicopter");
    PlaneLooks             looks;
    for (int frame = 0; frame < 120 && looks.plane.model != helicopter.liveries[1].model_id;
         ++frame) {
        files.update();
        library.update(static_cast<f64>(frame) / 60.0);
        looks = shop.update(GameScreen::Title, 0, library);
    }
    CHECK(looks.plane.model == helicopter.liveries[1].model_id);
    CHECK(looks.plane.part_count == 2);
    CHECK(saves.profile().latest_of(keys::kCraft).empty());
    CHECK_FALSE(shop.frame().crafts[craft_index("helicopter")].owned);
}

TEST_CASE("game shop: a craft's look, its parts in the livery's colours") {
    const progress::Craft&  helicopter = craft_named("helicopter");
    const progress::Livery& nocturne   = *helicopter.find("nocturne");
    const view::CraftLook   look       = app::look_of(helicopter, nocturne);
    CHECK(look.model == nocturne.model_id);
    REQUIRE(look.part_count == 2);
    CHECK(look.parts[0].model == asset_id("plane.helicopter.nocturne.rotor"));
    CHECK(look.parts[1].model == asset_id("plane.helicopter.nocturne.fan"));
    CHECK(look.parts[0].speed == doctest::Approx(helicopter.parts[0].speed));
    CHECK(look.parts[0].swing == 0.0f);
    CHECK(look.preview_yaw == 0.0f);
    CHECK(look.nozzle_count == 2);
    // The airliner's: the view's own default.
    const progress::Craft& airliner = testing::game_crafts().standard();
    const view::CraftLook  standard = app::look_of(airliner, airliner.liveries.front());
    CHECK(standard.model == view::kAirlinerLook.model);
    CHECK(standard.trail_count == view::kAirlinerLook.trail_count);
    CHECK(standard.centre.y == doctest::Approx(view::kAirlinerLook.centre.y));
}
