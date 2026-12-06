#pragma once

#include <cstdint>
#include <format>
#include <string_view>

namespace g2t::log {

enum class Level : std::uint8_t { Info, Warning, Error };

void write(Level level, std::string_view message) noexcept;

namespace detail {

// Formats into a fixed stack buffer: logging never allocates, so it is safe
// to call from inside a frame. Longer messages are truncated.
template <typename... Args>
void format_and_write(Level level, std::format_string<Args...> format, Args&&... args) noexcept {
    char       buffer[512];
    const auto result =
        std::format_to_n(buffer, sizeof(buffer), format, std::forward<Args>(args)...);
    const auto length = result.size < 0 ? 0 : static_cast<std::size_t>(result.size);
    write(level, std::string_view(buffer, length < sizeof(buffer) ? length : sizeof(buffer)));
}

} // namespace detail

template <typename... Args>
void info(std::format_string<Args...> format, Args&&... args) noexcept {
    detail::format_and_write(Level::Info, format, std::forward<Args>(args)...);
}

template <typename... Args>
void warning(std::format_string<Args...> format, Args&&... args) noexcept {
    detail::format_and_write(Level::Warning, format, std::forward<Args>(args)...);
}

template <typename... Args>
void error(std::format_string<Args...> format, Args&&... args) noexcept {
    detail::format_and_write(Level::Error, format, std::forward<Args>(args)...);
}

} // namespace g2t::log
