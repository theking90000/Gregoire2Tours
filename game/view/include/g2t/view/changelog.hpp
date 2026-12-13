#pragma once

#include <g2t/core/types.hpp>

#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace g2t::view {

// What a line of the changelog is.
enum class ChangelogKind : u8 {
    Section, // a heading without a date: « À venir »
    Version, // a version's heading: « 0.16.0 — Score et pause », its date apart
    Item,    // a line of a list (« - »), its continuation lines joined
    Text,    // any other paragraph, as it is
};

struct ChangelogLine {
    ChangelogKind    kind = ChangelogKind::Text;
    std::string_view text;
    std::string_view date;             // a version's (« 12/12/2026 »), empty otherwise
    bool             upcoming = false; // under « À venir »: not in the game yet
};

// The player's changelog (CHANGELOG.md, docs/ROADMAP.md §1, « Versions et
// journal des nouveautés »), read as it is for the « Nouveautés » screen
// (C13 T5). Only the Markdown the file uses: `# Title` (the file's title,
// kept apart), `## Heading` (a version when it ends with its date in
// parentheses, `## 0.16.0 — Score et pause (12/12/2026)`; « À venir »
// otherwise, and what follows it is upcoming), `- item` (indented lines
// continue it), blank lines between blocks; any other line is a paragraph.
// No inline markup. Parsed once, at load; its views stay valid when the
// changelog moves.
class Changelog {
public:
    [[nodiscard]] static Changelog parse(std::string_view markdown);

    [[nodiscard]] std::string_view               title() const noexcept { return title_; }
    [[nodiscard]] std::span<const ChangelogLine> lines() const noexcept { return lines_; }
    // How many words its texts hold in all: the most lines they can wrap to.
    [[nodiscard]] usize words() const noexcept { return words_; }

private:
    // The joined texts, on the heap: the lines' views into it survive a move.
    std::unique_ptr<std::string> text_ = std::make_unique<std::string>();
    std::string_view             title_;
    std::vector<ChangelogLine>   lines_;
    usize                        words_ = 0;
};

// The section the parser marks upcoming (CHANGELOG.md's own words).
inline constexpr std::string_view kUpcomingSection = "À venir";

} // namespace g2t::view
