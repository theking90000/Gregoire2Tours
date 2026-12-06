#pragma once

#include <source_location>
#include <string_view>

namespace g2t::detail {

[[noreturn]] void assert_failed(std::string_view expression, std::string_view message,
                                std::source_location where) noexcept;

} // namespace g2t::detail

// G2T_ASSERT(condition [, "message"])
//
// Guards invariants: a failure is a bug, never an expected error (those go
// through std::expected). Compiled out when NDEBUG is defined.
#ifdef NDEBUG
#define G2T_ASSERT(condition, ...) static_cast<void>(sizeof(condition))
#else
#define G2T_ASSERT(condition, ...)                                                                 \
    (static_cast<bool>(condition) ? static_cast<void>(0)                                           \
                                  : ::g2t::detail::assert_failed(#condition, "" __VA_ARGS__,       \
                                                                 std::source_location::current()))
#endif
