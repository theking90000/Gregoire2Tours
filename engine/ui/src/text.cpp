#include <g2t/ui/text.hpp>

#include <algorithm>
#include <optional>

namespace g2t::ui {

namespace {

constexpr u32 kReplacement = 0xFFFD;

// The lines of one paragraph (no '\n'), greedily: as many words as fit.
class LineBreaker {
public:
    LineBreaker(const Font& font, f32 size, f32 width, std::span<std::string_view> lines) noexcept
        : font_(&font), size_(size), width_(width), lines_(lines) {}

    void paragraph(std::string_view text) noexcept {
        std::string_view line;
        usize            line_start = 0;
        for (usize at = 0; !full();) {
            const usize word_start = text.find_first_not_of(' ', at);
            if (word_start == std::string_view::npos) {
                break;
            }
            const usize word_end = std::min(text.find(' ', word_start), text.size());
            const auto  longer   = text.substr(line_start, word_end - line_start);
            if (line.empty()) {
                line_start = word_start;
                line       = text.substr(word_start, word_end - word_start);
            } else if (measure(*font_, longer, size_) <= width_) {
                line = longer;
            } else {
                emit(line);
                line_start = word_start;
                line       = text.substr(word_start, word_end - word_start);
            }
            at = word_end;
        }
        emit(line); // the last line; an empty paragraph is an empty line
    }

    [[nodiscard]] usize count() const noexcept { return count_; }

private:
    [[nodiscard]] bool full() const noexcept { return count_ >= lines_.size(); }

    void emit(std::string_view line) noexcept {
        if (!full()) {
            lines_[count_++] = line;
        }
    }

    const Font*                 font_; // not owned
    f32                         size_;
    f32                         width_;
    std::span<std::string_view> lines_;
    usize                       count_ = 0;
};

// The value of a continuation byte (10xxxxxx), or nothing.
[[nodiscard]] constexpr std::optional<u32> continuation(char byte) noexcept {
    const auto value = static_cast<u8>(byte);
    return (value & 0xC0u) == 0x80u ? std::optional<u32>(value & 0x3Fu) : std::nullopt;
}

// What a sequence's first byte says: its length, its first bits, and the
// smallest code point it may hold (a longer form than needed is malformed).
struct Sequence {
    usize length = 0;
    u32   bits   = 0;
    u32   least  = 0;
};

[[nodiscard]] constexpr std::optional<Sequence> sequence_of(u8 lead) noexcept {
    if ((lead & 0xE0u) == 0xC0u) {
        return Sequence{.length = 2, .bits = lead & 0x1Fu, .least = 0x80};
    }
    if ((lead & 0xF0u) == 0xE0u) {
        return Sequence{.length = 3, .bits = lead & 0x0Fu, .least = 0x800};
    }
    if ((lead & 0xF8u) == 0xF0u) {
        return Sequence{.length = 4, .bits = lead & 0x07u, .least = 0x10000};
    }
    return std::nullopt;
}

[[nodiscard]] constexpr bool is_scalar(u32 code) noexcept {
    return code <= 0x10FFFF && (code < 0xD800 || code > 0xDFFF); // not a surrogate
}

} // namespace

u32 decode_utf8(std::string_view text, usize& at) noexcept {
    const auto lead = static_cast<u8>(text[at]);
    if (lead < 0x80u) {
        ++at;
        return lead;
    }
    const std::optional<Sequence> sequence = sequence_of(lead);
    if (!sequence || text.size() - at < sequence->length) {
        ++at;
        return kReplacement;
    }
    u32 code = sequence->bits;
    for (usize i = 1; i < sequence->length; ++i) {
        const std::optional<u32> bits = continuation(text[at + i]);
        if (!bits) {
            ++at;
            return kReplacement;
        }
        code = (code << 6u) | *bits;
    }
    if (code < sequence->least || !is_scalar(code)) {
        ++at;
        return kReplacement;
    }
    at += sequence->length;
    return code;
}

f32 measure(const Font& font, std::string_view text, f32 size, Digits digits) noexcept {
    return layout_line(font, text, size, digits, [](const Glyph&, f32) {});
}

usize wrap(const Font& font, std::string_view text, f32 size, f32 width,
           std::span<std::string_view> lines) noexcept {
    LineBreaker breaker(font, size, width, lines);
    for (usize start = 0;;) {
        const usize newline = text.find('\n', start);
        breaker.paragraph(text.substr(start, newline - start));
        if (newline == std::string_view::npos) {
            break;
        }
        start = newline + 1;
    }
    return breaker.count();
}

} // namespace g2t::ui
