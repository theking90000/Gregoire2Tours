#include <g2t/platform/memory.hpp>

#include "web/bridge.hpp"

#if defined(__APPLE__) || defined(__linux__)
#include <sys/resource.h>
#endif

#include <thread>

namespace g2t::platform {

MemoryReading read_memory() noexcept {
    if (const std::optional<MemoryReading> browser = web::read_memory()) {
        return *browser;
    }
#if defined(__APPLE__) || defined(__linux__)
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
#ifdef __linux__
        constexpr u64 kUnit = 1024; // kilobytes there
#else
        constexpr u64 kUnit = 1; // bytes on macOS
#endif
        return {.used = static_cast<u64>(usage.ru_maxrss) * kUnit, .peak = true};
    }
#endif
    return {};
}

DeviceReading read_device() noexcept {
    if (const std::optional<DeviceReading> browser = web::read_device()) {
        return *browser;
    }
    return {.cores = std::thread::hardware_concurrency()};
}

} // namespace g2t::platform
