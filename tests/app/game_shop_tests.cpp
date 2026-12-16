#include <g2t/assets/library.hpp>
#include <g2t/platform/file.hpp>
#include <g2t/platform/storage.hpp>
#include <g2t/progress/progress.hpp>
#include <g2t/progress/shop.hpp>
#include <g2t/save/saves.hpp>
#include <g2t/view/scene_view.hpp>

#include "game_shop.hpp"
#include <doctest/doctest.h>
#include <support/shop_data.hpp>

#include <memory>
#include <string>

// The shop's link to the app (C15 T5, T6): the cards from the profile,
// buying and wearing into the save, and the planes' liveries asked for and
// drawn, with the game's catalog and liveries.

using namespace g2t;
using app::GameShop;
using app::PlaneModels;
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

    explicit Shop(u64 coins) {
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
    PlaneModels until(GameScreen screen, usize looked, Done done) {
        PlaneModels models = shop.update(screen, looked, library);
        for (int frame = 0; frame < 60 && !done(models); ++frame) {
            step();
            models = shop.update(screen, looked, library);
        }
        return models;
    }
};

} // namespace

TEST_CASE("game shop: the cards from the profile, Aerolis worn from the start") {
    Shop                  shop(500);
    const view::ShopFrame frame = shop.shop.frame();
    CHECK(frame.balance == 500);
    REQUIRE(frame.cards.size() == testing::game_liveries().size());
    CHECK(frame.cards[0].name == "Aerolis");
    CHECK(frame.cards[0].owned);
    CHECK_FALSE(frame.cards[1].owned);
    CHECK(frame.worn == 0);
    const PlaneModels models = shop.shop.update(GameScreen::Title, 0, shop.library);
    CHECK(models.plane == view::kPlaneModel);
    CHECK(models.parked == view::kPlaneModel);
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
    const PlaneModels models = shop.until(GameScreen::Title, 0, [&](const PlaneModels& drawn) {
        return drawn.plane == model_of("pivoine");
    });
    CHECK(models.plane == model_of("pivoine"));
    // Wearing Aerolis again: written; the coins are not given back.
    shop.shop.wear(0);
    CHECK(shop.shop.frame().worn == 0);
    CHECK(shop.shop.frame().balance == 600);
}

TEST_CASE("game shop: back from the shop, the parked plane keeps the livery looked at (C15 T6)") {
    Shop        shop(0);
    const usize altivo = card_of("altivo"); // not owned: looked at only
    // In the shop, « Chargement… » until it is there; the runway's plane
    // keeps the livery worn.
    CHECK(shop.shop.update(GameScreen::Shop, altivo, shop.library).parked == view::kPlaneModel);
    CHECK(shop.shop.frame().loading);
    PlaneModels models = shop.until(GameScreen::Shop, altivo, [&](const PlaneModels& drawn) {
        return drawn.parked == model_of("altivo");
    });
    CHECK(models.parked == model_of("altivo"));
    CHECK(models.plane == view::kPlaneModel);
    CHECK_FALSE(shop.shop.frame().loading);
    // « Retour »: the camera glides back from the hangar, the parked plane
    // in sight. It keeps the livery looked at (the user's report: it
    // changed at the glide's start); the runway's wears Aerolis.
    int kept = 0;
    for (int frame = 0; frame < 90; ++frame) {
        shop.step();
        models = shop.shop.update(GameScreen::Title, altivo, shop.library);
        kept += models.parked == model_of("altivo") && models.plane == view::kPlaneModel &&
                        !shop.shop.frame().loading
                    ? 1
                    : 0;
    }
    CHECK(kept == 90);
    // The next visit starts on the livery worn.
    models = shop.shop.update(GameScreen::Shop, 0, shop.library);
    CHECK(models.parked == view::kPlaneModel);
}
