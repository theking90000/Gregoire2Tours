#include <g2t/save/documents.hpp>
#include <g2t/save/json_document.hpp>

#include "support/save_data.hpp"
#include <doctest/doctest.h>
#include <yyjson.h>

#include <array>
#include <limits>
#include <string>
#include <string_view>

using namespace g2t;
using save::ReadProblem;

namespace {

[[nodiscard]] std::string replaced(std::string text, std::string_view from, std::string_view to) {
    const usize at = text.find(from);
    REQUIRE(at != std::string::npos);
    text.replace(at, from.size(), to);
    return text;
}

[[nodiscard]] std::string without_line(std::string text, std::string_view containing) {
    const usize at    = text.find(containing);
    const usize begin = text.rfind('\n', at);
    const usize end   = text.find('\n', at);
    REQUIRE(at != std::string::npos);
    text.erase(begin, end - begin);
    // The member before it was followed by a comma, which JSON refuses last.
    const usize comma = text.find_last_not_of(" \n", begin - 1);
    if (text[comma] == ',') {
        text.erase(comma, 1);
    }
    return text;
}

// A document kind of the tests, at version 3, to try a chain of migrations:
// 1 → 2 renames `coins` to `coins_earned`; 2 → 3 moves `best` into
// `records.score`.
bool rename_coins(yyjson_mut_doc* document, yyjson_mut_val* root) noexcept {
    return yyjson_mut_obj_rename_key(document, root, "coins", "coins_earned");
}

bool move_best(yyjson_mut_doc* document, yyjson_mut_val* root) noexcept {
    yyjson_mut_val* best = yyjson_mut_obj_remove_key(root, "best");
    if (!yyjson_mut_is_uint(best)) {
        return false;
    }
    yyjson_mut_val* records = yyjson_mut_obj_add_obj(document, root, "records");
    return yyjson_mut_obj_add_val(document, records, "score", best);
}

constexpr std::array kChainMigrations{
    save::Migration{.from = 2, .migrate = move_best},
    save::Migration{.from = 1, .migrate = rename_coins},
};
constexpr save::Format kChain{.name = "chain", .version = 3, .migrations = kChainMigrations};

[[nodiscard]] u64 uint_at(const yyjson_mut_val* object, const char* key) {
    const yyjson_mut_val* value = yyjson_mut_obj_get(object, key);
    REQUIRE(yyjson_mut_is_uint(value));
    return yyjson_mut_get_uint(value);
}

} // namespace

TEST_CASE("documents: settings are written as the sample, and read back") {
    const std::string text =
        save::write_settings(testing::sample_settings(), testing::sample_info());
    CHECK(text == testing::test_data("save/settings.v1.json"));

    const auto read = save::read_settings(text);
    REQUIRE(read);
    CHECK(read->content == testing::sample_settings());
    CHECK(read->info == testing::sample_info());
    CHECK(read->checked);
    CHECK_FALSE(read->newer);
    CHECK(read->content.flag("music", false));
    CHECK_FALSE(read->content.flag("effects", true));
    CHECK(read->content.flag("absent", true));
    CHECK(read->content.flag("quality", true)); // not a switch: the fallback
    CHECK(read->content.word("quality") == "high");
    CHECK(read->content.word("music").empty()); // not a word
    CHECK_FALSE(read->content.number("music").has_value());
}

TEST_CASE("documents: a setting read as a number or a word, erased") {
    save::Settings settings;
    settings.set("level", i64{3});
    settings.set("ratio", 0.5);
    CHECK(settings.number("level") == 3);
    CHECK_FALSE(settings.number("ratio").has_value()); // not a whole number
    CHECK_FALSE(settings.number("absent").has_value());
    CHECK(settings.word("level").empty());
    CHECK(settings.has("level"));
    CHECK(settings.erase("level"));
    CHECK_FALSE(settings.has("level"));
    CHECK_FALSE(settings.erase("level"));
    // Whole numbers come back as such from the text.
    const auto read = save::read_settings(save::write_settings(settings, testing::sample_info()));
    REQUIRE(read);
    CHECK(read->content == settings);
}

TEST_CASE("documents: the profile is written as the sample, and read back") {
    const std::string text = save::write_profile(testing::sample_profile(), testing::sample_info());
    CHECK(text == testing::test_data("save/profile.v1.json"));

    const auto read = save::read_profile(text);
    REQUIRE(read);
    CHECK(read->content == testing::sample_profile());
    CHECK(read->info == testing::sample_info());
}

TEST_CASE("documents: numbers of every kind survive the checksum") {
    save::Settings settings;
    settings.set("volume", 0.65);
    settings.set("third", 1.0 / 3.0);
    settings.set("negative", i64{-42});
    settings.set("large", i64{9'007'199'254'740'993});
    settings.set("text", std::string("Grégoire \"2\" Tours\n"));
    const auto read = save::read_settings(save::write_settings(settings, testing::sample_info()));
    REQUIRE(read);
    CHECK(read->content == settings);
}

TEST_CASE("documents: a number that is not one is written null, never refused") {
    save::Settings settings;
    settings.set("broken", std::numeric_limits<f64>::quiet_NaN());
    settings.set("far", std::numeric_limits<f64>::infinity());
    settings.set("kept", true);
    const std::string text = save::write_settings(settings, testing::sample_info());
    CHECK(text.find("\"broken\": null") != std::string::npos);
    const auto read = save::read_settings(text);
    REQUIRE(read);
    CHECK(read->content.values.size() == 1); // null is no setting
    CHECK(read->content.flag("kept", false));
}

TEST_CASE("documents: spaces added by hand do not matter, a changed value does") {
    const std::string text = testing::test_data("save/profile.v1.json");
    CHECK(save::read_profile(replaced(text, "\"best\": {", "\"best\" :   {\n\n")));

    const auto changed = save::read_profile(replaced(text, "18250", "99999"));
    REQUIRE_FALSE(changed);
    CHECK(changed.error().problem == ReadProblem::BadChecksum);
}

TEST_CASE("documents: a document without its checksum was edited by hand: taken") {
    const std::string text = without_line(
        replaced(testing::test_data("save/profile.v1.json"), "18250", "99999"), "\"checksum\"");
    const auto read = save::read_profile(text);
    REQUIRE(read);
    CHECK_FALSE(read->checked);
    CHECK(read->content.best_of("best_score") == 99'999);
}

TEST_CASE("documents: what cannot be read says why") {
    const std::string text = testing::test_data("save/settings.v1.json");
    CHECK(save::read_settings(text.substr(0, text.size() / 2)).error().problem ==
          ReadProblem::NotJson);
    CHECK(save::read_settings("").error().problem == ReadProblem::NotJson);
    CHECK(save::read_settings("[1, 2]").error().problem == ReadProblem::NotADocument);
    CHECK(save::read_settings(R"({"values": {}})").error().problem == ReadProblem::NotADocument);
    CHECK(save::read_settings(R"({"document": "settings", "version": 0})").error().problem ==
          ReadProblem::NotADocument);
    CHECK(save::read_settings(testing::test_data("save/profile.v1.json")).error().problem ==
          ReadProblem::OtherDocument);
    CHECK(save::read_settings(replaced(text, "crc32:", "crc32:z")).error().problem ==
          ReadProblem::BadChecksum);
    const auto error = save::read_settings(replaced(text, "\"music\": true", "\"music\": false"));
    REQUIRE_FALSE(error);
    CHECK(error.error().detail.starts_with("settings: checksum "));
    CHECK_FALSE(save::name(ReadProblem::BadChecksum).empty());
}

TEST_CASE("documents: a newer version is read as far as possible") {
    // A future game: version 7, a new section, a field of another shape.
    std::string text = without_line(testing::test_data("save/profile.v1.json"), "\"checksum\"");
    text             = replaced(text, "\"version\": 1", "\"version\": 7");
    text = replaced(text, "\"best\": {", "\"pets\": {\"cat\": 1},\n  \"best\": {\"rank\": [1],");
    const auto read = save::read_profile(text);
    REQUIRE(read);
    CHECK(read->newer);
    CHECK(read->info.version == 7);
    CHECK(read->content.best_of("best_score") == 18'250);
    CHECK_FALSE(read->content.best.contains("rank"));
    CHECK(read->content.has("planes", "plane.jet"));
}

TEST_CASE("documents: migrations bring each old version up to date, one step at a time") {
    // A sample of each old version (tests/data/save/chain.v*.json).
    const auto from_1 = save::read_document(testing::test_data("save/chain.v1.json"), kChain);
    REQUIRE(from_1);
    CHECK(from_1->info().version == 1);
    CHECK_FALSE(from_1->newer());
    CHECK(uint_at(from_1->root(), "coins_earned") == 120);
    CHECK(yyjson_mut_obj_get(from_1->root(), "coins") == nullptr);
    CHECK(uint_at(yyjson_mut_obj_get(from_1->root(), "records"), "score") == 900);

    const auto from_2 = save::read_document(testing::test_data("save/chain.v2.json"), kChain);
    REQUIRE(from_2);
    CHECK(uint_at(from_2->root(), "coins_earned") == 75);
    CHECK(uint_at(yyjson_mut_obj_get(from_2->root(), "records"), "score") == 400);

    // Written again, it is a version 3 document: nothing to migrate.
    const std::string rewritten = save::write_document(*from_1);
    CHECK(rewritten.find("\"version\": 3") != std::string::npos);
    const auto again = save::read_document(rewritten, kChain);
    REQUIRE(again);
    CHECK(again->info().version == 3);
    CHECK(uint_at(again->root(), "coins_earned") == 120);
}

TEST_CASE("documents: a missing or failing migration is reported") {
    static constexpr std::array   kOnlyFirst{save::Migration{.from = 1, .migrate = rename_coins}};
    static constexpr save::Format kGap{.name = "chain", .version = 3, .migrations = kOnlyFirst};
    const auto gap = save::read_document(testing::test_data("save/chain.v2.json"), kGap);
    REQUIRE_FALSE(gap);
    CHECK(gap.error().problem == ReadProblem::NoMigration);

    // move_best refuses a `best` that is not a number.
    std::string text  = without_line(testing::test_data("save/chain.v2.json"), "\"checksum\"");
    text              = replaced(text, R"("best": 400)", R"("best": "none")");
    const auto failed = save::read_document(text, kChain);
    REQUIRE_FALSE(failed);
    CHECK(failed.error().problem == ReadProblem::MigrationFailed);
}

TEST_CASE("documents: dates are written in UTC and read back") {
    CHECK(save::format_utc(testing::kSampleTime) == "2026-12-14T18:03:27Z");
    CHECK(save::format_utc(0) == "1970-01-01T00:00:00Z");
    CHECK(save::parse_utc("2026-12-14T18:03:27Z") == testing::kSampleTime);
    CHECK(save::parse_utc("2024-02-29T23:59:59Z") == 1'709'251'199);
    CHECK_FALSE(save::parse_utc("2025-02-29T00:00:00Z"));
    CHECK_FALSE(save::parse_utc("2026-12-14 18:03:27Z"));
    CHECK_FALSE(save::parse_utc("2026-12-14T24:00:00Z"));
    CHECK_FALSE(save::parse_utc(""));
}
