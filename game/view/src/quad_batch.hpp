#pragma once

#include <g2t/core/math/vec.hpp>
#include <g2t/gfx/device.hpp>
#include <g2t/gfx/resource.hpp>

#include <array>

namespace g2t::view {

// Collects coloured rectangles during a frame, then draws them all in a
// single instanced draw call. Later rectangles cover earlier ones.
class QuadBatch {
public:
    static constexpr usize kCapacity = 256;

    QuadBatch();

    void add(Vec2 center, Vec2 half_size, gfx::Color color) noexcept;

    void add_square(Vec2 center, f32 half_size, gfx::Color color) noexcept {
        add(center, {half_size, half_size}, color);
    }

    // Draws and empties the batch. `scale` maps layout units to clip space.
    void draw(Vec2 scale) noexcept;

private:
    // Matches the per-instance attributes of shaders/quads.glsl.
    struct Instance {
        Vec2       center{};
        Vec2       half_size{};
        gfx::Color color{};
    };

    std::array<Instance, kCapacity> instances_{};
    usize                           count_ = 0;

    gfx::Shader   shader_;
    gfx::Buffer   corners_;
    gfx::Buffer   instance_buffer_;
    gfx::Pipeline pipeline_;
};

} // namespace g2t::view
