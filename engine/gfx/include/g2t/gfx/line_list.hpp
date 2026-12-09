#pragma once

#include <g2t/core/math/box.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>

#include <array>
#include <span>
#include <vector>

namespace g2t::gfx {

// A line's end as the GPU reads it (16 bytes): camera-relative position, and
// a colour as the screen shows it (sRGB, 8 bits per channel): debug lines
// are not lit, so they are not converted.
struct LineVertex {
    Vec3              position;
    std::array<u8, 4> color{255, 255, 255, 255};
};
static_assert(sizeof(LineVertex) == 16);

// The lines to draw this frame, for the debug tools (C19): built from
// scratch every frame without allocating (capacity fixed at construction);
// lines past it are dropped, counted, and a growing number of drops is
// logged. Pure CPU, no GPU: tested as is; LineRenderer draws it.
//
//     lines.begin();
//     lines.box(relative_box, 0xFF4040);
//     lines.line(from, to, 0xFFFFFF);
//     renderer.draw(camera, lines);
class LineList {
public:
    explicit LineList(u32 max_lines);

    // Starts a frame: empties the list.
    void begin() noexcept;

    // A line from `from` to `to` (camera-relative, like everything the GPU
    // sees) in `rgb` (0xRRGGBB, sRGB). False when it is dropped.
    bool line(Vec3 from, Vec3 to, u32 rgb) noexcept;

    // The 12 edges of `box` (camera-relative).
    void box(const Box& box, u32 rgb) noexcept;

    [[nodiscard]] std::span<const LineVertex> vertices() const noexcept {
        return {vertices_.data(), count_};
    }
    [[nodiscard]] u32 lines() const noexcept { return static_cast<u32>(count_ / 2); }
    [[nodiscard]] u32 dropped() const noexcept { return dropped_; }
    [[nodiscard]] u32 max_lines() const noexcept { return static_cast<u32>(vertices_.size() / 2); }

private:
    std::vector<LineVertex> vertices_; // 2 × max_lines, filled up to count_
    usize                   count_         = 0;
    u32                     dropped_       = 0;
    u32                     worst_dropped_ = 0;
};

} // namespace g2t::gfx
