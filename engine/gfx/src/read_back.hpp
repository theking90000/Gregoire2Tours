#pragma once

#include <g2t/core/types.hpp>
#include <g2t/gfx/render_target.hpp>

#include <sokol_gfx.h>

#include <expected>
#include <string>

namespace g2t::gfx {

// Reads `image` (single-sampled, `format`: RGBA8 or BGRA8) back from the
// GPU with Metal, once the frame that drew it is submitted (read_metal.mm).
[[nodiscard]] std::expected<Screenshot, std::string>
read_metal(sg_image image, sg_pixel_format format, i32 width, i32 height);

} // namespace g2t::gfx
