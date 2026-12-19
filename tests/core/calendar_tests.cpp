#include <g2t/core/calendar.hpp>

#include <doctest/doctest.h>

// Days of the calendar (C31: the daily challenge).

using namespace g2t;

TEST_CASE("calendar: a day is read and written as 2026-12-19") {
    constexpr Day kDay{.year = 2026, .month = 12, .day = 19};
    static_assert(format_day(kDay).view() == "2026-12-19");
    static_assert(parse_day("2026-12-19") == kDay);
    static_assert(day_number(kDay) == 20'261'219);
    CHECK(format_day({.year = 7, .month = 3, .day = 4}).view() == "0007-03-04");
    CHECK(parse_day("0007-03-04") == Day{.year = 7, .month = 3, .day = 4});
}

TEST_CASE("calendar: days that do not exist, and other forms, are refused") {
    CHECK(parse_day("2024-02-29").has_value()); // a leap year
    CHECK_FALSE(parse_day("2026-02-29").has_value());
    CHECK_FALSE(parse_day("2100-02-29").has_value());
    CHECK(parse_day("2000-02-29").has_value());
    CHECK_FALSE(parse_day("2026-04-31").has_value());
    CHECK_FALSE(parse_day("2026-13-01").has_value());
    CHECK_FALSE(parse_day("2026-00-10").has_value());
    CHECK_FALSE(parse_day("0000-01-01").has_value());
    CHECK_FALSE(parse_day("2026-1-19").has_value());
    CHECK_FALSE(parse_day("2026/12/19").has_value());
    CHECK_FALSE(parse_day("2026-12-1x").has_value());
    CHECK_FALSE(parse_day("").has_value());
    CHECK_FALSE(is_valid(Day{.year = 2026, .month = 12, .day = 32}));
}

TEST_CASE("calendar: the day of the week") {
    static_assert(weekday(Day{.year = 2026, .month = 12, .day = 19}) == 6); // a Saturday
    CHECK(weekday(Day{.year = 2026, .month = 12, .day = 20}) == 0);         // Sunday
    CHECK(weekday(Day{.year = 2024, .month = 2, .day = 29}) == 4);          // a Thursday
    CHECK(weekday(Day{.year = 1970, .month = 1, .day = 1}) == 4);
    CHECK(weekday(Day{.year = 2000, .month = 1, .day = 3}) == 1); // a Monday
}
