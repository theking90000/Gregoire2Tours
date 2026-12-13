#include <g2t/core/assert.hpp>
#include <g2t/core/log.hpp>
#include <g2t/gfx/device.hpp>
#include <g2t/ui/renderer.hpp>

// Uses g2t::Vec4 for vec4 (@ctype).
#include <g2t/core/math/vec.hpp>
#include <shaders/ui.glsl.h>

#include <cstddef>

namespace g2t::ui {

namespace {

// The quad's layout is the shader's: one instance attribute per field.
static_assert(sizeof(Quad) == 100);
static_assert(offsetof(Quad, kind) == offsetof(Quad, half) + 8 &&
                  offsetof(Quad, outline) == offsetof(Quad, half) + 12,
              "half, kind and outline make the shader's `shape` attribute");
static_assert(offsetof(Quad, angle) == offsetof(Quad, sheen) + 4 &&
                  offsetof(Quad, pivot) == offsetof(Quad, sheen) + 8,
              "sheen, angle and pivot make the shader's `extra` attribute");
static_assert(sizeof(Rgba) == 4);

// The four corners of a quad, as a strip (the vertex shader places them).
constexpr int kCorners = 4;

[[nodiscard]] sg_pipeline_desc ui_pipeline(sg_shader shader) noexcept {
    sg_pipeline_desc desc{};
    desc.shader         = shader;
    desc.primitive_type = SG_PRIMITIVETYPE_TRIANGLE_STRIP;
    // Never culled: with y down on the screen, the quads wind clockwise.
    desc.cull_mode                   = SG_CULLMODE_NONE;
    desc.layout.buffers[0].stride    = sizeof(Quad);
    desc.layout.buffers[0].step_func = SG_VERTEXSTEP_PER_INSTANCE;
    const auto attribute             = [&](int location, usize offset, sg_vertex_format format) {
        desc.layout.attrs[location] = {
            .buffer_index = 0,
            .offset       = static_cast<int>(offset),
            .format       = format,
        };
    };
    attribute(ATTR_ui_rect, offsetof(Quad, rect), SG_VERTEXFORMAT_FLOAT4);
    attribute(ATTR_ui_local, offsetof(Quad, local), SG_VERTEXFORMAT_FLOAT4);
    attribute(ATTR_ui_shape, offsetof(Quad, half), SG_VERTEXFORMAT_FLOAT4);
    attribute(ATTR_ui_params, offsetof(Quad, params), SG_VERTEXFORMAT_FLOAT4);
    attribute(ATTR_ui_extra, offsetof(Quad, sheen), SG_VERTEXFORMAT_FLOAT4);
    const int colors[] = {
        ATTR_ui_color0, ATTR_ui_color1, ATTR_ui_color2, ATTR_ui_color3, ATTR_ui_color4,
    };
    for (usize i = 0; i < std::size(colors); ++i) {
        attribute(colors[i], offsetof(Quad, colors) + (i * sizeof(Rgba)), SG_VERTEXFORMAT_UBYTE4N);
    }
    // Over the scene, whatever its depth; premultiplied output.
    desc.depth.compare       = SG_COMPAREFUNC_ALWAYS;
    desc.depth.write_enabled = false;
    auto& blend              = desc.colors[0].blend;
    blend.enabled            = true;
    blend.src_factor_rgb     = SG_BLENDFACTOR_ONE;
    blend.dst_factor_rgb     = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    blend.src_factor_alpha   = SG_BLENDFACTOR_ONE;
    blend.dst_factor_alpha   = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    desc.label               = "ui";
    return desc;
}

} // namespace

Renderer::Renderer([[maybe_unused]] const gfx::Device& device, const Font& font,
                   const FontImage& image)
    : atlas_{
          static_cast<f32>(image.width),
          static_cast<f32>(image.height),
          font.atlas().distance_range,
          0.0f,
      } {
    G2T_ASSERT(image.width == font.atlas().width && image.height == font.atlas().height,
               "the atlas image does not match its font");
    shader_ = gfx::Shader(sg_make_shader(ui_shader_desc(sg_query_backend())));
    const sg_pipeline_desc pipeline = ui_pipeline(shader_.get());
    pipeline_                       = gfx::Pipeline(sg_make_pipeline(&pipeline));

    // Rewritten every frame (sokol keeps one copy per frame in flight).
    sg_buffer_desc quads{};
    quads.size                  = Batch::kCapacity * sizeof(Quad);
    quads.usage.vertex_buffer   = true;
    quads.usage.write_transient = true;
    quads.label                 = "ui-quads";
    quads_                      = gfx::Buffer(sg_make_buffer(&quads));

    // The atlas, uploaded once: one byte a texel, no mipmaps (the SDF stays
    // sharp at every size without them).
    sg_image_desc texture{};
    texture.width        = static_cast<int>(image.width);
    texture.height       = static_cast<int>(image.height);
    texture.pixel_format = SG_PIXELFORMAT_R8;
    texture.data         = {image.texels.data(), image.texels.size()};
    texture.label        = "ui-atlas";
    texture_             = gfx::Texture(sg_make_image(&texture));
    sg_view_desc view{};
    view.texture.image = texture_.get();
    texture_view_      = gfx::View(sg_make_view(&view));
    sg_sampler_desc sampler{};
    sampler.min_filter = SG_FILTER_LINEAR;
    sampler.mag_filter = SG_FILTER_LINEAR;
    sampler.wrap_u     = SG_WRAP_CLAMP_TO_EDGE;
    sampler.wrap_v     = SG_WRAP_CLAMP_TO_EDGE;
    sampler.label      = "ui-atlas";
    sampler_           = gfx::Sampler(sg_make_sampler(&sampler));
}

void Renderer::draw(const Batch& batch, Vec2 screen) noexcept {
    draw_calls_                       = 0;
    const std::span<const Quad> quads = batch.quads();
    if (batch.dropped() > 0 && !warned_overflow_) {
        warned_overflow_ = true;
        log::warning("ui: {} quads did not fit in the batch ({})", batch.dropped(),
                     Batch::kCapacity);
    }
    // A transient buffer must not be bound unless written this frame.
    if (quads.empty() || screen.x <= 0.0f || screen.y <= 0.0f) {
        return;
    }
    sg_write_buffer_desc write{};
    write.src.data   = {quads.data(), quads.size_bytes()};
    write.dst.buffer = quads_.get();
    sg_write_buffer_transient(&write);

    sg_bindings bindings{};
    bindings.vertex_buffers[0]           = quads_.get();
    bindings.views[VIEW_atlas_texture]   = texture_view_.get();
    bindings.samplers[SMP_atlas_sampler] = sampler_.get();
    const ui_screen_t screen_block{.screen = {screen.x, screen.y, 0.0f, 0.0f}};
    const ui_atlas_t  atlas_block{.atlas = atlas_};

    sg_apply_pipeline(pipeline_.get());
    sg_apply_bindings(&bindings);
    sg_apply_uniforms(UB_ui_screen, SG_RANGE(screen_block));
    sg_apply_uniforms(UB_ui_atlas, SG_RANGE(atlas_block));
    sg_draw(0, kCorners, static_cast<int>(quads.size()));
    draw_calls_ = 1;
}

} // namespace g2t::ui
