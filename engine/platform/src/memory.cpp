#include <g2t/platform/memory.hpp>

#include "web/bridge.hpp"

#if defined(__APPLE__) || defined(__linux__)
#include <sys/resource.h>
#endif

#include <thread>

#ifdef __ANDROID__
#include <unistd.h>
#endif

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
#ifdef __ANDROID__
    // A phone's memory picks its quality, like Chrome's deviceMemory (C35).
    const long pages     = sysconf(_SC_PHYS_PAGES);
    const long page_size = sysconf(_SC_PAGESIZE);
    if (pages > 0 && page_size > 0) {
        constexpr f64 kGigabyte = 1024.0 * 1024.0 * 1024.0;
        return {
            .cores = std::thread::hardware_concurrency(),
            .memory_gb =
                static_cast<f32>(static_cast<f64>(pages) * static_cast<f64>(page_size) / kGigabyte),
        };
    }
#endif
    return {.cores = std::thread::hardware_concurrency()};
}

} // namespace g2t::platform
