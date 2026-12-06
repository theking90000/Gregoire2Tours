#pragma once

#include <g2t/core/types.hpp>

namespace g2t::gfx {

struct Color {
    f32 r = 0.0f;
    f32 g = 0.0f;
    f32 b = 0.0f;
    f32 a = 1.0f;
};

// Owns the sokol_gfx context. Exactly one exists, created once the platform
// window is up (Application::init) and destroyed before it goes down.
class Device {
public:
    Device();
    ~Device();

    Device(const Device&)            = delete;
    Device& operator=(const Device&) = delete;
    Device(Device&&)                 = delete;
    Device& operator=(Device&&)      = delete;

    // Starts the frame's pass on the window's swapchain, cleared to `clear`.
    void begin_frame(Color clear) noexcept;
    // Ends the pass and submits the frame.
    void end_frame() noexcept;
};

} // namespace g2t::gfx
