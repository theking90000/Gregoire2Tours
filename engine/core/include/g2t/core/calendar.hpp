#pragma once

#include <g2t/core/types.hpp>

#include <array>
#include <chrono>
#include <optional>
#include <string_view>

namespace g2t {

// A day of the calendar (C31: the daily challenge), as the player's clock
// shows it: no time, no zone. platform::today() reads the device's.
struct Day {
    i32 year  = 1970;
    u32 month = 1; // 1 to 12
    u32 day   = 1; // 1 to 31

    friend constexpr bool operator==(const Day&, const Day&) noexcept = default;
};

// Whether `day` exists (months' lengths, leap years), years 1 to 9999.
[[nodiscard]] constexpr bool is_valid(const Day& day) noexcept {
    if (day.year < 1 || day.year > 9999) {
        return false;
    }
    const std::chrono::year_month_day date{
        std::chrono::year(day.year), std::chrono::month(day.month), std::chrono::day(day.day)};
    return date.ok();
}

// 20261219 for 2026-12-19: one number per day, in the calendar's order (a
// seed's ingredient, a key).
[[nodiscard]] constexpr u32 day_number(const Day& day) noexcept {
    return static_cast<u32>(day.year) * 10'000u + day.month * 100u + day.day;
}

// The day of the week of a valid `day`: 0 for Sunday to 6 for Saturday
// (std::chrono's; « Samedi 19 décembre » on the missions' screen).
[[nodiscard]] constexpr u32 weekday(const Day& day) noexcept {
    const std::chrono::year_month_day date{
        std::chrono::year(day.year),
        std::chrono::month(day.month),
        std::chrono::day(day.day),
    };
    const std::chrono::sys_days days{date};
    return std::chrono::weekday(days).c_encoding();
}

// "2026-12-19" (ISO 8601), without allocating.
struct DayText {
    std::array<char, 10> chars{};

    [[nodiscard]] constexpr std::string_view view() const noexcept {
        return {chars.data(), chars.size()};
    }
};

[[nodiscard]] constexpr DayText format_day(const Day& day) noexcept {
    DayText    text;
    const auto put = [&](usize at, u32 value, usize digits) {
        for (usize i = digits; i > 0; --i) {
            text.chars.at(at + i - 1) = static_cast<char>('0' + value % 10);
            value /= 10;
        }
    };
    put(0, static_cast<u32>(day.year), 4);
    text.chars.at(4) = '-';
    put(5, day.month, 2);
    text.chars.at(7) = '-';
    put(8, day.day, 2);
    return text;
}

// "2026-12-19" → the day; nothing when the text is not that form or the day
// does not exist ("2026-02-30").
[[nodiscard]] constexpr std::optional<Day> parse_day(std::string_view text) noexcept {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        return std::nullopt;
    }
    const auto number = [&](usize at, usize digits) -> std::optional<u32> {
        u32 value = 0;
        for (usize i = 0; i < digits; ++i) {
            const char c = text[at + i];
            if (c < '0' || c > '9') {
                return std::nullopt;
            }
            value = value * 10 + static_cast<u32>(c - '0');
        }
        return value;
    };
    const std::optional<u32> year  = number(0, 4);
    const std::optional<u32> month = number(5, 2);
    const std::optional<u32> date  = number(8, 2);
    if (!year || !month || !date) {
        return std::nullopt;
    }
    const Day day{.year = static_cast<i32>(*year), .month = *month, .day = *date};
    return is_valid(day) ? std::optional<Day>{day} : std::nullopt;
}

} // namespace g2t
