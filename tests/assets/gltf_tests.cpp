#include <g2t/assets/gltf.hpp>
#include <g2t/platform/file.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

#include <array>
#include <bit>
#include <cstring>
#include <format>
#include <set>
#include <string>
#include <string_view>
#include <vector>

using namespace g2t;
using assets::Rgba8;
using g2t::testing::near;

namespace {

using Bytes = std::vector<std::byte>;

template <typename T>
void append(Bytes& bytes, const T& value) {
    const usize at = bytes.size();
    bytes.resize(at + sizeof(T));
    std::memcpy(&bytes[at], &value, sizeof(T));
}

void append_chunk(Bytes& glb, u32 type, const Bytes& content, std::byte padding) {
    Bytes padded = content;
    while (padded.size() % 4 != 0) {
        padded.push_back(padding);
    }
    append(glb, static_cast<u32>(padded.size()));
    append(glb, type);
    glb.insert(glb.end(), padded.begin(), padded.end());
}

// A binary glTF from its JSON and binary chunks.
[[nodiscard]] Bytes make_glb(std::string_view json, const Bytes& bin) {
    Bytes json_bytes(json.size());
    std::memcpy(json_bytes.data(), json.data(), json.size());

    Bytes glb;
    append(glb, u32{0x46546C67}); // "glTF"
    append(glb, u32{2});
    append(glb, u32{0});                                       // total length, patched below
    append_chunk(glb, 0x4E4F534A, json_bytes, std::byte{' '}); // "JSON"
    if (!bin.empty()) {
        append_chunk(glb, 0x004E4942, bin, std::byte{0}); // "BIN"
    }
    const auto length = static_cast<u32>(glb.size());
    std::memcpy(&glb[8], &length, sizeof(length));
    return glb;
}

// One triangle in the XY plane, facing +Z: float positions and normals,
// 8-bit colours (red, green, blue) and 16-bit indices.
[[nodiscard]] Bytes triangle_bin() {
    Bytes bin;
    for (const Vec3 p : {Vec3{0, 0, 0}, Vec3{1, 0, 0}, Vec3{0, 1, 0}}) {
        append(bin, p);
    }
    for (int i = 0; i < 3; ++i) {
        append(bin, Vec3{0, 0, 1});
    }
    for (const Rgba8 c : {Rgba8{255, 0, 0, 255}, Rgba8{0, 255, 0, 255}, Rgba8{0, 0, 255, 255}}) {
        append(bin, c);
    }
    for (const u16 index : {u16{0}, u16{1}, u16{2}}) {
        append(bin, index);
    }
    return bin;
}

struct TriangleFile {
    std::string_view attributes = R"("POSITION": 0, "NORMAL": 1, "COLOR_0": 2)";
    std::string_view node       = R"({"mesh": 0})";
    std::string_view primitive  = R"("indices": 3)";
    std::string_view extra      = R"("materials": [])";
};

[[nodiscard]] Bytes triangle_glb(const TriangleFile& file = {}) {
    const std::string json = std::format(R"({{
        "asset": {{"version": "2.0"}},
        "buffers": [{{"byteLength": 90}}],
        "bufferViews": [
            {{"buffer": 0, "byteOffset": 0, "byteLength": 36}},
            {{"buffer": 0, "byteOffset": 36, "byteLength": 36}},
            {{"buffer": 0, "byteOffset": 72, "byteLength": 12}},
            {{"buffer": 0, "byteOffset": 84, "byteLength": 6}}
        ],
        "accessors": [
            {{"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3"}},
            {{"bufferView": 1, "componentType": 5126, "count": 3, "type": "VEC3"}},
            {{"bufferView": 2, "componentType": 5121, "normalized": true, "count": 3, "type": "VEC4"}},
            {{"bufferView": 3, "componentType": 5123, "count": 3, "type": "SCALAR"}}
        ],
        "meshes": [{{"name": "triangle", "primitives": [{{"attributes": {{{}}}, {}}}]}}],
        "nodes": [{}],
        "scenes": [{{"nodes": [0]}}],
        "scene": 0,
        {}
    }})",
                                         file.attributes, file.primitive, file.node, file.extra);
    return make_glb(json, triangle_bin());
}

[[nodiscard]] std::string load_error(const Bytes& glb) {
    const auto mesh = assets::load_glb(glb, "test.glb");
    REQUIRE_FALSE(mesh.has_value());
    return mesh.has_value() ? std::string{} : mesh.error().message;
}

[[nodiscard]] Bytes read_plane() {
    platform::FileLoader loader{std::string(G2T_SOURCE_DIR) + "assets"};
    const auto           request = loader.request("models/plane.glb");
    REQUIRE(request.has_value());
    const platform::FileRequest id = request.value_or(platform::FileRequest{});
    loader.update();
    const auto bytes = loader.take(id);
    REQUIRE(bytes.has_value());
    return bytes.value_or(Bytes{});
}

} // namespace

TEST_CASE("glb: a triangle with colours and indices") {
    const auto mesh = assets::load_glb(triangle_glb(), "triangle.glb");
    REQUIRE(mesh.has_value());
    REQUIRE(mesh->vertices.size() == 3);
    CHECK(mesh->indices == std::vector<u32>{0, 1, 2});
    CHECK(mesh->triangle_count() == 1);
    CHECK(near(mesh->vertices[1].position, Vec3{1, 0, 0}));
    CHECK(near(mesh->vertices[2].normal, Vec3{0, 0, 1}));
    CHECK(mesh->vertices[0].color == Rgba8{255, 0, 0, 255});
    CHECK(mesh->vertices[2].color == Rgba8{0, 0, 255, 255});
    CHECK(mesh->bounds == Box{.min = {0, 0, 0}, .max = {1, 1, 0}});
}

TEST_CASE("glb: node transforms are applied to positions and normals") {
    // Moved up by 10, rotated a quarter turn about Y, then scaled by 2.
    const auto mesh = assets::load_glb(triangle_glb({
                                           .node = R"({"mesh": 0, "translation": [0, 10, 0],
                                  "rotation": [0, 0.70710678, 0, 0.70710678],
                                  "scale": [2, 2, 2]})",
                                       }),
                                       "moved.glb");
    REQUIRE(mesh.has_value());
    CHECK(near(mesh->vertices[0].position, Vec3{0, 10, 0}, 1e-4f));
    CHECK(near(mesh->vertices[1].position, Vec3{0, 10, -2}, 1e-4f)); // +X turns to -Z
    CHECK(near(mesh->vertices[2].position, Vec3{0, 12, 0}, 1e-4f));
    CHECK(near(mesh->vertices[0].normal, Vec3{1, 0, 0}, 1e-4f)); // +Z turns to +X
    CHECK(near(mesh->bounds.min, Vec3{0, 10, -2}, 1e-4f));
    CHECK(near(mesh->bounds.max, Vec3{0, 12, 0}, 1e-4f));
}

TEST_CASE("glb: a mirroring transform keeps triangles facing out") {
    const auto mesh =
        assets::load_glb(triangle_glb({.node = R"({"mesh": 0, "scale": [-1, 1, 1]})"}), "m.glb");
    REQUIRE(mesh.has_value());
    CHECK(near(mesh->vertices[1].position, Vec3{-1, 0, 0}));
    CHECK(near(mesh->vertices[0].normal, Vec3{0, 0, 1}));
    CHECK(mesh->indices == std::vector<u32>{0, 2, 1}); // still counter-clockwise seen from +Z
}

TEST_CASE("glb: without vertex colours, the material colour is used") {
    const auto mesh = assets::load_glb(triangle_glb({
                                           .attributes = R"("POSITION": 0, "NORMAL": 1)",
                                           .primitive  = R"("indices": 3, "material": 0)",
                                           .extra      = R"("materials": [{"pbrMetallicRoughness":
                                               {"baseColorFactor": [1, 0.5, 0, 1]}}])",
                                       }),
                                       "plain.glb");
    REQUIRE(mesh.has_value());
    CHECK(mesh->vertices[0].color == Rgba8{255, 128, 0, 255});
}

TEST_CASE("glb: unindexed triangles get sequential indices") {
    const auto mesh = assets::load_glb(triangle_glb({.primitive = R"("mode": 4)"}), "flat.glb");
    REQUIRE(mesh.has_value());
    CHECK(mesh->indices == std::vector<u32>{0, 1, 2});
}

TEST_CASE("glb: invalid files are refused with a readable message") {
    const std::string_view text = "not a model";
    Bytes                  not_glb(text.size());
    std::memcpy(not_glb.data(), text.data(), text.size());
    CHECK(load_error(not_glb) == "test.glb: not a binary glTF (.glb)");

    CHECK(load_error(triangle_glb({.attributes = R"("POSITION": 0, "COLOR_0": 2)"})) ==
          R"(test.glb: no NORMAL attribute (mesh "triangle", primitive 0))");
    CHECK(load_error(triangle_glb({.primitive = R"("indices": 3, "mode": 1)"})) ==
          R"(test.glb: only triangles are supported (mesh "triangle", primitive 0))");
    CHECK(load_error(
              triangle_glb({.extra = R"("extensionsRequired": ["KHR_draco_mesh_compression"])"})) ==
          "test.glb: requires the unsupported extension KHR_draco_mesh_compression");

    Bytes truncated = read_plane();
    truncated.resize(truncated.size() / 2);
    CHECK(load_error(truncated) == "test.glb: truncated file");
}

TEST_CASE("glb: the game's plane, quantized and meshopt-compressed") {
    const auto mesh = assets::load_glb(read_plane(), "plane.glb");
    REQUIRE(mesh.has_value());
    CHECK(mesh->vertices.size() == 4974);
    CHECK(mesh->triangle_count() == 5626);

    // The bounding box of the source model, which tools/assets preserves
    // (generate-plane.mjs checks it to within 1 unit).
    CHECK(near(mesh->bounds.min, Vec3{-5.16f, 0.245f, -2013.54f}, 1.0f));
    CHECK(near(mesh->bounds.max, Vec3{1863.52f, 624.0f, -81.16f}, 1.0f));

    std::set<u32> colors;
    for (const assets::Vertex& vertex : mesh->vertices) {
        CHECK(near(length(vertex.normal), 1.0f, 1e-3f));
        CHECK(mesh->bounds.contains(vertex.position));
        colors.insert(std::bit_cast<u32>(vertex.color));
    }
    CHECK(colors.size() > 2); // a livery, not a single colour
    for (const u32 index : mesh->indices) {
        CHECK(index < mesh->vertices.size());
    }
}

TEST_CASE("glb parts: one named mesh per root node") {
    const auto parts = assets::load_glb_parts(
        triangle_glb({.node = R"({"mesh": 0, "name": "box.a", "translation": [0, 5, 0]})"}),
        "parts.glb");
    REQUIRE(parts.has_value());
    REQUIRE(parts->size() == 1);
    CHECK((*parts)[0].name == "box.a");
    CHECK((*parts)[0].mesh.triangle_count() == 1);
    CHECK(near((*parts)[0].mesh.bounds.min, Vec3{0, 5, 0}));

    const auto unnamed = assets::load_glb_parts(triangle_glb(), "parts.glb");
    REQUIRE_FALSE(unnamed.has_value());
    CHECK((unnamed ? std::string{} : unnamed.error().message) ==
          "parts.glb: a node at the root of the scene has no name");
}
