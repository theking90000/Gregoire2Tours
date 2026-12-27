#include <g2t/core/assert.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/gfx/device.hpp>
#include <g2t/gfx/scene_renderer.hpp>

#include <algorithm>
#include <cmath>
#include <span>
// Uses g2t::Mat4 and g2t::Vec4 for mat4 and vec4 (@ctype).
#include <g2t/core/math/mat4.hpp>
#include <shaders/lit.glsl.h>

namespace g2t::gfx {

namespace {

static_assert(sizeof(lighting_t) == 15 * sizeof(Vec4), "lighting block: vec4s only (std140)");
static_assert(sizeof(frame_t) == (2 * sizeof(Mat4)) + sizeof(Vec4));
static_assert(sizeof(shadow_frame_t) == sizeof(Mat4));
static_assert(sizeof(batch_t) == 4 * sizeof(Vec4));
static_assert(sizeof(sky_frame_t) == 4 * sizeof(Vec4));
static_assert(sizeof(bubble_frame_t) == sizeof(Mat4) + (5 * sizeof(Vec4)));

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

[[nodiscard]] lighting_t lighting_block(const FrameParams& frame, bool with_map,
                                        f32 shadow_texel) noexcept {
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
        .grading = {light.exposure, light.tone_shoulder, light.rim_scenery, 0.0f},
        .mist    = rgb(height.color, std::fmin(height.bottom, -1.0f) / frame.fog.end),
        // A disc's edge: the cosine of its radius (none: never reached).
        .sun_disc = rgb(frame.sky.sun_disc,
                        frame.sky.sun_radius > 0.0f ? std::cos(frame.sky.sun_radius) : 2.0f),
        .sun_halo = rgb(frame.sky.halo, halo_sharpness(frame.sky.halo_spread)),
        .shadow =
            {
                frame.shadow.strength,
                frame.shadow.bias / frame.shadow.depth_range,
                shadow_texel,
                with_map ? 1.0f : 0.0f,
            },
        .blob    = xyz(frame.shadow.blob_centre * (1.0f / frame.fog.end),
                       with_map ? 0.0f : frame.shadow.blob_radius / frame.fog.end),
        .contact = xyz(frame.shadow.contact_centre * (1.0f / frame.fog.end),
                       frame.shadow.contact_radius / frame.fog.end),
        .rim     = rgb(light.rim, light.rim_sharpness),
    };
}

// From the sun's clip space to the shadow map's texture coordinates and
// depth, in the backend's conventions: v down from the top on Metal and
// WebGPU, up on GL; depth 0..1 from clip z in 0..1 or in -1..1.
[[nodiscard]] Mat4 clip_to_texture(ClipDepth depth, bool origin_top_left) noexcept {
    const f32 v  = origin_top_left ? -0.5f : 0.5f;
    const f32 dz = depth == ClipDepth::ZeroToOne ? 1.0f : 0.5f;
    const f32 d0 = depth == ClipDepth::ZeroToOne ? 0.0f : 0.5f;
    return Mat4::from_columns({0.5f, 0, 0, 0}, {0, v, 0, 0}, {0, 0, dz, 0}, {0.5f, 0.5f, d0, 1});
}

// The instanced meshes' vertex layout: a vertex buffer and an instance
// buffer (three rows of the model matrix).
void instanced_layout(sg_pipeline_desc& desc, int position, int normal, int color, int row0,
                      int row1, int row2) noexcept {
    desc.layout.buffers[0].stride    = sizeof(Vertex);
    desc.layout.buffers[1].stride    = sizeof(Instance);
    desc.layout.buffers[1].step_func = SG_VERTEXSTEP_PER_INSTANCE;
    auto& attrs                      = desc.layout.attrs;
    attrs[position] = {.buffer_index = 0, .offset = 0, .format = SG_VERTEXFORMAT_FLOAT3};
    if (normal >= 0) {
        attrs[normal] = {.buffer_index = 0, .offset = 12, .format = SG_VERTEXFORMAT_FLOAT3};
    }
    if (color >= 0) {
        attrs[color] = {.buffer_index = 0, .offset = 24, .format = SG_VERTEXFORMAT_UBYTE4N};
    }
    attrs[row0]     = {.buffer_index = 1, .offset = 0, .format = SG_VERTEXFORMAT_FLOAT4};
    attrs[row1]     = {.buffer_index = 1, .offset = 16, .format = SG_VERTEXFORMAT_FLOAT4};
    attrs[row2]     = {.buffer_index = 1, .offset = 32, .format = SG_VERTEXFORMAT_FLOAT4};
    desc.index_type = SG_INDEXTYPE_UINT32;
}

[[nodiscard]] Buffer instance_buffer(u32 max_instances, const char* label) noexcept {
    // Rewritten every frame (sokol keeps one copy per frame in flight).
    sg_buffer_desc desc{};
    desc.size                  = static_cast<usize>(max_instances) * sizeof(Instance);
    desc.usage.vertex_buffer   = true;
    desc.usage.write_transient = true;
    desc.label                 = label;
    return Buffer(sg_make_buffer(&desc));
}

// One instanced call per batch of `list`; counted in `counters`.
// With the lit shader, `shadow_map` and `sampler` are its shadow map; the
// shadow pass binds none.
// The rim light's share of each batch (C16 T5), for the lit shader: 1 for
// the emphasized meshes, `scenery` for the others; and its glow (C11 T5).
struct Emphasis {
    std::span<const bool> emphasized;
    std::span<const f32>  glow;
    std::span<const bool> surface;
    Vec4                  surface_band;
    Vec4                  surface_color;
    Vec4                  surface_axis;
    f32                   scenery   = 0.0f;
    f32                   clearance = 0.0f;
};

void draw_batches(const DrawList& list, const MeshStore& meshes, sg_buffer instances,
                  sg_view shadow_map, sg_sampler sampler, RenderCounters& counters,
                  const Emphasis* emphasis = nullptr) noexcept {
    bool applied = false;
    Vec4 last{};
    for (const DrawBatch& batch : list.batches()) {
        if (emphasis != nullptr) {
            const bool full =
                batch.mesh < emphasis->emphasized.size() && emphasis->emphasized[batch.mesh];
            const f32 glow = batch.mesh < emphasis->glow.size() ? emphasis->glow[batch.mesh] : 0.0f;
            const bool surface =
                batch.mesh < emphasis->surface.size() && emphasis->surface[batch.mesh];
            const Vec4 wanted{
                full ? 1.0f : emphasis->scenery,
                full ? emphasis->clearance : 0.0f,
                glow,
                surface ? 1.0f : 0.0f,
            };
            if (!applied || wanted != last) {
                const batch_t block{.emphasis      = wanted,
                                    .surface_band  = emphasis->surface_band,
                                    .surface_color = emphasis->surface_color,
                                    .surface_axis  = emphasis->surface_axis};
                sg_apply_uniforms(UB_batch, SG_RANGE(block));
                applied = true;
                last    = wanted;
            }
        }
        sg_bindings bindings{};
        bindings.vertex_buffers[0]        = meshes.vertex_buffer(batch.mesh);
        bindings.vertex_buffers[1]        = instances;
        bindings.vertex_buffer_offsets[1] = static_cast<int>(batch.first * sizeof(Instance));
        bindings.index_buffer             = meshes.index_buffer(batch.mesh);
        if (shadow_map.id != SG_INVALID_ID) {
            bindings.views[VIEW_shadow_map]       = shadow_map;
            bindings.samplers[SMP_shadow_sampler] = sampler;
        }
        sg_apply_bindings(&bindings);
        const u32 indices = meshes.info(batch.mesh).index_count;
        sg_draw(0, static_cast<int>(indices), static_cast<int>(batch.count));
        ++counters.draw_calls;
        counters.instances += batch.count;
        counters.triangles += static_cast<u64>(indices / 3) * batch.count;
    }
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

Color sky_gradient(const Sky& sky, f32 up) noexcept {
    // shaders/lit.glsl, sky_gradient().
    constexpr f32 kLift  = 0.03f;
    const f32     g      = sky.gradient;
    const f32     base   = std::pow(kLift, g);
    const f32     height = clamp((std::pow(clamp(up, 0.0f, 1.0f) + kLift, g) - base) /
                                     (std::pow(1.0f + kLift, g) - base),
                                 0.0f, 1.0f);
    return {
        lerp(sky.horizon.r, sky.zenith.r, height),
        lerp(sky.horizon.g, sky.zenith.g, height),
        lerp(sky.horizon.b, sky.zenith.b, height),
        1.0f,
    };
}

// The shadow map (C16 T4): depth only, read back through a comparison
// sampler. Without shadows, a tiny one: the lit shader always has a
// texture bound, it just never reads it.
void SceneRenderer::make_shadow_map(u32 shadow_size) {
    // The views go before the image they look at.
    shadow_texture_    = View{};
    shadow_target_     = View{};
    shadow_size_       = shadow_size;
    const int     size = static_cast<int>(std::max(shadow_size, 16u));
    sg_image_desc map{};
    map.usage.depth_stencil_attachment = true;
    map.width                          = size;
    map.height                         = size;
    map.pixel_format                   = SG_PIXELFORMAT_DEPTH;
    map.sample_count                   = 1;
    map.label                          = "shadow-map";
    shadow_map_                        = Texture(sg_make_image(&map));
    sg_view_desc target{};
    target.depth_stencil_attachment.image = shadow_map_.get();
    shadow_target_                        = View(sg_make_view(&target));
    sg_view_desc texture{};
    texture.texture.image = shadow_map_.get();
    shadow_texture_       = View(sg_make_view(&texture));
}

void SceneRenderer::resize_shadows(u32 size) {
    if (size != shadow_size_) {
        make_shadow_map(size);
    }
}

SceneRenderer::SceneRenderer(const Device& device, u32 max_instances, u32 shadow_size)
    : clip_depth_(device.clip_depth()), origin_top_left_(sg_query_features().origin_top_left),
      max_instances_(max_instances), shadow_size_(shadow_size) {
    const sg_backend backend = sg_query_backend();

    lit_shader_ = Shader(sg_make_shader(lit_shader_desc(backend)));
    sg_pipeline_desc lit{};
    lit.shader = lit_shader_.get();
    instanced_layout(lit, ATTR_lit_position, ATTR_lit_normal, ATTR_lit_color0, ATTR_lit_row0,
                     ATTR_lit_row1, ATTR_lit_row2);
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

    // The bubble (C25): over what is drawn, never hiding what is in front
    // of it, premultiplied.
    bubble_shader_ = Shader(sg_make_shader(bubble_shader_desc(backend)));
    sg_pipeline_desc bubble{};
    bubble.shader              = bubble_shader_.get();
    bubble.depth.compare       = SG_COMPAREFUNC_LESS_EQUAL;
    bubble.depth.write_enabled = false;
    auto& blend                = bubble.colors[0].blend;
    blend.enabled              = true;
    blend.src_factor_rgb       = SG_BLENDFACTOR_ONE;
    blend.dst_factor_rgb       = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    blend.src_factor_alpha     = SG_BLENDFACTOR_ZERO;
    blend.dst_factor_alpha     = SG_BLENDFACTOR_ONE;
    bubble.label               = "bubble";
    bubble_pipeline_           = Pipeline(sg_make_pipeline(&bubble));

    make_shadow_map(shadow_size);
    sg_sampler_desc sampler{};
    sampler.min_filter = SG_FILTER_LINEAR;
    sampler.mag_filter = SG_FILTER_LINEAR;
    sampler.wrap_u     = SG_WRAP_CLAMP_TO_EDGE;
    sampler.wrap_v     = SG_WRAP_CLAMP_TO_EDGE;
    // Lit where the fragment is no deeper than what the sun saw.
    sampler.compare = SG_COMPAREFUNC_LESS_EQUAL;
    sampler.label   = "shadow-sampler";
    shadow_sampler_ = Sampler(sg_make_sampler(&sampler));

    shadow_shader_ = Shader(sg_make_shader(shadow_shader_desc(backend)));
    sg_pipeline_desc caster{};
    caster.shader = shadow_shader_.get();
    instanced_layout(caster, ATTR_shadow_position, -1, -1, ATTR_shadow_row0, ATTR_shadow_row1,
                     ATTR_shadow_row2);
    // Both faces: some models are open (a crane's lattice, a sign's panel).
    caster.cull_mode           = SG_CULLMODE_NONE;
    caster.depth.pixel_format  = SG_PIXELFORMAT_DEPTH;
    caster.depth.compare       = SG_COMPAREFUNC_LESS_EQUAL;
    caster.depth.write_enabled = true;
    // Pushed away from the sun on slanted faces: no shadow acne.
    caster.depth.bias_slope_scale = 1.5f;
    // Depth only: sokol reads that from colors[0] being NONE, not from a
    // color_count of 0 (0 is its default, made 1); without it the debug
    // build's validation stops at sg_apply_pipeline in the shadow pass.
    caster.colors[0].pixel_format = SG_PIXELFORMAT_NONE;
    caster.color_count            = 0;
    caster.sample_count           = 1;
    caster.label                  = "shadow";
    shadow_pipeline_              = Pipeline(sg_make_pipeline(&caster));

    instances_        = instance_buffer(max_instances, "instances");
    shadow_instances_ = instance_buffer(max_instances, "shadow-instances");
}

void SceneRenderer::draw_shadows(const FrameParams& frame, const DrawList& casters,
                                 const MeshStore& meshes) noexcept {
    shadow_counters_ = {};
    shadow_drawn_    = false;
    if (shadow_size_ == 0 || frame.shadow.strength <= 0.0f) {
        return;
    }
    const std::span<const Instance> all = casters.instances();
    G2T_ASSERT(all.size() <= max_instances_, "draw list larger than the renderer's buffer");
    sg_pass pass{};
    pass.attachments.depth_stencil = shadow_target_.get();
    pass.action.depth.load_action  = SG_LOADACTION_CLEAR;
    pass.action.depth.store_action = SG_STOREACTION_STORE;
    pass.action.depth.clear_value  = 1.0f;
    pass.label                     = "shadow-pass";
    sg_begin_pass(&pass);
    if (!all.empty()) {
        sg_write_buffer_desc write{};
        write.src.data   = {all.data(), all.size_bytes()};
        write.dst.buffer = shadow_instances_.get();
        sg_write_buffer_transient(&write);
        const shadow_frame_t block{.light_view_projection = frame.shadow.view_projection};
        sg_apply_pipeline(shadow_pipeline_.get());
        sg_apply_uniforms(UB_shadow_frame, SG_RANGE(block));
        draw_batches(casters, meshes, shadow_instances_.get(), {}, {}, shadow_counters_);
    }
    sg_end_pass();
    shadow_drawn_ = true;
}

void SceneRenderer::draw(const FrameParams& frame, const DrawList& list, const MeshStore& meshes,
                         std::span<const bool> emphasized, std::span<const f32> glow) noexcept {
    counters_                           = {};
    const std::span<const Instance> all = list.instances();
    G2T_ASSERT(all.size() <= max_instances_, "draw list larger than the renderer's buffer");
    const f32        texel    = 1.0f / static_cast<f32>(std::max(shadow_size_, 1u));
    const lighting_t lighting = lighting_block(frame, shadow_drawn_, texel);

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
            .shadow_matrix =
                clip_to_texture(clip_depth_, origin_top_left_) * frame.shadow.view_projection,
            .fog_scale = {1.0f / frame.fog.end, frame.bend.down, frame.bend.start, 0.0f},
        };
        sg_apply_pipeline(lit_pipeline_.get());
        sg_apply_uniforms(UB_frame, SG_RANGE(frame_block));
        sg_apply_uniforms(UB_lighting, SG_RANGE(lighting));
        const Emphasis emphasis{
            .emphasized = emphasized,
            .glow       = glow,
            .surface    = frame.surface.meshes,
            .surface_band =
                xyz(frame.surface.centre * (1.0f / frame.fog.end),
                    frame.surface.reach > 0.0f ? frame.fog.end / frame.surface.reach : 0.0f),
            .surface_color = rgb(frame.surface.color, frame.surface.fringe),
            .surface_axis  = {frame.surface.normal.x, frame.surface.normal.y, 0, 0},
            .scenery       = frame.lighting.rim_scenery,
            .clearance     = frame.lighting.emphasized_clearance,
        };
        draw_batches(list, meshes, instances_.get(), shadow_texture_.get(), shadow_sampler_.get(),
                     counters_, &emphasis);
    }

    const sky_frame_t sky = sky_block(frame.camera);
    sg_apply_pipeline(sky_pipeline_.get());
    sg_apply_uniforms(UB_sky_frame, SG_RANGE(sky));
    sg_apply_uniforms(UB_lighting, SG_RANGE(lighting));
    sg_draw(0, 3, 1);
    ++counters_.draw_calls;
    shadow_drawn_ = false;

    // The bubble (C25), over the scene and the sky: none, or the camera
    // inside it.
    const Bubble& bubble = frame.bubble;
    // Bent with the world it surrounds (C16 T5).
    const Vec3 centre = bent(bubble.centre, frame.bend);
    if (bubble.radius <= 0.0f || bubble.opacity <= 0.0f || length(centre) <= bubble.radius * 1.5f) {
        return;
    }
    const Vec3           forward = normalize(frame.camera.forward);
    const Vec3           right   = normalize(cross(forward, frame.camera.up));
    const Vec3           up      = cross(right, forward);
    const bubble_frame_t block{
        .bubble_view_projection = frame.camera.view_projection(clip_depth_),
        .centre                 = xyz(centre, bubble.radius),
        .right                  = xyz(right),
        .up                     = xyz(up),
        .rim_color              = rgb(bubble.color, bubble.opacity),
        .look                   = {bubble.time, bubble.sharpness, bubble.ripple, bubble.core},
    };
    sg_apply_pipeline(bubble_pipeline_.get());
    sg_apply_uniforms(UB_bubble_frame, SG_RANGE(block));
    sg_apply_uniforms(UB_lighting, SG_RANGE(lighting));
    sg_draw(0, 6, 1);
    ++counters_.draw_calls;
}

} // namespace g2t::gfx
