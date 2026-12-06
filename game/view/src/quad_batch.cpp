#include "quad_batch.hpp"

#include <g2t/core/assert.hpp>
#include <shaders/quads.glsl.h>

namespace g2t::view {

namespace {

// A triangle strip over the unit quad.
constexpr Vec2 kCorners[] = {{-1.0f, -1.0f}, {1.0f, -1.0f}, {-1.0f, 1.0f}, {1.0f, 1.0f}};

} // namespace

QuadBatch::QuadBatch() {
    shader_ = gfx::Shader(sg_make_shader(quads_shader_desc(sg_query_backend())));

    sg_buffer_desc corners{};
    corners.data  = SG_RANGE(kCorners);
    corners.label = "quad-corners";
    corners_      = gfx::Buffer(sg_make_buffer(&corners));

    // Rewritten every frame: sokol only keeps its content for that frame.
    sg_buffer_desc instances{};
    instances.size                  = sizeof(instances_);
    instances.usage.vertex_buffer   = true;
    instances.usage.write_transient = true;
    instances.label                 = "quad-instances";
    instance_buffer_                = gfx::Buffer(sg_make_buffer(&instances));

    sg_pipeline_desc pipeline{};
    pipeline.shader                      = shader_.get();
    pipeline.primitive_type              = SG_PRIMITIVETYPE_TRIANGLE_STRIP;
    pipeline.layout.buffers[1].step_func = SG_VERTEXSTEP_PER_INSTANCE;

    auto& attrs                           = pipeline.layout.attrs;
    attrs[ATTR_quads_corner].format       = SG_VERTEXFORMAT_FLOAT2;
    attrs[ATTR_quads_rect].buffer_index   = 1;
    attrs[ATTR_quads_rect].format         = SG_VERTEXFORMAT_FLOAT4;
    attrs[ATTR_quads_color0].buffer_index = 1;
    attrs[ATTR_quads_color0].format       = SG_VERTEXFORMAT_FLOAT4;

    pipeline.label = "quads";
    pipeline_      = gfx::Pipeline(sg_make_pipeline(&pipeline));
}

void QuadBatch::add(Vec2 center, Vec2 half_size, gfx::Color color) noexcept {
    G2T_ASSERT(count_ < kCapacity, "QuadBatch is full");
    if (count_ < kCapacity) {
        instances_[count_] = {.center = center, .half_size = half_size, .color = color};
        ++count_;
    }
}

void QuadBatch::draw(Vec2 scale) noexcept {
    if (count_ == 0) {
        return;
    }
    sg_write_buffer_desc write{};
    write.src.data   = {instances_.data(), count_ * sizeof(Instance)};
    write.dst.buffer = instance_buffer_.get();
    sg_write_buffer_transient(&write);

    sg_bindings bindings{};
    bindings.vertex_buffers[0] = corners_.get();
    bindings.vertex_buffers[1] = instance_buffer_.get();

    vs_params_t params{};
    params.scale[0] = scale.x;
    params.scale[1] = scale.y;

    sg_apply_pipeline(pipeline_.get());
    sg_apply_bindings(&bindings);
    sg_apply_uniforms(UB_vs_params, SG_RANGE(params));
    sg_draw(0, 4, static_cast<int>(count_));
    count_ = 0;
}

} // namespace g2t::view
