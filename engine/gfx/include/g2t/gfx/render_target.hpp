#pragma once

#include <g2t/core/types.hpp>
#include <g2t/gfx/resource.hpp>

#include <expected>
#include <string>
#include <string_view>
#include <vector>

namespace g2t::gfx {

class Device;

// A rendered frame on the CPU: `width` × `height` pixels, top row first,
// 8-bit RGB as the screen shows them.
struct Screenshot {
    i32             width  = 0;
    i32             height = 0;
    std::vector<u8> rgb;
};

// Writes `image` to a PNG file at `path`; a readable error otherwise.
[[nodiscard]] std::expected<void, std::string> write_png(const std::string& path,
                                                         const Screenshot&  image);

// A frame drawn off screen, exactly like the window's (same colour format,
// MSAA and depth: every pipeline works with it), that can be read back to
// the CPU: the debug tools' screenshots (C19), which need neither the
// window nor the system's screen recording permission. Allocates its
// images: create it for a capture, not every frame.
//
//     gfx::RenderTarget target(device, width, height);
//     device.begin_frame(clear, &target);
//     ... draw the frame ...
//     device.end_frame();
//     const auto image = target.read(); // then gfx::write_png(path, *image)
class RenderTarget {
public:
    // Whether read() works with this backend (Metal for now).
    [[nodiscard]] static bool can_read() noexcept;

    RenderTarget(const Device& device, i32 width, i32 height);

    [[nodiscard]] i32 width() const noexcept { return width_; }
    [[nodiscard]] i32 height() const noexcept { return height_; }

    // The pass's attachments, for Device::begin_frame.
    [[nodiscard]] sg_attachments attachments() const noexcept;
    [[nodiscard]] bool           multisampled() const noexcept { return resolve_view_.valid(); }

    // The frame drawn into it, once Device::end_frame has submitted it:
    // waits for the GPU. An error with a backend that cannot read it back.
    [[nodiscard]] std::expected<Screenshot, std::string> read() const;

private:
    i32             width_;
    i32             height_;
    sg_pixel_format format_;
    Texture         color_;   // multisampled when the window is
    Texture         resolve_; // the single-sampled result, with MSAA
    Texture         depth_;
    View            color_view_;
    View            resolve_view_;
    View            depth_view_;
};

} // namespace g2t::gfx
