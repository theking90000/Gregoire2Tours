#include <g2t/assets/library.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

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

    // Not essential: its silhouette at once, the model in the background.
    constexpr assets::AssetId kTall = asset_id("building.tall");
    CHECK(library.state(kTall) == LoadState::Loading);
    CHECK(library.model(kTall) == nullptr);
    CHECK(library.silhouette(kTall) != nullptr);

    CHECK(library.state(asset_id("nothing")) == LoadState::Absent);
    CHECK(library.startup_bytes() > 50'000);
    // The background downloads, at most two at a time (the default).
    CHECK(files.active_count() >= 1);
    CHECK(files.active_count() <= 2);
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

// ---------------------------------------------------------------- streaming

namespace {

constexpr assets::AssetId kA       = asset_id("a");
constexpr assets::AssetId kB       = asset_id("b");
constexpr assets::AssetId kC       = asset_id("c");
constexpr assets::AssetId kMissing = asset_id("missing");
constexpr assets::AssetId kCorrupt = asset_id("corrupt");

// One frame of the game: files first, then the library.
void frame(platform::FileLoader& files, Library& library) {
    files.update();
    library.update(0.0);
}

} // namespace

TEST_CASE("library: non-essential models stream in after the startup") {
    platform::FileLoader files;
    Library              library(files, "catalog.json", 1);
    constexpr auto       kTall = asset_id("building.tall"); // the first non-essential entry
    run_startup(files, library);
    REQUIRE(library.startup_state() == LoadState::Ready);
    CHECK(library.state(kTall) == LoadState::Loading); // asked for as soon as the startup ended
    CHECK(library.downloads_in_flight() == 1);

    frame(files, library);
    CHECK(library.state(kTall) == LoadState::Ready);
    REQUIRE(library.model(kTall) != nullptr);
    const assets::Entry* tall = library.catalog()->find(kTall);
    REQUIRE(tall != nullptr);
    CHECK(library.model(kTall)->triangle_count() == tall->variants[0].triangles);
    CHECK(library.downloads_in_flight() == 1); // the next one, one at a time

    for (int i = 0; i < 64 && library.downloads_in_flight() > 0; ++i) {
        frame(files, library);
    }
    for (const assets::Entry& entry : library.catalog()->entries()) {
        CAPTURE(entry.name);
        for (usize variant = 0; variant < entry.variants.size(); ++variant) {
            CHECK(library.state(entry.id, variant) == LoadState::Ready);
        }
    }
}

TEST_CASE("library: background downloads follow the priorities, one at a time") {
    platform::FileLoader files{std::string(G2T_TEST_DATA_DIR) + "streaming"};
    Library              library(files, "catalog.json", 1);

    frame(files, library); // the catalog
    REQUIRE(library.catalog() != nullptr);
    // Asked for before the end of the startup: they wait for it.
    CHECK(library.request(kC, 5));
    CHECK(library.request(kB, 1));
    CHECK_FALSE(library.request(asset_id("unknown")));
    CHECK(library.state(kC) == LoadState::Loading);
    CHECK(library.downloads_in_flight() == 0);

    run_startup(files, library);
    REQUIRE_MESSAGE(library.startup_state() == LoadState::Ready, library.error().message);
    // The startup queued the rest at the background priority (0), after c and b.
    CHECK(library.downloads_in_flight() == 1);
    CHECK(library.queued_count() == 4);

    // "Needed soon": a moves ahead of b while it still waits.
    CHECK(library.request(kA, 3));

    frame(files, library);
    CHECK(library.state(kC) == LoadState::Ready);
    CHECK(library.state(kA) == LoadState::Loading);
    CHECK(library.state(kB) == LoadState::Loading);

    frame(files, library);
    CHECK(library.state(kA) == LoadState::Ready);
    CHECK(library.state(kB) == LoadState::Loading);

    frame(files, library);
    CHECK(library.state(kB) == LoadState::Ready);
    CHECK(library.state(kMissing) == LoadState::Loading); // queued first at priority 0

    frame(files, library);
    frame(files, library);
    CHECK(library.queued_count() == 0);
    CHECK(library.downloads_in_flight() == 0);
}

TEST_CASE("library: a failed background model keeps its silhouette") {
    platform::FileLoader files{std::string(G2T_TEST_DATA_DIR) + "streaming"};
    Library              library(files, "catalog.json", 2);
    run_startup(files, library);
    REQUIRE(library.startup_state() == LoadState::Ready);
    CHECK(library.downloads_in_flight() == 2); // the limit

    for (int i = 0; i < 5; ++i) {
        frame(files, library);
    }
    CHECK(library.startup_state() == LoadState::Ready); // never fails the game
    CHECK(library.state(kMissing) == LoadState::Failed);
    CHECK(library.model(kMissing) == nullptr);
    CHECK(library.silhouette(kMissing) != nullptr);
    CHECK(library.state(kCorrupt) == LoadState::Failed);
    CHECK(library.silhouette(kCorrupt) != nullptr);
    CHECK(library.state(kC) == LoadState::Ready);

    // Not retried.
    CHECK(library.request(kMissing, 9));
    CHECK(library.state(kMissing) == LoadState::Failed);
}

TEST_CASE("library: frames without arrivals do not allocate") {
    platform::FileLoader files{std::string(G2T_TEST_DATA_DIR) + "streaming"};
    Library              library(files, "catalog.json", 2);
    run_startup(files, library);
    REQUIRE(library.startup_state() == LoadState::Ready);

    // Downloads under way but nothing arrives yet.
    files.simulate_network({.latency = 60.0, .bytes_per_second = 0.0});
    library.request(kA, 1); // queued, not yet started: no allocation either
    usize before = g2t::testing::allocation_count();
    for (int i = 0; i < 3; ++i) {
        frame(files, library);
    }
    CHECK(g2t::testing::allocation_count() == before);
    CHECK(library.downloads_in_flight() == 2);

    // Everything in: idle frames.
    files.simulate_network({});
    for (int i = 0; i < 6; ++i) {
        frame(files, library);
    }
    before = g2t::testing::allocation_count();
    for (int i = 0; i < 3; ++i) {
        frame(files, library);
    }
    CHECK(g2t::testing::allocation_count() == before);
}
