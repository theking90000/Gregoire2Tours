#include <g2t/core/assert.hpp>
#include <g2t/core/log.hpp>

#include <cstdlib>

namespace g2t::detail {

void assert_failed(std::string_view expression, std::string_view message,
                   std::source_location where) noexcept {
    log::error("assertion failed: {}{}{}\n  at {}:{} in {}", expression,
               message.empty() ? "" : " — ", message, where.file_name(), where.line(),
               where.function_name());
    std::abort();
}

} // namespace g2t::detail
