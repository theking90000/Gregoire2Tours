#include <g2t/ui/text.hpp>
#include <g2t/view/changelog.hpp>

#include <doctest/doctest.h>
#include <support/ui_data.hpp>

#include <algorithm>
#include <utility>

using namespace g2t;
using view::Changelog;
using view::ChangelogKind;

TEST_CASE("changelog: the Markdown CHANGELOG.md uses, read as it is") {
    const Changelog log = Changelog::parse("# Nouveautés\n"
                                           "\n"
                                           "## À venir\n"
                                           "\n"
                                           "- Des bonus à récupérer.\n"
                                           "- Une progression\n"
                                           "  sauvegardée.\n"
                                           "\n"
                                           "## 0.16.0 — Score et pause (12/12/2026)\r\n"
                                           "\r\n"
                                           "- Affichage du score.\r\n"
                                           "Un paragraphe.\n"
                                           "\n"
                                           "Un autre,\n"
                                           "sur deux lignes.\n");
    CHECK(log.title() == "Nouveautés");
    const auto lines = log.lines();
    REQUIRE(lines.size() == 6);
    CHECK(lines[0].kind == ChangelogKind::Section);
    CHECK(lines[0].text == "À venir");
    CHECK(lines[0].upcoming);
    CHECK(lines[1].kind == ChangelogKind::Item);
    CHECK(lines[1].text == "Des bonus à récupérer.");
    CHECK(lines[1].upcoming);
    CHECK(lines[2].text == "Une progression sauvegardée."); // its continuation joined
    CHECK(lines[3].kind == ChangelogKind::Version);
    CHECK(lines[3].text == "0.16.0 — Score et pause");
    CHECK(lines[3].date == "12/12/2026");
    CHECK_FALSE(lines[3].upcoming);
    CHECK(lines[4].kind == ChangelogKind::Item);
    CHECK(lines[4].text == "Affichage du score. Un paragraphe."); // a lazy continuation
    CHECK_FALSE(lines[4].upcoming);
    CHECK(lines[5].kind == ChangelogKind::Text);
    CHECK(lines[5].text == "Un autre, sur deux lignes.");
    CHECK(log.words() >= 20);
}

TEST_CASE("changelog: a heading without a date is a section, its date only in parentheses") {
    const Changelog log   = Changelog::parse("## Bientôt\n- a\n## 1.0.0 (modifié)\n- b\n");
    const auto      lines = log.lines();
    REQUIRE(lines.size() == 4);
    CHECK(lines[0].kind == ChangelogKind::Section);
    CHECK_FALSE(lines[0].upcoming); // only « À venir » is upcoming
    CHECK(lines[2].kind == ChangelogKind::Section);
    CHECK(lines[2].text == "1.0.0 (modifié)");
    CHECK(Changelog::parse("").lines().empty());
}

TEST_CASE("changelog: its views survive a move") {
    Changelog       log   = Changelog::parse("## À venir\n- court\n");
    const Changelog moved = std::move(log);
    REQUIRE(moved.lines().size() == 2);
    CHECK(moved.lines()[1].text == "court");
}

TEST_CASE("changelog: CHANGELOG.md, read through the game's path, parses as expected") {
    const Changelog log = Changelog::parse(testing::changelog_text());
    CHECK(log.title() == "Nouveautés");
    const auto lines = log.lines();
    REQUIRE_FALSE(lines.empty());
    CHECK(lines.front().kind == ChangelogKind::Section);
    CHECK(lines.front().text == view::kUpcomingSection);
    usize versions = 0;
    for (const view::ChangelogLine& line : lines) {
        CHECK(line.kind != ChangelogKind::Text); // nothing the parser does not know
        if (line.kind == ChangelogKind::Version) {
            ++versions;
            CHECK_FALSE(line.date.empty());
            CHECK_FALSE(line.upcoming);
        }
    }
    CHECK(versions >= 16);
    CHECK(std::ranges::any_of(lines, [](const view::ChangelogLine& line) {
        return line.kind == ChangelogKind::Version &&
               line.text == "0.1.0 — Fluidité des déplacements";
    }));
}

TEST_CASE("changelog: every character of CHANGELOG.md is in Titan One's atlas") {
    const ui::Font&        font = testing::game_font().font;
    const std::string_view text = testing::changelog_text();
    for (usize at = 0; at < text.size();) {
        const u32 code = ui::decode_utf8(text, at);
        if (code == '\n' || code == '\r') {
            continue;
        }
        INFO("U+" << std::hex << code);
        CHECK(font.glyph(code).code == code);
    }
}
