#pragma once

#include <g2t/assets/error.hpp>
#include <g2t/assets/mesh.hpp>

#include <cstddef>
#include <expected>
#include <span>
#include <string_view>

namespace g2t::assets {

// Reads a binary glTF (.glb) into a single mesh: every triangle primitive of
// the default scene, with its node transforms applied. Decodes meshopt
// compression (EXT_meshopt_compression) and quantized attributes
// (KHR_mesh_quantization), as produced by tools/assets.
//
// Each primitive needs POSITION and NORMAL. COLOR_0 is optional: without it,
// the material's base colour (or white) is used. Textures are ignored.
// `name` only labels the error messages (usually the file path).
[[nodiscard]] std::expected<Mesh, Error> load_glb(std::span<const std::byte> bytes,
                                                  std::string_view           name);

} // namespace g2t::assets
