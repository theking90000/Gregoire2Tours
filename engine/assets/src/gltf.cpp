#include <g2t/assets/gltf.hpp>
#include <g2t/core/math/mat4.hpp>
#include <g2t/core/math/scalar.hpp>

#include <cgltf.h>
#include <meshoptimizer.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <format>
#include <memory>
#include <string>
#include <utility>

namespace g2t::assets {

namespace {

// Extensions a model may require: the ones tools/assets writes.
// Extensions a model may require: the ones tools/assets writes. Textures are
// ignored, so their image formats do not matter.
constexpr std::array<std::string_view, 3> kSupportedExtensions = {
    "EXT_meshopt_compression",
    "KHR_mesh_quantization",
    "EXT_texture_webp",
};

struct GltfFree {
    void operator()(cgltf_data* data) const noexcept { cgltf_free(data); }
};
using GltfData = std::unique_ptr<cgltf_data, GltfFree>;

template <typename T>
[[nodiscard]] std::span<T> items(T* first, cgltf_size count) noexcept {
    return first == nullptr ? std::span<T>{} : std::span<T>(first, count);
}

[[nodiscard]] constexpr std::string_view describe(cgltf_result result) noexcept {
    switch (result) {
    case cgltf_result_data_too_short: return "truncated file";
    case cgltf_result_unknown_format: return "not a binary glTF (.glb)";
    case cgltf_result_invalid_json: return "invalid JSON chunk";
    case cgltf_result_invalid_gltf: return "invalid glTF";
    case cgltf_result_out_of_memory: return "out of memory";
    case cgltf_result_legacy_gltf: return "glTF 1.0 is not supported";
    default: return "could not be read";
    }
}

// Error messages: `<file>: <what>`.
class Context {
public:
    explicit Context(std::string_view name) noexcept : name_(name) {}

    template <typename... Args>
    [[nodiscard]] std::unexpected<Error> fail(std::format_string<Args...> format,
                                              Args&&... args) const {
        return std::unexpected(
            Error{std::format("{}: {}", name_, std::format(format, std::forward<Args>(args)...))});
    }

private:
    std::string_view name_;
};

[[nodiscard]] std::expected<void, Error> check_extensions(const cgltf_data& data,
                                                          const Context&    context) {
    for (const char* const extension :
         items(data.extensions_required, data.extensions_required_count)) {
        const std::string_view required = extension;
        if (std::ranges::find(kSupportedExtensions, required) == kSupportedExtensions.end()) {
            return context.fail("requires the unsupported extension {}", required);
        }
    }
    return {};
}

// Decompresses every meshopt-compressed buffer view into memory owned by
// cgltf (freed by cgltf_free), where the accessor readers look first.
[[nodiscard]] std::expected<void, Error> decode_meshopt(std::span<cgltf_buffer_view> views,
                                                        const Context&               context) {
    for (cgltf_buffer_view& view : views) {
        if (view.has_meshopt_compression == 0) {
            continue;
        }
        const cgltf_meshopt_compression& compression = view.meshopt_compression;
        const cgltf_buffer*              source      = compression.buffer;
        if (source == nullptr || source->data == nullptr ||
            compression.offset + compression.size > source->size) {
            return context.fail("compressed data outside of the file");
        }
        if (compression.count * compression.stride != view.size) {
            return context.fail("compressed buffer view of inconsistent size");
        }
        const std::span<const unsigned char> encoded =
            std::span(static_cast<const unsigned char*>(source->data), source->size)
                .subspan(compression.offset, compression.size);

        // cgltf frees view.data with free().
        // NOLINTNEXTLINE(cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory)
        void* decoded = std::malloc(view.size);
        if (decoded == nullptr) {
            return context.fail("out of memory");
        }
        view.data = decoded;

        int status = -1;
        switch (compression.mode) {
        case cgltf_meshopt_compression_mode_attributes:
            status = meshopt_decodeVertexBuffer(decoded, compression.count, compression.stride,
                                                encoded.data(), encoded.size());
            break;
        case cgltf_meshopt_compression_mode_triangles:
            status = meshopt_decodeIndexBuffer(decoded, compression.count, compression.stride,
                                               encoded.data(), encoded.size());
            break;
        case cgltf_meshopt_compression_mode_indices:
            status = meshopt_decodeIndexSequence(decoded, compression.count, compression.stride,
                                                 encoded.data(), encoded.size());
            break;
        default: break;
        }
        if (status != 0) {
            return context.fail("corrupt meshopt compressed data");
        }

        switch (compression.filter) {
        case cgltf_meshopt_compression_filter_octahedral:
            meshopt_decodeFilterOct(decoded, compression.count, compression.stride);
            break;
        case cgltf_meshopt_compression_filter_quaternion:
            meshopt_decodeFilterQuat(decoded, compression.count, compression.stride);
            break;
        case cgltf_meshopt_compression_filter_exponential:
            meshopt_decodeFilterExp(decoded, compression.count, compression.stride);
            break;
        default: break;
        }
    }
    return {};
}

// Unpacks `accessor` as floats (dequantized), `components` per element.
[[nodiscard]] bool unpack(const cgltf_accessor& accessor, usize components, std::vector<f32>& out) {
    out.resize(accessor.count * components);
    return cgltf_accessor_unpack_floats(&accessor, out.data(), out.size()) == out.size();
}

[[nodiscard]] Vec3 vec3_at(const std::vector<f32>& values, usize index) noexcept {
    return {values[index * 3], values[(index * 3) + 1], values[(index * 3) + 2]};
}

[[nodiscard]] u8 to_u8(f32 value) noexcept {
    return static_cast<u8>(std::lround(saturate(value) * 255.0f));
}

// Normals follow the inverse transpose of the node's linear part. Its
// cofactor matrix is the same up to a positive factor (or a negative one,
// for a mirroring transform), and normals are renormalized anyway.
struct NormalTransform {
    Vec3 x, y, z;
    bool mirrors = false;

    explicit NormalTransform(const Mat4& m) noexcept {
        const Vec3 c0{m[0].x, m[0].y, m[0].z};
        const Vec3 c1{m[1].x, m[1].y, m[1].z};
        const Vec3 c2{m[2].x, m[2].y, m[2].z};
        x       = cross(c1, c2);
        y       = cross(c2, c0);
        z       = cross(c0, c1);
        mirrors = dot(c0, x) < 0.0f; // the determinant
        if (mirrors) {
            x = -x;
            y = -y;
            z = -z;
        }
    }

    [[nodiscard]] Vec3 operator()(Vec3 n) const noexcept {
        return normalize_or_zero((x * n.x) + (y * n.y) + (z * n.z));
    }
};

class MeshBuilder {
public:
    explicit MeshBuilder(const Context& context) noexcept : context_(context) {}

    [[nodiscard]] std::expected<void, Error> add_node(const cgltf_node& node) {
        if (node.mesh != nullptr) {
            std::array<f32, 16> matrix{};
            cgltf_node_transform_world(&node, matrix.data());
            const auto        world = std::bit_cast<Mat4>(matrix); // both column-major
            const cgltf_mesh& mesh  = *node.mesh;
            usize             index = 0;
            for (const cgltf_primitive& primitive : items(mesh.primitives, mesh.primitives_count)) {
                if (auto added = add_primitive(primitive, world); !added) {
                    const char* mesh_name = mesh.name != nullptr ? mesh.name : "";
                    return std::unexpected(Error{
                        std::format("{} (mesh \"{}\", primitive {})", added.error().message,
                                    mesh_name, index),
                    });
                }
                ++index;
            }
        }
        for (const cgltf_node* const child : items(node.children, node.children_count)) {
            if (auto added = add_node(*child); !added) {
                return added;
            }
        }
        return {};
    }

    [[nodiscard]] Mesh finish() && { return std::move(mesh_); }

private:
    [[nodiscard]] std::expected<void, Error> add_primitive(const cgltf_primitive& primitive,
                                                           const Mat4&            world) {
        if (primitive.type != cgltf_primitive_type_triangles) {
            return context_.fail("only triangles are supported");
        }
        const cgltf_accessor* positions =
            cgltf_find_accessor(&primitive, cgltf_attribute_type_position, 0);
        const cgltf_accessor* normals =
            cgltf_find_accessor(&primitive, cgltf_attribute_type_normal, 0);
        const cgltf_accessor* colors =
            cgltf_find_accessor(&primitive, cgltf_attribute_type_color, 0);
        if (positions == nullptr) {
            return context_.fail("no POSITION attribute");
        }
        if (normals == nullptr) {
            return context_.fail("no NORMAL attribute");
        }
        const usize count = positions->count;
        if (normals->count != count || (colors != nullptr && colors->count != count)) {
            return context_.fail("attributes of different lengths");
        }

        const usize color_components = colors != nullptr ? cgltf_num_components(colors->type) : 0;
        if (!unpack(*positions, 3, positions_) || !unpack(*normals, 3, normals_) ||
            (colors != nullptr && !unpack(*colors, color_components, colors_))) {
            return context_.fail("unreadable vertex attributes");
        }

        if (std::expected<void, Error> read = read_indices(primitive, count); !read) {
            return read;
        }

        const Rgba8           fallback = base_color(primitive.material);
        const NormalTransform normal_transform(world);
        const auto            first = static_cast<u32>(mesh_.vertices.size());
        for (usize i = 0; i < count; ++i) {
            Vertex vertex{
                .position = transform_point(world, vec3_at(positions_, i)),
                .normal   = normal_transform(vec3_at(normals_, i)),
                .color    = fallback,
            };
            if (colors != nullptr) {
                const usize at = i * color_components;
                vertex.color   = {
                    .r = to_u8(colors_[at]),
                    .g = to_u8(colors_[at + 1]),
                    .b = to_u8(colors_[at + 2]),
                    .a = color_components == 4 ? to_u8(colors_[at + 3]) : u8{255},
                };
            }
            mesh_.bounds = enclose(mesh_.bounds, vertex.position);
            mesh_.vertices.push_back(vertex);
        }

        // A mirroring transform turns the triangles inside out: swap two
        // corners to keep them counter-clockwise.
        for (usize i = 0; i + 2 < indices_.size(); i += 3) {
            const u32 b = indices_[i + 1];
            const u32 c = indices_[i + 2];
            mesh_.indices.push_back(first + indices_[i]);
            mesh_.indices.push_back(first + (normal_transform.mirrors ? c : b));
            mesh_.indices.push_back(first + (normal_transform.mirrors ? b : c));
        }
        return {};
    }

    [[nodiscard]] std::expected<void, Error> read_indices(const cgltf_primitive& primitive,
                                                          usize                  vertex_count) {
        if (primitive.indices == nullptr) {
            indices_.resize(vertex_count);
            for (usize i = 0; i < vertex_count; ++i) {
                indices_[i] = static_cast<u32>(i);
            }
        } else {
            const cgltf_accessor& accessor = *primitive.indices;
            indices_.resize(accessor.count);
            if (cgltf_accessor_unpack_indices(&accessor, indices_.data(), sizeof(u32),
                                              indices_.size()) != indices_.size()) {
                return context_.fail("unreadable indices");
            }
        }
        if (indices_.size() % 3 != 0) {
            return context_.fail("index count is not a multiple of 3");
        }
        for (const u32 index : indices_) {
            if (index >= vertex_count) {
                return context_.fail("index {} out of range ({} vertices)", index, vertex_count);
            }
        }
        return {};
    }

    [[nodiscard]] static Rgba8 base_color(const cgltf_material* material) noexcept {
        if (material == nullptr || material->has_pbr_metallic_roughness == 0) {
            return {};
        }
        const std::span<const f32, 4> factor{material->pbr_metallic_roughness.base_color_factor};
        return {
            .r = to_u8(factor[0]),
            .g = to_u8(factor[1]),
            .b = to_u8(factor[2]),
            .a = to_u8(factor[3]),
        };
    }

    Context context_;
    Mesh    mesh_;
    // Scratch buffers, reused from one primitive to the next.
    std::vector<f32> positions_;
    std::vector<f32> normals_;
    std::vector<f32> colors_;
    std::vector<u32> indices_;
};

} // namespace

namespace {

// A parsed file, its buffers decoded and validated, and its default scene.
struct Scene {
    GltfData           data;
    const cgltf_scene* scene = nullptr;
};

[[nodiscard]] std::expected<Scene, Error> read_scene(std::span<const std::byte> bytes,
                                                     const Context&             context) {
    // Checked first: a web server may answer a missing file with its HTML
    // page, which deserves a clearer message than a parse error.
    constexpr std::string_view kMagic = "glTF";
    if (bytes.size() < kMagic.size() ||
        std::memcmp(bytes.data(), kMagic.data(), kMagic.size()) != 0) {
        return context.fail("{}", describe(cgltf_result_unknown_format));
    }

    cgltf_options options{};
    options.type      = cgltf_file_type_glb;
    cgltf_data*  raw  = nullptr;
    cgltf_result read = cgltf_parse(&options, bytes.data(), bytes.size(), &raw);
    Scene        result{.data = GltfData(raw)};
    if (read != cgltf_result_success) {
        return context.fail("{}", describe(read));
    }
    cgltf_data& data = *result.data;
    if (auto supported = check_extensions(data, context); !supported) {
        return std::unexpected(std::move(supported.error()));
    }
    // Only the binary chunk and data: URIs: the file must hold everything.
    read = cgltf_load_buffers(&options, &data, nullptr);
    if (read != cgltf_result_success) {
        return context.fail("{}", describe(read));
    }
    if (auto decoded = decode_meshopt(items(data.buffer_views, data.buffer_views_count), context);
        !decoded) {
        return std::unexpected(std::move(decoded.error()));
    }
    read = cgltf_validate(&data);
    if (read != cgltf_result_success) {
        return context.fail("{}", describe(read));
    }

    result.scene = data.scene;
    if (result.scene == nullptr && data.scenes_count > 0) {
        result.scene = data.scenes;
    }
    if (result.scene == nullptr) {
        return context.fail("no scene");
    }
    return result;
}

} // namespace

std::expected<Mesh, Error> load_glb(std::span<const std::byte> bytes, std::string_view name) {
    const Context context(name);
    const auto    scene = read_scene(bytes, context);
    if (!scene) {
        return std::unexpected(scene.error());
    }
    MeshBuilder builder(context);
    for (const cgltf_node* const node : items(scene->scene->nodes, scene->scene->nodes_count)) {
        if (auto added = builder.add_node(*node); !added) {
            return std::unexpected(std::move(added.error()));
        }
    }
    Mesh mesh = std::move(builder).finish();
    if (mesh.indices.empty()) {
        return context.fail("no triangles");
    }
    return mesh;
}

std::expected<std::vector<NamedMesh>, Error> load_glb_parts(std::span<const std::byte> bytes,
                                                            std::string_view           name) {
    const Context context(name);
    const auto    scene = read_scene(bytes, context);
    if (!scene) {
        return std::unexpected(scene.error());
    }
    std::vector<NamedMesh> parts;
    for (const cgltf_node* const node : items(scene->scene->nodes, scene->scene->nodes_count)) {
        const std::string_view part = node->name != nullptr ? node->name : "";
        if (part.empty()) {
            return context.fail("a node at the root of the scene has no name");
        }
        MeshBuilder builder(context);
        if (auto added = builder.add_node(*node); !added) {
            return std::unexpected(std::move(added.error()));
        }
        Mesh mesh = std::move(builder).finish();
        if (mesh.indices.empty()) {
            return context.fail("node \"{}\" has no triangles", part);
        }
        parts.push_back({.name = std::string(part), .mesh = std::move(mesh)});
    }
    if (parts.empty()) {
        return context.fail("no triangles");
    }
    return parts;
}

} // namespace g2t::assets
