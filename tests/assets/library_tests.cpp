#include <g2t/assets/library.hpp>

#include <doctest/doctest.h>

#include <string>

using namespace g2t;
using assets::asset_id;
using assets::Library;
using assets::LoadState;

namespace {

// Runs frames until the startup ends (natively, files arrive on the next
// frame: a couple of them is enough).
void run_startup(platform::FileLoader& files, Library& library) {
    for (int frame = 0; frame < 10 && library.startup_state() == LoadState::Loading; ++frame) {
        files.update();
        library.update(frame / 60.0);
    }
}

} // namespace

TEST_CASE("library: the game's catalog, silhouettes and essential models load at startup") {
    platform::FileLoader files;
    Library              library(files);
    CHECK(library.startup_state() == LoadState::Loading);
    CHECK(library.startup_progress() == 0.0f);
    CHECK(library.catalog() == nullptr);

    files.update();
    library.update(0.0);
    REQUIRE(library.catalog() != nullptr); // read first, then the rest is asked for
    CHECK(library.startup_state() == LoadState::Loading);
    CHECK(library.startup_progress() > 0.0f);
    CHECK(library.startup_progress() < 0.5f);

    run_startup(files, library);
    REQUIRE_MESSAGE(library.startup_state() == LoadState::Ready, library.error().message);
    CHECK(library.startup_progress() == 1.0f);

    constexpr assets::AssetId kPlane = asset_id("plane.airliner");
    CHECK(library.state(kPlane) == LoadState::Ready);
    REQUIRE(library.model(kPlane) != nullptr);
    CHECK(library.model(kPlane)->triangle_count() == 5626);
    REQUIRE(library.silhouette(kPlane) != nullptr);
    CHECK(library.silhouette(kPlane)->triangle_count() == 12);

    // Not essential: only its silhouette for now.
    constexpr assets::AssetId kTall = asset_id("building.tall");
    CHECK(library.state(kTall) == LoadState::Absent);
    CHECK(library.model(kTall) == nullptr);
    CHECK(library.silhouette(kTall) != nullptr);

    CHECK(library.state(asset_id("nothing")) == LoadState::Absent);
    CHECK(library.startup_bytes() > 50'000);
    CHECK(files.active_count() == 0);
    library.log_catalog();
}

TEST_CASE("library: a missing essential file fails the startup with its path") {
    platform::FileLoader files{std::string(G2T_TEST_DATA_DIR) + "library"};
    Library              library(files);
    run_startup(files, library);
    REQUIRE(library.startup_state() == LoadState::Failed);
    CHECK(library.error().message.starts_with("cannot read an essential file: "));
    CHECK(library.error().message.contains("library/models/"));
    CHECK(library.error().message.ends_with(".glb: not found"));
}

TEST_CASE("library: a missing catalog fails the startup") {
    platform::FileLoader files{G2T_TEST_DATA_DIR};
    Library              library(files, "no-catalog.json");
    run_startup(files, library);
    REQUIRE(library.startup_state() == LoadState::Failed);
    CHECK(library.error().message.ends_with("no-catalog.json: not found"));
    CHECK(library.catalog() == nullptr);
}

TEST_CASE("library: an invalid catalog fails the startup with the catalog's message") {
    platform::FileLoader files{std::string(G2T_TEST_DATA_DIR) + "catalog"};
    Library              library(files, "invalid.json");
    run_startup(files, library);
    REQUIRE(library.startup_state() == LoadState::Failed);
    CHECK(library.error().message.starts_with(
        R"(invalid.json: assets[1] "building.tall": category)"));
}
