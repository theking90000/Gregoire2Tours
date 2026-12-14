#include <g2t/core/checksum.hpp>

#include <doctest/doctest.h>

#include <cstddef>
#include <span>
#include <string_view>

using namespace g2t;

// The standard check value of CRC-32.
static_assert(crc32("123456789") == 0xCBF4'3926u);
static_assert(crc32("") == 0u);

TEST_CASE("crc32: bytes and text give the same checksum") {
    constexpr std::string_view kText = "123456789";
    CHECK(crc32(std::as_bytes(std::span(kText.data(), kText.size()))) == 0xCBF4'3926u);
    CHECK(crc32("The quick brown fox jumps over the lazy dog") == 0x414F'A339u);
}

TEST_CASE("crc32: one changed byte changes the checksum") {
    CHECK(crc32(R"({"coins":12})") != crc32(R"({"coins":13})"));
}
