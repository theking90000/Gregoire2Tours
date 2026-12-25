#include <g2t/assets/catalog.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/view/biome_layout.hpp>

#include <doctest/doctest.h>
#include <support/world_data.hpp>

#include <format>
#include <fstream>
#include <optional>
#include <sstream>
#include <vector>

namespace g2t::testing {

std::string read_source_file(std::string_view path) {
    const std::ifstream file(std::string(G2T_SOURCE_DIR) + std::string(path), std::ios::binary);
    REQUIRE_MESSAGE(file.good(), "cannot read ", path);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

const view::CollisionShapes& game_shapes() {
    static const std::optional<view::CollisionShapes> shapes = [] {
        const auto catalog =
            assets::Catalog::parse(read_source_file("assets/catalog.json"), "catalog.json");
        REQUIRE(catalog.has_value());
        return view::collision_shapes(*catalog, asset_id("plane.airliner"));
    }();
    REQUIRE(shapes.has_value());
    return *shapes; // NOLINT(bugprone-unchecked-optional-access): REQUIRE stops before
}

namespace {

// "+1.4  ## ## .." lines, top to bottom, as JSON rows from the plane on.
std::string rows_json(std::string_view grid) {
    std::vector<std::string> rows;
    std::istringstream       lines{std::string(grid)};
    std::string              line;
    while (std::getline(lines, line)) {
        std::istringstream words(line);
        std::string        gap;
        std::string        cells[3];
        if (!(words >> gap)) {
            continue; // a blank line
        }
        words >> cells[0] >> cells[1] >> cells[2];
        rows.push_back(std::string(R"({"gap": )") + (gap[0] == '+' ? gap.substr(1) : gap) +
                       R"(, "cells": [")" + cells[0] + R"(", ")" + cells[1] + R"(", ")" + cells[2] +
                       R"("]})");
    }
    std::string json = "[";
    for (auto row = rows.rbegin(); row != rows.rend(); ++row) {
        json += (row == rows.rbegin() ? "" : ", ") + *row;
    }
    return json + "]";
}

} // namespace

std::string segments_json(std::initializer_list<TestSegment> segments) {
    std::string json  = R"({"version": 1, "world": {"cut": 260, "roof": 44, "steps": [11, 22, 33],
        "rampLength": 180, "duckBottom": 14.5, "loadBottom": 2}, "segments": [)";
    bool        first = true;
    for (const TestSegment& s : segments) {
        json += first ? "" : ", ";
        first = false;
        json += R"({"id": ")" + s.id + R"(", "family": ")" + (s.family.empty() ? s.id : s.family) +
                R"(", "variant": "base", "idea": "test", "motifs": [")" + s.motif + R"("])" +
                (s.lead > 0.0f ? std::format(R"(, "lead": {})", s.lead) : std::string()) +
                R"(, "biomes": ["cimes"], "difficulty": )" + std::to_string(s.difficulty) +
                R"(, "intensity": ")" + s.intensity + R"(", "reaction": ")" + s.reaction +
                R"(", "rows": )" + rows_json(s.grid) + "}";
    }
    return json + "]}";
}

world::SegmentLibrary test_library(std::initializer_list<TestSegment> segments) {
    auto library = world::SegmentLibrary::parse(segments_json(segments), "test.json");
    if (!library) {
        FAIL(library.error().message);
    }
    return std::move(*library); // NOLINT(bugprone-unchecked-optional-access): FAIL stops before
}

world::SegmentLibrary game_library() {
    auto library = world::SegmentLibrary::parse(read_source_file("assets/world/segments.json"),
                                                "segments.json");
    if (!library) {
        FAIL(library.error().message);
    }
    return std::move(*library); // NOLINT(bugprone-unchecked-optional-access): FAIL stops before
}

std::vector<world::BiomeLayout> playable_biomes(const world::SegmentLibrary& library) {
    const auto list =
        world::read_biomes(read_source_file("assets/world/biomes.json"), "biomes.json");
    REQUIRE(list);
    const auto catalog = assets::Catalog::parse(read_source_file("assets/catalog.json"), "catalog");
    REQUIRE(catalog);
    std::vector<world::BiomeLayout> layouts;
    for (const auto& name : list->playable) {
        const auto biome =
            world::read_biome(read_source_file("assets/world/biomes/" + name + ".json"), name);
        REQUIRE(biome);
        REQUIRE(biome->name == name);
        auto layout = view::biome_layout(*biome, library, *catalog);
        REQUIRE(layout);
        layouts.push_back(std::move(*layout));
    }
    return layouts;
}

world::WorldSettings harbor_start(const world::SegmentLibrary& library,
                                  sim::FlightSettings&         flight) {
    world::WorldSettings settings;
    REQUIRE(world::read_difficulty(read_source_file("assets/world/difficulty.json"), "difficulty",
                                   flight, settings));
    settings.biomes = playable_biomes(library);
    REQUIRE(settings.biomes.size() >= 2);
    REQUIRE(settings.biomes.at(0).segments == "cimes");
    REQUIRE(settings.biomes.at(1).segments == "port");
    settings.biomes.resize(2);
    settings.first_biome = 1;
    return settings;
}

} // namespace g2t::testing
