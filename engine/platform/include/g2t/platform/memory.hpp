#pragma once

#include <g2t/core/types.hpp>

namespace g2t::platform {

// What the program holds in memory, for the performance report (C20 T2).
// Each value is 0 when the platform cannot tell.
struct MemoryReading {
    // In the browser: the bytes malloc hands out from the wasm memory.
    // Natively: the peak resident size of the process (what the system
    // gives: the most it ever held, not now).
    u64 used = 0;
    // In the browser: the wasm memory's size (it only grows). Natively: 0.
    u64 reserved = 0;
    // The page's JavaScript heap (`performance.memory`, Chrome only: not
    // on iOS). Natively: 0.
    u64 script = 0;
    // True when `used` is a peak (natively), false when it is the present.
    bool peak = false;
};

// Reads it now; cheap enough for once a game, not for every frame.
[[nodiscard]] MemoryReading read_memory() noexcept;

// Start-up hints for quality and controls. Zero or false when unknown.
struct DeviceReading {
    u32  cores     = 0;    // logical processors (navigator.hardwareConcurrency)
    f32  memory_gb = 0.0f; // navigator.deviceMemory (Chrome only), the phone's on Android; else 0
    bool touch_primary = false; // Android or a browser with a coarse primary pointer
};

[[nodiscard]] DeviceReading read_device() noexcept;

} // namespace g2t::platform
