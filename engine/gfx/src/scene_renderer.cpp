#include <g2t/core/assert.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/gfx/device.hpp>
#include <g2t/gfx/scene_renderer.hpp>

#include <cmath>
// Uses g2t::Mat4 and g2t::Vec4 for mat4 and vec4 (@ctype).
#include <g2t/core/math/mat4.hpp>
#include <shaders/lit.glsl.h>

namespace g2t::gfx {

namespace {

static_assert(sizeof(lighting_t) == 11 * sizeof(Vec4), "lighting block: vec4s only (std140)");
static_assert(sizeof(frame_t) == sizeof(Mat4) + sizeof(Vec4));
static_assert(sizeof(sky_frame_t) == 4 * sizeof(Vec4));

[[nodiscard]] constexpr Vec4 rgb(Color c, f32 w = 0.0f) noexcept {
    return {c.r, c.g, c.b, w};
}

[[nodiscard]] constexpr Vec4 xyz(Vec3 v, f32 w = 0.0f) noexcept {
    return {v.x, v.y, v.z, w};
}

// The exponent n of the sun's glow, pow(cos(angle), n): a third of it left
// at `spread` radians.
[[nodiscard]] f32 halo_sharpness(f32 spread) noexcept {
    const f32 c = std::cos(clamp(spread, 0.01f, 1.5f));
    return std::log(3.0f) / -std::log(c);
}

[[nodiscard]] lighting_t lighting_block(const FrameParams& frame) noexcept {
    const Lighting& light = frame.lighting;
    G2T_ASSERT(frame.fog.start < frame.fog.end);
    const HeightFog& height = frame.fog.height;
    G2T_ASSERT(height.bottom < height.top);
    return {
        .sun_direction  = xyz(normalize(light.sun_direction)),
        .sun_color      = rgb(light.sun),
        .sky_ambient    = rgb(light.sky_ambient),
        .ground_ambient = rgb(light.ground_ambient),
        .horizon_color  = rgb(frame.sky.horizon),
        .zenith_color   = rgb(frame.sky.zenith, frame.sky.gradient),
        // The height fog in fog lengths, like the positions the fragment
        // shader sees: its top, and 1 / its depth.
        .fog =
            {
                frame.fog.start / frame.fog.end,
                height.top / frame.fog.end,
                frame.fog.end / (height.top - height.bottom),
                height.amount,
            },
        .grading = {light.exposure, 0.0f, 0.0f, 0.0f},
        .mist    = rgb(height.color, std::fmin(height.bottom, -1.0f) / frame.fog.end),
        // A disc's edge: the cosine of its radius (none: never reached).
        .sun_disc = rgb(frame.sky.sun_disc,
                        frame.sky.sun_radius > 0.0f ? std::cos(frame.sky.sun_radius) : 2.0f),
        .sun_halo = rgb(frame.sky.halo, halo_sharpness(frame.sky.halo_spread)),
    };
}

[[nodiscard]] sky_frame_t sky_block(const Camera& camera) noexcept {
    const Vec3 forward = normalize(camera.forward);
    const Vec3 right   = normalize(cross(forward, camera.up));
    const Vec3 up      = cross(right, forward);
    const f32  tan_y   = std::tan(0.5f * camera.fov_y);
    return {
        .right   = xyz(right * (tan_y * camera.aspect)),
        .up      = xyz(up * tan_y),
        .forward = xyz(forward),
        .shift   = {camera.lens_shift.x, camera.lens_shift.y, 0.0f, 0.0f},
    };
}

} // namespace

SceneRenderer::SceneRenderer(const Device& device, u32 max_instances)
    : clip_depth_(device.clip_depth()), max_instances_(max_instances) {
    const sg_backend backend = sg_query_backend();

    lit_shader_ = Shader(sg_make_shader(lit_shader_desc(backend)));
    sg_pipeline_desc lit{};
    lit.shader                      = lit_shader_.get();
    lit.layout.buffers[0].stride    = sizeof(Vertex);
    lit.layout.buffers[1].stride    = sizeof(Instance);
    lit.layout.buffers[1].step_func = SG_VERTEXSTEP_PER_INSTANCE;
    auto& attrs                     = lit.layout.attrs;
    attrs[ATTR_lit_position] = {.buffer_index = 0, .offset = 0, .format = SG_VERTEXFORMAT_FLOAT3};
    attrs[ATTR_lit_normal]   = {.buffer_index = 0, .offset = 12, .format = SG_VERTEXFORMAT_FLOAT3};
    attrs[ATTR_lit_color0]   = {.buffer_index = 0, .offset = 24, .format = SG_VERTEXFORMAT_UBYTE4N};
    attrs[ATTR_lit_row0]     = {.buffer_index = 1, .offset = 0, .format = SG_VERTEXFORMAT_FLOAT4};
    attrs[ATTR_lit_row1]     = {.buffer_index = 1, .offset = 16, .format = SG_VERTEXFORMAT_FLOAT4};
    attrs[ATTR_lit_row2]     = {.buffer_index = 1, .offset = 32, .format = SG_VERTEXFORMAT_FLOAT4};
    lit.index_type           = SG_INDEXTYPE_UINT32;
    // Models are counter-clockwise seen from outside (sokol's default is
    // clockwise): back faces are never seen, skip them.
    lit.face_winding        = SG_FACEWINDING_CCW;
    lit.cull_mode           = SG_CULLMODE_BACK;
    lit.depth.compare       = SG_COMPAREFUNC_LESS_EQUAL;
    lit.depth.write_enabled = true;
    lit.label               = "lit";
    lit_pipeline_           = Pipeline(sg_make_pipeline(&lit));

    sky_shader_ = Shader(sg_make_shader(sky_shader_desc(backend)));
    sg_pipeline_desc sky{};
    sky.shader = sky_shader_.get();
    // At the far plane, behind everything: drawn only where no mesh is.
    sky.depth.compare       = SG_COMPAREFUNC_LESS_EQUAL;
    sky.depth.write_enabled = false;
    sky.label               = "sky";
    sky_pipeline_           = Pipeline(sg_make_pipeline(&sky));

    // Rewritten every frame (sokol keeps one copy per frame in flight).
    sg_buffer_desc instances{};
    instances.size                  = static_cast<usize>(max_instances) * sizeof(Instance);
    instances.usage.vertex_buffer   = true;
    instances.usage.write_transient = true;
    instances.label                 = "instances";
    instances_                      = Buffer(sg_make_buffer(&instances));
}

void SceneRenderer::draw(const FrameParams& frame, const DrawList& list,
                         const MeshStore& meshes) noexcept {
    counters_                           = {};
    const std::span<const Instance> all = list.instances();
    G2T_ASSERT(all.size() <= max_instances_, "draw list larger than the renderer's buffer");
    const lighting_t lighting = lighting_block(frame);

    // A transient buffer may only be written before it is first bound in
    // the frame, and must not be bound unless written: one write, and no
    // binding at all on an empty frame.
    if (!all.empty()) {
        sg_write_buffer_desc write{};
        write.src.data   = {all.data(), all.size_bytes()};
        write.dst.buffer = instances_.get();
        sg_write_buffer_transient(&write);

        const frame_t frame_block{
            .view_projection = frame.camera.view_projection(clip_depth_),
            .fog_scale       = {1.0f / frame.fog.end, 0.0f, 0.0f, 0.0f},
        };
        sg_apply_pipeline(lit_pipeline_.get());
        sg_apply_uniforms(UB_frame, SG_RANGE(frame_block));
        sg_apply_uniforms(UB_lighting, SG_RANGE(lighting));

        for (const DrawBatch& batch : list.batches()) {
            sg_bindings bindings{};
            bindings.vertex_buffers[0]        = meshes.vertex_buffer(batch.mesh);
            bindings.vertex_buffers[1]        = instances_.get();
            bindings.vertex_buffer_offsets[1] = static_cast<int>(batch.first * sizeof(Instance));
            bindings.index_buffer             = meshes.index_buffer(batch.mesh);
            sg_apply_bindings(&bindings);

            const u32 indices = meshes.info(batch.mesh).index_count;
            sg_draw(0, static_cast<int>(indices), static_cast<int>(batch.count));
            ++counters_.draw_calls;
            counters_.instances += batch.count;
            counters_.triangles += static_cast<u64>(indices / 3) * batch.count;
        }
    }

    const sky_frame_t sky = sky_block(frame.camera);
    sg_apply_pipeline(sky_pipeline_.get());
    sg_apply_uniforms(UB_sky_frame, SG_RANGE(sky));
    sg_apply_uniforms(UB_lighting, SG_RANGE(lighting));
    sg_draw(0, 3, 1);
    ++counters_.draw_calls;
}

} // namespace g2t::gfx
