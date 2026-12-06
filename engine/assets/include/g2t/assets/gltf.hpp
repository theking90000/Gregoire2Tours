#pragma once

#include <g2t/assets/error.hpp>
#include <g2t/assets/mesh.hpp>

#include <cstddef>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace g2t::assets {

// Reads a binary glTF (.glb) into a single mesh: every triangle primitive of
// the default scene, with its node transforms applied. Decodes meshopt
// compression (EXT_meshopt_compression) and quantized attributes
// (KHR_mesh_quantization), as produced by tools/assets. Texture image formats
// (EXT_texture_webp) are accepted, the textures themselves ignored.
//
// Each primitive needs POSITION and NORMAL. COLOR_0 is optional: without it,
// the material's base colour (or white) is used. Textures are ignored.
// `name` only labels the error messages (usually the file path).
[[nodiscard]] std::expected<Mesh, Error> load_glb(std::span<const std::byte> bytes,
                                                  std::string_view           name);

struct NamedMesh {
    std::string name;
    Mesh        mesh;
};

// Like load_glb, but one mesh per node at the root of the scene (with its
// children), named after the node, in the order of the file: how the
// silhouettes file stores one stand-in per model. Every root node needs a
// name and triangles.
[[nodiscard]] std::expected<std::vector<NamedMesh>, Error>
load_glb_parts(std::span<const std::byte> bytes, std::string_view name);

} // namespace g2t::assets
