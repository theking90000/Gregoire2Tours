#pragma once

#include <g2t/core/math/mat4.hpp>
#include <g2t/gfx/color.hpp>

#include <string_view>

namespace g2t::gfx {

// Owns the sokol_gfx context. Exactly one exists, created once the platform
// window is up (Application::init) and destroyed before it goes down.
//
// The window's swapchain is never sRGB (platform::run asks for a plain one,
// checked here): the shaders encode their output themselves, the same way
// on every backend, so the conversion happens exactly once.
class RenderTarget;

class Device {
public:
    // A vertex and index buffer per mesh, plus instance streams, UI and debug draws.
    static constexpr int kMeshCapacity   = 320;
    static constexpr int kBufferPoolSize = 2 * kMeshCapacity + 8;

    Device();
    ~Device();

    Device(const Device&)            = delete;
    Device& operator=(const Device&) = delete;
    Device(Device&&)                 = delete;
    Device& operator=(Device&&)      = delete;

    // The depth range of the backend's clip space, for projection matrices.
    [[nodiscard]] ClipDepth clip_depth() const noexcept { return clip_depth_; }
    // The graphics API in use, for people: "Metal", "WebGPU", "WebGL2 / GLES3"…
    // (C20: the performance report says which one it measured).
    [[nodiscard]] std::string_view backend() const noexcept { return backend_; }

    // Starts the frame's pass on the window's swapchain, or on `target`
    // (a frame to read back, C19): colour cleared to `clear` (linear,
    // encoded here), depth cleared to the far plane.
    void begin_frame(Color clear, const RenderTarget* target = nullptr) noexcept;
    // Ends the pass and submits the frame.
    void end_frame() noexcept;

private:
    ClipDepth        clip_depth_ = ClipDepth::ZeroToOne;
    std::string_view backend_;
};

} // namespace g2t::gfx
