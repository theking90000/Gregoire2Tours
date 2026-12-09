#pragma once

#include <g2t/core/math/mat4.hpp>
#include <g2t/core/types.hpp>
#include <g2t/gfx/camera.hpp>
#include <g2t/gfx/line_list.hpp>
#include <g2t/gfx/resource.hpp>

namespace g2t::gfx {

class Device;

// Draws a LineList in the 3D scene (C19's debug drawings): sokol's line
// primitive, one pixel wide, unlit. Twice: faint through everything (what
// is hidden stays visible), then bright where nothing is in front. Owns its
// shader, pipelines and vertex buffer (fixed capacity: `max_lines`). Create
// it only when debug lines are wanted.
//
//     renderer.draw(camera, lines); // inside the pass, after the scene
class LineRenderer {
public:
    LineRenderer(const Device& device, u32 max_lines);

    // Between Device::begin_frame and end_frame, after the scene (it reads
    // the scene's depth). Uploads the lines in one write, then draws.
    void draw(const Camera& camera, const LineList& lines) noexcept;

    // Draw calls of the last draw() (0 without lines).
    [[nodiscard]] u32 draw_calls() const noexcept { return draw_calls_; }

private:
    ClipDepth clip_depth_;
    u32       max_lines_;
    Shader    shader_;
    Pipeline  hidden_pipeline_;  // through everything, faint
    Pipeline  visible_pipeline_; // depth-tested
    Buffer    vertices_;
    u32       draw_calls_ = 0;
};

} // namespace g2t::gfx
