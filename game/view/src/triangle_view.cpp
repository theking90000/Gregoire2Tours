#include <g2t/view/triangle_view.hpp>
#include <shaders/triangle.glsl.h>

#include <numbers>

namespace g2t::view {

namespace {

struct Vertex {
    f32 x, y;
    f32 r, g, b, a;
};

constexpr Vertex kVertices[] = {
    {0.0f, 0.6f, 0.95f, 0.35f, 0.30f, 1.0f},
    {0.52f, -0.3f, 0.25f, 0.75f, 0.55f, 1.0f},
    {-0.52f, -0.3f, 0.25f, 0.45f, 0.95f, 1.0f},
};

constexpr f32 kTurnsPerSecond = 0.25f;

} // namespace

TriangleView::TriangleView() {
    shader_ = gfx::Shader(sg_make_shader(triangle_shader_desc(sg_query_backend())));

    sg_buffer_desc buffer{};
    buffer.data  = SG_RANGE(kVertices);
    buffer.label = "triangle-vertices";
    vertices_    = gfx::Buffer(sg_make_buffer(&buffer));

    sg_pipeline_desc pipeline{};
    pipeline.shader                                      = shader_.get();
    pipeline.layout.attrs[ATTR_triangle_position].format = SG_VERTEXFORMAT_FLOAT2;
    pipeline.layout.attrs[ATTR_triangle_color0].format   = SG_VERTEXFORMAT_FLOAT4;
    pipeline.label                                       = "triangle";
    pipeline_ = gfx::Pipeline(sg_make_pipeline(&pipeline));
}

void TriangleView::render(const sim::Simulation& simulation, f32 alpha, f32 aspect_ratio) noexcept {
    const Seconds previous = simulation.previous().time;
    const Seconds current  = simulation.current().time;
    const Seconds time     = previous + ((current - previous) * alpha);

    vs_params_t params{};
    params.scale[0] = 1.0f / aspect_ratio;
    params.scale[1] = 1.0f;
    params.angle    = static_cast<f32>(time) * kTurnsPerSecond * 2.0f * std::numbers::pi_v<f32>;

    sg_bindings bindings{};
    bindings.vertex_buffers[0] = vertices_.get();

    sg_apply_pipeline(pipeline_.get());
    sg_apply_bindings(&bindings);
    sg_apply_uniforms(UB_vs_params, SG_RANGE(params));
    sg_draw(0, 3, 1);
}

} // namespace g2t::view
