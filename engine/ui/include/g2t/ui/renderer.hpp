#pragma once

#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>
#include <g2t/gfx/resource.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/font.hpp>

namespace g2t::gfx {
class Device;
}

namespace g2t::ui {

// Draws a Batch over the frame: one shader, one pipeline, one draw call for
// the whole interface (C12, decision 7), on every backend. Owns the font's
// atlas on the GPU (uploaded once), the pipeline and a buffer of
// Batch::kCapacity quads, rewritten each frame. Create it once the font is
// loaded, after the Device.
//
//     renderer.draw(batch, screen.size); // inside the pass, after the scene
class Renderer {
public:
    Renderer(const gfx::Device& device, const Font& font, const FontImage& image);

    // Between Device::begin_frame and end_frame, after the scene: the
    // interface covers it. `screen`: the screen's size in points, the
    // batch's unit.
    void draw(const Batch& batch, Vec2 screen) noexcept;

    // Draw calls of the last draw(): 1, or 0 for an empty batch.
    [[nodiscard]] u32 draw_calls() const noexcept { return draw_calls_; }

private:
    Vec4          atlas_; // its size in texels, its distance range: the shader's
    gfx::Shader   shader_;
    gfx::Pipeline pipeline_;
    gfx::Buffer   quads_;
    gfx::Texture  texture_;
    gfx::View     texture_view_;
    gfx::Sampler  sampler_;
    u32           draw_calls_      = 0;
    bool          warned_overflow_ = false;
};

} // namespace g2t::ui
