#include <g2t/platform/calendar.hpp>

#include "web/bridge.hpp"

#include <ctime>

namespace g2t::platform {

Day today() noexcept {
    if (const std::optional<Day> browser = web::today()) {
        return *browser;
    }
    const std::time_t now = std::time(nullptr);
    std::tm           local{};
#ifdef _WIN32
    const bool read = localtime_s(&local, &now) == 0;
#else
    const bool read = localtime_r(&now, &local) != nullptr;
#endif
    if (!read) {
        return {};
    }
    const Day day{
        .year  = local.tm_year + 1900,
        .month = static_cast<u32>(local.tm_mon + 1),
        .day   = static_cast<u32>(local.tm_mday),
    };
    return is_valid(day) ? day : Day{};
}

} // namespace g2t::platform
