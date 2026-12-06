#include <g2t/core/log.hpp>

#include <cstdio>

namespace g2t::log {

namespace {

[[nodiscard]] constexpr std::string_view prefix(Level level) noexcept {
    switch (level) {
    case Level::Info: return "[info] ";
    case Level::Warning: return "[warn] ";
    case Level::Error: return "[error] ";
    }
    return "";
}

} // namespace

void write(Level level, std::string_view message) noexcept {
    // Flushed on every line: in the browser, Emscripten only forwards complete
    // lines to the console, and a crash must not swallow the last messages.
    std::FILE*             out = level == Level::Info ? stdout : stderr;
    const std::string_view tag = prefix(level);
    std::fwrite(tag.data(), 1, tag.size(), out);
    std::fwrite(message.data(), 1, message.size(), out);
    std::fputc('\n', out);
    std::fflush(out);
}

} // namespace g2t::log
