#include <g2t/view/changelog.hpp>

#include <algorithm>
#include <optional>

namespace g2t::view {
namespace {

[[nodiscard]] bool is_space(char c) noexcept {
    return c == ' ' || c == '\t' || c == '\r';
}

[[nodiscard]] std::string_view trimmed(std::string_view text) noexcept {
    while (!text.empty() && is_space(text.front())) {
        text.remove_prefix(1);
    }
    while (!text.empty() && is_space(text.back())) {
        text.remove_suffix(1);
    }
    return text;
}

// « 12/12/2026 »: digits and slashes.
[[nodiscard]] bool is_date(std::string_view text) noexcept {
    return !text.empty() &&
           std::ranges::all_of(text, [](char c) { return (c >= '0' && c <= '9') || c == '/'; });
}

[[nodiscard]] usize words_in(std::string_view text) noexcept {
    return text.empty() ? 0 : 1 + static_cast<usize>(std::ranges::count(text, ' '));
}

// A part of the joined text, before the views are taken (the text grows).
struct Part {
    usize at   = 0;
    usize size = 0;
};

struct Entry {
    ChangelogKind kind = ChangelogKind::Text;
    Part          text{};
    Part          date{};
    bool          upcoming = false;
};

} // namespace

Changelog Changelog::parse(std::string_view markdown) {
    Changelog    changelog;
    std::string& out = *changelog.text_;
    out.reserve(markdown.size());
    const auto add = [&](std::string_view text) {
        const Part part{.at = out.size(), .size = text.size()};
        out.append(text);
        return part;
    };

    std::vector<Entry>   entries;
    std::optional<Part>  title;
    std::optional<usize> open; // the item or paragraph a line may continue
    bool                 upcoming = false;
    std::string_view     rest     = markdown;
    while (!rest.empty()) {
        const usize            end  = std::min(rest.find('\n'), rest.size());
        const std::string_view raw  = rest.substr(0, end);
        const std::string_view line = trimmed(raw);
        rest.remove_prefix(std::min(end + 1, rest.size()));

        if (line.empty()) {
            open.reset();
        } else if (line.starts_with("# ")) {
            title = add(trimmed(line.substr(2)));
            open.reset();
        } else if (line.starts_with("## ")) {
            std::string_view heading = trimmed(line.substr(3));
            const usize      paren   = heading.rfind('(');
            if (heading.ends_with(')') && paren != std::string_view::npos &&
                is_date(heading.substr(paren + 1, heading.size() - paren - 2))) {
                const std::string_view date = heading.substr(paren + 1, heading.size() - paren - 2);
                heading                     = trimmed(heading.substr(0, paren));
                const Part text             = add(heading);
                entries.push_back(
                    {.kind = ChangelogKind::Version, .text = text, .date = add(date)});
                upcoming = false;
            } else {
                upcoming = heading == kUpcomingSection;
                entries.push_back(
                    {.kind = ChangelogKind::Section, .text = add(heading), .upcoming = upcoming});
            }
            open.reset();
        } else if (line.starts_with("- ") || line.starts_with("* ")) {
            entries.push_back({
                .kind     = ChangelogKind::Item,
                .text     = add(trimmed(line.substr(2))),
                .upcoming = upcoming,
            });
            open = entries.size() - 1;
        } else if (open && entries.at(*open).text.at + entries.at(*open).text.size == out.size()) {
            // A line that continues the item or the paragraph just read.
            out.push_back(' ');
            out.append(line);
            entries.at(*open).text.size += line.size() + 1;
        } else {
            entries.push_back(
                {.kind = ChangelogKind::Text, .text = add(line), .upcoming = upcoming});
            open = entries.size() - 1;
        }
    }

    // The text is whole: views into it now.
    const auto view = [&](const Part& part) {
        return std::string_view(out).substr(part.at, part.size);
    };
    if (title) {
        changelog.title_ = view(*title);
    }
    changelog.lines_.reserve(entries.size());
    for (const Entry& entry : entries) {
        const ChangelogLine line{
            .kind     = entry.kind,
            .text     = view(entry.text),
            .date     = view(entry.date),
            .upcoming = entry.upcoming,
        };
        changelog.words_ += words_in(line.text) + words_in(line.date);
        changelog.lines_.push_back(line);
    }
    return changelog;
}

} // namespace g2t::view
