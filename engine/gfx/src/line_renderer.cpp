#include <g2t/core/assert.hpp>
#include <g2t/gfx/device.hpp>
#include <g2t/gfx/line_renderer.hpp>

// Uses g2t::Mat4 and g2t::Vec4 for mat4 and vec4 (@ctype).
#include <g2t/core/math/mat4.hpp>
#include <shaders/lines.glsl.h>

namespace g2t::gfx {

namespace {

static_assert(sizeof(lines_frame_t) == sizeof(Mat4) + sizeof(Vec4));

// How visible the lines behind the scene are.
constexpr f32 kHiddenAlpha = 0.35f;

[[nodiscard]] sg_pipeline_desc lines_pipeline(sg_shader shader, const char* label) noexcept {
    sg_pipeline_desc desc{};
    desc.shader                            = shader;
    desc.primitive_type                    = SG_PRIMITIVETYPE_LINES;
    desc.layout.buffers[0].stride          = sizeof(LineVertex);
    desc.layout.attrs[ATTR_lines_position] = {
        .buffer_index = 0,
        .offset       = 0,
        .format       = SG_VERTEXFORMAT_FLOAT3,
    };
    desc.layout.attrs[ATTR_lines_color0] = {
        .buffer_index = 0,
        .offset       = 12,
        .format       = SG_VERTEXFORMAT_UBYTE4N,
    };
    desc.depth.write_enabled = false;
    desc.label               = label;
    return desc;
}

} // namespace

LineRenderer::LineRenderer(const Device& device, u32 max_lines)
    : clip_depth_(device.clip_depth()), max_lines_(max_lines) {
    shader_ = Shader(sg_make_shader(lines_shader_desc(sg_query_backend())));

    sg_pipeline_desc hidden = lines_pipeline(shader_.get(), "lines-hidden");
    hidden.depth.compare    = SG_COMPAREFUNC_ALWAYS;
    auto& blend             = hidden.colors[0].blend;
    blend.enabled           = true;
    blend.src_factor_rgb    = SG_BLENDFACTOR_SRC_ALPHA;
    blend.dst_factor_rgb    = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    hidden_pipeline_        = Pipeline(sg_make_pipeline(&hidden));

    sg_pipeline_desc visible = lines_pipeline(shader_.get(), "lines-visible");
    visible.depth.compare    = SG_COMPAREFUNC_LESS_EQUAL;
    visible_pipeline_        = Pipeline(sg_make_pipeline(&visible));

    // Rewritten every frame (sokol keeps one copy per frame in flight).
    sg_buffer_desc vertices{};
    vertices.size                  = static_cast<usize>(max_lines) * 2 * sizeof(LineVertex);
    vertices.usage.vertex_buffer   = true;
    vertices.usage.write_transient = true;
    vertices.label                 = "lines";
    vertices_                      = Buffer(sg_make_buffer(&vertices));
}

void LineRenderer::draw(const Camera& camera, const LineList& lines) noexcept {
    draw_calls_                              = 0;
    const std::span<const LineVertex> points = lines.vertices();
    G2T_ASSERT(points.size() <= static_cast<usize>(max_lines_) * 2,
               "line list larger than the renderer's buffer");
    // A transient buffer must not be bound unless written this frame.
    if (points.empty()) {
        return;
    }
    sg_write_buffer_desc write{};
    write.src.data   = {points.data(), points.size_bytes()};
    write.dst.buffer = vertices_.get();
    sg_write_buffer_transient(&write);

    sg_bindings bindings{};
    bindings.vertex_buffers[0] = vertices_.get();
    lines_frame_t frame{
        .view_projection = camera.view_projection(clip_depth_),
        .tint            = {1.0f, 1.0f, 1.0f, kHiddenAlpha},
    };
    const auto count = static_cast<int>(points.size());

    sg_apply_pipeline(hidden_pipeline_.get());
    sg_apply_bindings(&bindings);
    sg_apply_uniforms(UB_lines_frame, SG_RANGE(frame));
    sg_draw(0, count, 1);

    frame.tint = {1.0f, 1.0f, 1.0f, 1.0f};
    sg_apply_pipeline(visible_pipeline_.get());
    sg_apply_bindings(&bindings);
    sg_apply_uniforms(UB_lines_frame, SG_RANGE(frame));
    sg_draw(0, count, 1);
    draw_calls_ = 2;
}

} // namespace g2t::gfx
