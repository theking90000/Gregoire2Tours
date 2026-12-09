#include <g2t/core/assert.hpp>
#include <g2t/gfx/device.hpp>
#include <g2t/gfx/render_target.hpp>

#include "read_back.hpp"
#include <stb_image_write.h>

#include <format>

namespace g2t::gfx {

namespace {

[[nodiscard]] Texture make_image(i32 width, i32 height, sg_pixel_format format, int samples,
                                 bool depth, bool resolve, const char* label) noexcept {
    sg_image_desc desc{};
    desc.usage.color_attachment         = !depth && !resolve;
    desc.usage.resolve_attachment       = resolve;
    desc.usage.depth_stencil_attachment = depth;
    desc.width                          = width;
    desc.height                         = height;
    desc.pixel_format                   = format;
    desc.sample_count                   = samples;
    desc.label                          = label;
    return Texture(sg_make_image(&desc));
}

} // namespace

std::expected<void, std::string> write_png(const std::string& path, const Screenshot& image) {
    constexpr int kChannels = 3;
    const int     stride    = image.width * kChannels;
    G2T_ASSERT(image.rgb.size() == static_cast<usize>(stride) * static_cast<usize>(image.height));
    if (stbi_write_png(path.c_str(), image.width, image.height, kChannels, image.rgb.data(),
                       stride) == 0) {
        return std::unexpected(std::format("cannot write {}", path));
    }
    return {};
}

bool RenderTarget::can_read() noexcept {
#ifdef G2T_READ_METAL
    return true;
#else
    return false;
#endif
}

RenderTarget::RenderTarget([[maybe_unused]] const Device& device, i32 width, i32 height)
    : width_(width), height_(height) {
    // Exactly like the window's framebuffer: the pipelines were made for it.
    const sg_environment_defaults window = sg_query_desc().environment.defaults;
    format_                              = window.color_format;
    const int samples                    = window.sample_count;
    color_ = make_image(width, height, format_, samples, false, false, "capture-color");
    depth_ = make_image(width, height, window.depth_format, samples, true, false, "capture-depth");

    sg_view_desc color{};
    color.color_attachment.image = color_.get();
    color_view_                  = View(sg_make_view(&color));
    sg_view_desc depth{};
    depth.depth_stencil_attachment.image = depth_.get();
    depth_view_                          = View(sg_make_view(&depth));
    if (samples > 1) {
        resolve_ = make_image(width, height, format_, 1, false, true, "capture-resolve");
        sg_view_desc resolve{};
        resolve.resolve_attachment.image = resolve_.get();
        resolve_view_                    = View(sg_make_view(&resolve));
    }
}

sg_attachments RenderTarget::attachments() const noexcept {
    sg_attachments attachments{};
    attachments.colors[0]     = color_view_.get();
    attachments.resolves[0]   = resolve_view_.get();
    attachments.depth_stencil = depth_view_.get();
    return attachments;
}

std::expected<Screenshot, std::string> RenderTarget::read() const {
#ifdef G2T_READ_METAL
    return read_metal(multisampled() ? resolve_.get() : color_.get(), format_, width_, height_);
#else
    return std::unexpected("reading a frame back works with Metal only, for now");
#endif
}

} // namespace g2t::gfx
