#include <g2t/core/assert.hpp>
#include <g2t/core/log.hpp>
#include <g2t/gfx/device.hpp>
#include <g2t/gfx/render_target.hpp>

#include <sokol_app.h>
#include <sokol_gfx.h>
#include <sokol_glue.h>
#include <sokol_log.h>

namespace g2t::gfx {

namespace {

[[nodiscard]] constexpr const char* backend_name(sg_backend backend) noexcept {
    switch (backend) {
    case SG_BACKEND_GLCORE: return "OpenGL";
    case SG_BACKEND_GLES3: return "WebGL2 / GLES3";
    case SG_BACKEND_D3D11: return "Direct3D 11";
    case SG_BACKEND_METAL_IOS:
    case SG_BACKEND_METAL_MACOS:
    case SG_BACKEND_METAL_SIMULATOR: return "Metal";
    case SG_BACKEND_WGPU: return "WebGPU";
    case SG_BACKEND_VULKAN: return "Vulkan";
    case SG_BACKEND_DUMMY: return "dummy";
    }
    return "unknown";
}

[[nodiscard]] constexpr ClipDepth clip_depth_of(sg_backend backend) noexcept {
    return backend == SG_BACKEND_GLCORE || backend == SG_BACKEND_GLES3 ? ClipDepth::MinusOneToOne
                                                                       : ClipDepth::ZeroToOne;
}

[[maybe_unused]] [[nodiscard]] constexpr bool is_srgb(sg_pixel_format format) noexcept {
    return format == SG_PIXELFORMAT_SRGB8A8 || format == SG_PIXELFORMAT_SBGR8A8;
}

// Room for a few hundred meshes (two buffers each) and the renderer's own.
constexpr int kBufferPoolSize = 512;

} // namespace

Device::Device() {
    sg_desc desc{};
    desc.environment      = sglue_environment();
    desc.logger.func      = slog_func;
    desc.buffer_pool_size = kBufferPoolSize;
    sg_setup(&desc);
    G2T_ASSERT(sg_isvalid(), "sokol_gfx failed to initialize");
    clip_depth_ = clip_depth_of(sg_query_backend());
    backend_    = backend_name(sg_query_backend());

    const sg_swapchain swapchain = sglue_swapchain();
    // An sRGB swapchain would encode a second time what the shaders encode.
    G2T_ASSERT(!is_srgb(swapchain.color_format), "the swapchain must not be sRGB");
    log::info("graphics backend: {}, {}x{} framebuffer, {}x MSAA", backend_, swapchain.width,
              swapchain.height, swapchain.sample_count);
}

Device::~Device() {
    sg_shutdown();
}

void Device::begin_frame(Color clear, const RenderTarget* target) noexcept {
    sg_pass     pass{};
    const Color encoded               = encode_srgb(clear);
    pass.action.colors[0].load_action = SG_LOADACTION_CLEAR;
    pass.action.colors[0].clear_value = {encoded.r, encoded.g, encoded.b, encoded.a};
    // Depth is only needed during the pass: never stored (cheap on the
    // tile-based GPUs of phones).
    pass.action.depth.load_action  = SG_LOADACTION_CLEAR;
    pass.action.depth.store_action = SG_STOREACTION_DONTCARE;
    pass.action.depth.clear_value  = 1.0f;
    if (target == nullptr) {
        pass.swapchain = sglue_swapchain();
    } else {
        pass.attachments = target->attachments();
        // With MSAA only the resolved image is kept.
        if (target->multisampled()) {
            pass.action.colors[0].store_action = SG_STOREACTION_DONTCARE;
        }
    }
    sg_begin_pass(&pass);
}

void Device::end_frame() noexcept {
    sg_end_pass();
    sg_commit();
}

} // namespace g2t::gfx
