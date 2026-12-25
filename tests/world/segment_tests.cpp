#include <g2t/world/segment.hpp>

#include <doctest/doctest.h>
#include <support/world_data.hpp>

#include <string>
#include <utility>

using namespace g2t;
using testing::segments_json;
using world::Surface;
using world::Thing;

namespace {

// The error the parser gives for one segment, or "" if it parses.
std::string error_of(const testing::TestSegment& segment) {
    const auto library = world::SegmentLibrary::parse(segments_json({segment}), "test.json");
    return library ? std::string() : library.error().message;
}

} // namespace

TEST_CASE("segments: cells in the notation") {
    const auto roof = world::parse_cell("==");
    REQUIRE(roof.has_value());
    CHECK(roof->surface == Surface::Roof);
    CHECK(roof->thing == Thing::None);

    const auto tower = world::parse_cell("##");
    REQUIRE(tower.has_value());
    CHECK(tower->surface == Surface::Tower);

    const auto heli = world::parse_cell("=H");
    REQUIRE(heli.has_value());
    CHECK(heli->surface == Surface::Roof);
    CHECK(heli->thing == Thing::Helicopter);

    const auto coins = world::parse_cell(".Ao");
    REQUIRE(coins.has_value());
    CHECK(coins->thing == Thing::Mast);
    CHECK(coins->extra == world::Extra::Coins);
    CHECK(world::notation(*coins) == ".Ao");
    CHECK(world::notation(*roof) == "==");

    for (const char* bad : {"x.", ".x", "#.", ".#", "=/", "/=", "...", "..x", ".", "====", ""}) {
        CAPTURE(bad);
        CHECK_FALSE(world::parse_cell(bad).has_value());
    }
    CHECK(world::parse_cell(".Q").error().contains("unknown object 'Q'"));

    const auto bridge = world::parse_cell("=P"); // C08
    REQUIRE(bridge.has_value());
    CHECK(bridge->thing == Thing::Skybridge);
    CHECK(world::notation(*bridge) == "=P");
    for (const auto& [text, thing] :
         {std::pair{".s", Thing::LowScaffold}, std::pair{"=S", Thing::HighScaffold}}) {
        const auto scaffold = world::parse_cell(text); // C08 T3
        REQUIRE(scaffold.has_value());
        CHECK(scaffold->thing == thing);
        CHECK(world::notation(*scaffold) == text);
    }
}

TEST_CASE("segments: a valid file parses, with its entry and exit") {
    const world::SegmentLibrary library = testing::test_library({
        {"gate", "+0.9  ## .. ##"},
        {
            "climb",
            R"(
            +1.4  == == ==
            +1.0  .. // ..
         )",
            "steady",
            "tight",
            2,
        },
    });
    REQUIRE(library.size() == 2);
    const world::Segment& gate = library[0];
    CHECK(gate.id == "gate");
    CHECK(gate.rows.size() == 1);
    CHECK(gate.rows[0].gap == doctest::Approx(0.9));
    CHECK(gate.entry.open == 0b010);
    CHECK(gate.exit.open == 0b010);

    const world::Segment& climb = library[1];
    CHECK(climb.intensity == world::Intensity::Steady);
    CHECK(climb.reaction == world::Reaction::Tight);
    CHECK(climb.difficulty == 2);
    REQUIRE(climb.rows.size() == 2); // from the plane on
    CHECK(climb.rows[0].cells[1].surface == Surface::Ramp);
    CHECK(climb.rows[1].cells[0].surface == Surface::Roof);
    CHECK_FALSE(climb.entry.roof[1]); // a ramp starts from the floor
    CHECK(climb.exit.roof[0]);
    CHECK(climb.exit.roof[2]);
    CHECK(climb.duration() == doctest::Approx(2.4));
    CHECK(climb.lead == 0.0f); // not written: its reaction time (C09 T7)
    CHECK(gate.exit.free);     // its open lane has nothing in it (C09 T7)

    CHECK(library.find("climb").value_or(99) == 1);
    CHECK_FALSE(library.find("nowhere").has_value());
    CHECK(library.heights().roof == doctest::Approx(44.0));
    CHECK(library.heights().low_step == doctest::Approx(11.0));
    CHECK(library.heights().top_step == doctest::Approx(33.0));
}

TEST_CASE("segments: readable errors for badly written ones") {
    testing::TestSegment early{"x", "+1.0  .A .. .."};
    early.lead = 1.2f;
    CHECK(error_of(early).contains("lead: 1.20 s, more than its first gap (1.00 s)"));
    CHECK(error_of({"x", "+1.0  .. .Q .."})
              .contains("\"x\": row 1, lane C: \".Q\": unknown object 'Q'"));
    CHECK(error_of({"x", "+1.0  .. ..o. .."}).contains("lane C"));
    CHECK(error_of({"x", "+1.0  ## ## ##"}).contains("no way through"));
    CHECK(error_of({"x", R"(
            +1.4  .. .. ..
            +1.0  .. // ..
          )"})
              .contains("row 1, lane C: a ramp without a roof behind it"));
    CHECK(error_of({"x", R"(
            +0.6  == == ==
            +1.0  .. // ..
          )"})
              .contains("row 2: 0.60 s after a ramp"));
    CHECK(error_of({"x", R"(
            +0.5  .. == ..
            +0.5  .. 2. ..
          )"})
              .contains("a stair is 1, then 2, then 3, then a roof"));
    CHECK(error_of({"x", R"(
            +0.5  .. == ..
            +0.5  .. 2. ..
            +1.0  .. 1. ..
          )"})
              .contains("a stair is 1, then 2, then 3, then a roof"));
    CHECK(error_of({"x", "+1.0  .W .. .."}).contains("on a roof only"));
    CHECK(error_of({"x", "+1.0  ##o .. .."}).contains("lane G: no coins in a tower")); // C11
    CHECK(error_of({"ok", "+1.2  =Wo .. ==o\n+1.2  ==o .Ao //o\n+1.0  .Po .. .."}).empty());
    CHECK(error_of({"x", "+1.0  .. .G .."}).contains("crane's jib"));
    CHECK(error_of({"x", "+1.0  .G .G .G"}).contains("crane's jib"));
    // A skybridge comes from beside the grid too, over one to three lanes (C08).
    CHECK(error_of({"x", "+1.0  .. .P .."}).contains("a skybridge comes from beside the grid"));
    CHECK(error_of({"x", "+1.0  .P .. .P"}).contains("a skybridge comes from beside the grid"));
    CHECK(error_of({"x", "+1.0  .P =P .."}).contains("a skybridge is at one height"));
    // So do the scaffolds (C08 T3).
    CHECK(error_of({"x", "+1.0  .. .s .."}).contains("a low scaffold comes from beside the grid"));
    CHECK(error_of({"x", "+1.0  .S .. .S"}).contains("a high scaffold comes from beside the grid"));
    CHECK(error_of({"x", "+1.0  .s =s .."}).contains("a low scaffold is at one height"));
    CHECK(error_of({"x", "+1.0  /S .. .."}).contains("nothing stands on a ramp"));
    CHECK(error_of({"ok", "+1.0  .s .s .s"}).empty());
    CHECK(error_of({"ok", "+1.0  .s .. .S"}).empty());
    CHECK(error_of({"ok", "+1.0  .. =S =S"}).empty());
    CHECK(error_of({"x", "+1.0  /P .. .."}).contains("nothing stands on a ramp"));
    CHECK(error_of({"ok", "+1.0  .P .P .P"}).empty());
    CHECK(error_of({"ok", "+1.0  .. =P =P"}).empty());
    CHECK(error_of({"ok", "+1.0  .P .. .G"}).empty());
    CHECK(error_of({"x", R"(
            +0.2  .. .A ..
            +1.0  .. .. ..
          )"})
              .contains("row 2: a gap of 0.20 s"));
    CHECK(error_of({"x", "+1.0  .. // .."}).contains("not on the last row"));
    CHECK(error_of({"x", "+1.0  .. .G ..", "wild"}).contains("intensity: unknown value \"wild\""));
    CHECK(error_of({"ok", "+1.0  .G .G .."}).empty());
    CHECK(error_of({"ok", "+1.0  .. =W .H"}).empty());

    const auto wrong = world::SegmentLibrary::parse(R"({"version": 1, "world": {"cut": 260,
        "roof": 40, "steps": [11, 22, 33], "rampLength": 180, "duckBottom": 14.5, "loadBottom": 2},
        "segments": []})");
    REQUIRE_FALSE(wrong.has_value());
    CHECK(wrong.error().message.contains("flight grid"));
    CHECK_FALSE(world::SegmentLibrary::parse("{").has_value());
    CHECK(world::SegmentLibrary::parse(R"({"version": 9})").error().message.contains("version 9"));
}

TEST_CASE("segments: a helicopter needs its own empty departure lane") {
    for (const char* token : {".<", ".>", ".[", ".]"}) {
        const auto cell = world::parse_cell(token);
        REQUIRE(cell.has_value());
        CHECK(cell->thing == Thing::Helicopter);
        CHECK(world::notation(*cell) == token);
    }
    for (const char* bad :
         {"+1.4 .> .. ..", "+1.4 .. .. .[", "+1.4 .A .> ..", "+1.4 .< .. .]", "+1.4 .. => .."}) {
        CAPTURE(bad);
        CHECK(error_of({"bad", bad}).contains("empty neighbouring lane"));
    }
}
