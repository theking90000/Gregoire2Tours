#pragma once

#include <g2t/core/types.hpp>

#include <array>
#include <cstddef>
#include <span>
#include <string_view>

namespace g2t {

// CRC-32 (the one of zip, PNG and Ethernet: polynomial 0xEDB88320,
// reflected, starting from and finishing with ~0). Detects a damaged block
// of bytes (C30: a save cut short or altered); not a protection against
// someone who changes it on purpose.
namespace detail {

[[nodiscard]] constexpr std::array<u32, 256> crc32_table() noexcept {
    std::array<u32, 256> table{};
    for (u32 i = 0; i < 256; ++i) {
        u32 value = i;
        for (int bit = 0; bit < 8; ++bit) {
            value = (value & 1u) != 0 ? 0xEDB8'8320u ^ (value >> 1u) : value >> 1u;
        }
        table[i] = value;
    }
    return table;
}

inline constexpr std::array<u32, 256> kCrc32Table = crc32_table();

} // namespace detail

[[nodiscard]] constexpr u32 crc32(std::string_view text) noexcept {
    u32 crc = 0xFFFF'FFFFu;
    for (const char c : text) {
        crc = detail::kCrc32Table[(crc ^ static_cast<u8>(c)) & 0xFFu] ^ (crc >> 8u);
    }
    return ~crc;
}

[[nodiscard]] constexpr u32 crc32(std::span<const std::byte> bytes) noexcept {
    u32 crc = 0xFFFF'FFFFu;
    for (const std::byte b : bytes) {
        crc = detail::kCrc32Table[(crc ^ static_cast<u8>(b)) & 0xFFu] ^ (crc >> 8u);
    }
    return ~crc;
}

} // namespace g2t
