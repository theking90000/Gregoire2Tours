#include <g2t/assets/library.hpp>
#include <g2t/platform/file.hpp>
#include <g2t/platform/storage.hpp>
#include <g2t/progress/progress.hpp>
#include <g2t/progress/shop.hpp>
#include <g2t/save/saves.hpp>
#include <g2t/view/scene_view.hpp>
#include <g2t/world/runway.hpp>

#include "game_shop.hpp"
#include <doctest/doctest.h>
#include <support/shop_data.hpp>

#include <filesystem>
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
    PlaneModels until(GameScreen screen, usize looked, Done done) {
        PlaneModels models = shop.update(screen, looked, library);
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

TEST_CASE("game shop: a livery whose model cannot be read is « Indisponible », still for sale") {
    const std::filesystem::path root =
        assets_without("models/plane-altivo.glb", "g2t-game-shop-missing-livery");
    {
        Shop        shop(1000, root.string() + "/");
        const usize altivo = card_of("altivo");
        // Asked for, missing: the plane keeps Aerolis, and no endless wait.
        const PlaneModels models = shop.until(GameScreen::Shop, altivo, [&](const PlaneModels&) {
            return shop.shop.frame().unavailable;
        });
        CHECK(shop.shop.frame().unavailable);
        CHECK_FALSE(shop.shop.frame().loading);
        CHECK(models.parked == view::kPlaneModel);
        CHECK(shop.library.state(model_of("altivo")) == assets::LoadState::Failed);
        // The livery exists: it is bought and worn, the plane still in Aerolis.
        shop.shop.buy(altivo);
        CHECK(shop.shop.frame().worn == altivo);
        CHECK(shop.shop.frame().balance == 600);
        CHECK(shop.shop.update(GameScreen::Title, altivo, shop.library).plane == view::kPlaneModel);
        // Elsewhere than in the shop, nothing to say.
        CHECK_FALSE(shop.shop.frame().unavailable);
    }
    std::filesystem::remove_all(root);
}

TEST_CASE("game shop: the hangar's variant a alone is asked for (C15 T6)") {
    Shop              shop(0);
    constexpr AssetId kHangar = world::kCimesHangar;
    static_cast<void>(shop.until(GameScreen::Title, 0, [&](const PlaneModels&) {
        return shop.library.state(kHangar, 0) == assets::LoadState::Ready;
    }));
    CHECK(shop.library.state(kHangar, 0) == assets::LoadState::Ready);
    CHECK(shop.library.state(kHangar, 1) == assets::LoadState::Absent);
}
