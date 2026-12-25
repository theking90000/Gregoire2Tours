// The game's sound files as the game reads them: assets/sounds.json and
// every OGG, decoded by stb_vorbis (not by sox, which `just sounds` checks
// with): exactly the frames the catalog says, the music's loops included.
#include <g2t/audio/live_mixer.hpp>
#include <g2t/audio/sound_bank.hpp>
#include <g2t/audio/sound_catalog.hpp>
#include <g2t/audio/vorbis.hpp>
#include <g2t/platform/file.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string>

using namespace g2t;
using namespace g2t::audio;

namespace {

std::string assets_root() {
    return std::string(G2T_SOURCE_DIR) + "assets/";
}

} // namespace

TEST_CASE("sound files: the bank loads every sound of the catalog, at its exact length") {
    platform::FileLoader files{assets_root()};
    LiveMixer            mixer;
    SoundBank            bank(files, mixer, {.decode_budget = 0.05});
    for (int frame = 0; frame < 10'000 && !bank.settled(); ++frame) {
        files.update();
        bank.update();
    }
    REQUIRE(bank.settled());
    const SoundCatalog* catalog = bank.catalog();
    REQUIRE(catalog != nullptr);
    CHECK(catalog->entries().size() == 26); // C17's 21, C37's five celebrations
    REQUIRE(catalog->coin_steps().size() == 1);
    CHECK(catalog->coin_steps().front() == 0);
    for (usize i = 0; i < catalog->entries().size(); ++i) {
        const SoundEntry& entry = catalog->entries()[i];
        CAPTURE(entry.name);
        const SoundId sound{static_cast<u16>(i)};
        CHECK(bank.state(sound) == SoundState::Ready);
        CHECK(mixer.clip_frames(sound) == entry.frames);
        CHECK(entry.channels == (entry.kind == SoundKind::Music ? 2u : 1u));
    }
    // The music's clock (C17 decision 16): 18 bars, 18 bars, 6 bars of 73 500 frames.
    CHECK(mixer.clip_frames(bank.find(asset_id("music.menu"))) == 1'323'000);
    CHECK(mixer.clip_frames(bank.find(asset_id("music.race"))) == 1'323'000);
    CHECK(mixer.clip_frames(bank.find(asset_id("music.jet-chase"))) == 441'000);
    CHECK(bank.essentials_settled());
}

TEST_CASE("sound files: a skipped sound is never loaded, and counts as settled") {
    platform::FileLoader files{assets_root()};
    LiveMixer            mixer;
    SoundBank bank(files, mixer, {.decode_budget = 0.05, .skip = {asset_id("loop.engine")}});
    for (int frame = 0; frame < 10'000 && !bank.settled(); ++frame) {
        files.update();
        bank.update();
    }
    REQUIRE(bank.settled());
    CHECK(bank.essentials_settled());
    const SoundId engine = bank.find(asset_id("loop.engine"));
    CHECK(bank.state(engine) == SoundState::Skipped);
    CHECK_FALSE(mixer.has_clip(engine));
    CHECK(bank.state(bank.find(asset_id("sfx.coin"))) == SoundState::Ready);
}

TEST_CASE("sound files: a sound asked first is decoded before all others") {
    platform::FileLoader files{assets_root()};
    LiveMixer            mixer;
    SoundBank            bank(files, mixer, {.first = {asset_id("music.menu")}});
    for (int frame = 0; frame < 10'000 && !bank.settled(); ++frame) {
        files.update();
        bank.update();
        const SoundCatalog* catalog = bank.catalog();
        if (catalog == nullptr ||
            bank.state(bank.find(asset_id("music.menu"))) == SoundState::Ready) {
            continue;
        }
        // Until the menus' music is in, nothing else is.
        for (usize i = 0; i < catalog->entries().size(); ++i) {
            CAPTURE(catalog->entries()[i].name);
            CHECK(bank.state({static_cast<u16>(i)}) != SoundState::Ready);
        }
    }
    CHECK(bank.settled());
}

TEST_CASE("sound files: a missing catalog leaves the game silent, without failing") {
    platform::FileLoader files{std::string(G2T_TEST_DATA_DIR)};
    LiveMixer            mixer;
    SoundBank            bank(files, mixer, {.catalog_path = "no-such-sounds.json"});
    for (int frame = 0; frame < 10 && !bank.settled(); ++frame) {
        files.update();
        bank.update();
    }
    CHECK(bank.settled());
    CHECK(bank.essentials_settled());
    CHECK(bank.catalog() == nullptr);
    CHECK_FALSE(bank.find(asset_id("sfx.coin")).is_valid());
}

TEST_CASE("sound files: once settled, the bank's update each frame never allocates") {
    platform::FileLoader files{assets_root()};
    LiveMixer            mixer;
    SoundBank            bank(files, mixer, {.decode_budget = 0.05});
    for (int frame = 0; frame < 10'000 && !bank.settled(); ++frame) {
        files.update();
        bank.update();
    }
    REQUIRE(bank.settled());
    const usize before = testing::allocation_count();
    for (int frame = 0; frame < 100; ++frame) {
        files.update();
        bank.update();
    }
    CHECK(testing::allocation_count() == before);
}

TEST_CASE("sound files: a file of another length than the catalog's is refused undecoded") {
    // A real OGG of 1 323 000 frames that the catalog says has 441 000: the
    // bank refuses it from its headers, before taking its samples' memory
    // (a bogus length could ask for a gigabyte).
    const auto root = std::filesystem::temp_directory_path() / "g2t-sound-length-test";
    std::filesystem::create_directories(root / "sounds");
    std::filesystem::copy_file(assets_root() + "sounds/music-race.ogg", root / "sounds/long.ogg",
                               std::filesystem::copy_options::overwrite_existing);
    std::ofstream(root / "sounds.json")
        << R"({"version": 1, "sampleRate": 44100, "coinSteps": [], "sounds": [
            {"id": "music.long", "file": "sounds/long.ogg", "kind": "music", "volume": 1,
             "channels": 2, "frames": 441000, "essential": false}]})";
    platform::FileLoader files{root.string()};
    LiveMixer            mixer;
    SoundBank            bank(files, mixer);
    for (int frame = 0; frame < 1'000 && !bank.settled(); ++frame) {
        files.update();
        bank.update();
    }
    REQUIRE(bank.settled());
    const SoundId sound = bank.find(asset_id("music.long"));
    CHECK(bank.state(sound) == SoundState::Failed);
    CHECK_FALSE(mixer.has_clip(sound));
    std::filesystem::remove_all(root);
}

TEST_CASE("sound files: a broken file is refused with its name") {
    std::array<std::byte, 64> garbage{};
    const auto                clip = decode_vorbis(garbage, "sounds/broken.ogg");
    REQUIRE_FALSE(clip.has_value());
    CHECK(clip.error().find("sounds/broken.ogg") != std::string::npos);
}

TEST_CASE("sound catalog: errors name the file, the sound and the field") {
    const auto parse = [](std::string_view json) {
        return SoundCatalog::parse(json, "sounds.json");
    };
    CHECK_FALSE(parse("not json").has_value());
    CHECK(parse(R"({"version": 2, "sampleRate": 44100, "coinSteps": [], "sounds": []})").error() ==
          "sounds.json: version: expected 1");
    CHECK(parse(R"({"version": 1, "sampleRate": 48000, "coinSteps": [], "sounds": []})")
              .error()
              .starts_with("sounds.json: sampleRate"));
    const auto bad_volume = parse(R"({"version": 1, "sampleRate": 44100, "coinSteps": [0, 2],
        "sounds": [{"id": "sfx.coin", "file": "sounds/sfx-coin.ogg", "kind": "effect",
                    "volume": 1.5, "channels": 1, "frames": 100, "essential": true}]})");
    CHECK(bad_volume.error() ==
          R"(sounds.json: sounds[0] "sfx.coin": volume: expected a number in [0, 1])");
    const auto twice = parse(R"({"version": 1, "sampleRate": 44100, "coinSteps": [],
        "sounds": [{"id": "a", "file": "a.ogg", "kind": "loop", "volume": 1, "channels": 1, "frames": 1, "essential": true},
                   {"id": "a", "file": "b.ogg", "kind": "music", "volume": 1, "channels": 2, "frames": 1, "essential": false}]})");
    CHECK(twice.error().ends_with("id: twice in the list (or the same hash)"));
    const auto good = parse(R"({"version": 1, "sampleRate": 44100, "coinSteps": [0, 2],
        "sounds": [{"id": "a", "file": "a.ogg", "kind": "loop", "volume": 0.5, "channels": 1, "frames": 10, "essential": true}]})");
    REQUIRE(good.has_value());
    CHECK(good->find(asset_id("a")) == SoundId{0});
    CHECK(good->entry({0}).kind == SoundKind::Loop);
    CHECK(good->entry({0}).volume == 0.5f);
}

TEST_CASE("sound files: two biomes sharing a track keep it, leaving it permits a reload") {
    platform::FileLoader files{assets_root()};
    LiveMixer            mixer;
    SoundBank  bank(files, mixer,
                    {.decode_budget  = 0.05,
                     .fallback_music = asset_id("music.race"),
                     .resident_music = {asset_id("music.menu"), asset_id("music.jet-chase")}});
    const auto race = asset_id("music.race");
    const auto menu = asset_id("music.menu");
    const auto tick = [&](AssetId current, AssetId next) {
        files.update();
        bank.keep_music(current, next);
        bank.update();
        mixer.send();
        std::array<f32, 256> output{};
        mixer.render(output);
    };
    for (int i = 0; i < 500 && !bank.settled(); ++i) {
        tick(menu, menu);
    }
    const auto id = bank.find(race);
    REQUIRE(bank.state(id) == SoundState::Skipped);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 100 && !mixer.has_clip(id); ++j) {
            tick(menu, race);
        }
        REQUIRE(mixer.has_clip(id));
        tick(race, race);
        CHECK(mixer.mixer().has_clip(id));
        tick(menu, menu);
        tick(menu, menu);
        CHECK_FALSE(mixer.mixer().has_clip(id));
        CHECK(bank.state(id) == SoundState::Skipped);
    }
}
