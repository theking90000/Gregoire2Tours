#include <g2t/ui/font.hpp>

#include <stb_image.h>
#include <yyjson.h>

#include <algorithm>
#include <format>
#include <limits>
#include <memory>
#include <optional>
#include <utility>

namespace g2t::ui {

namespace {

constexpr std::string_view kFormat   = "g2t-font-atlas";
constexpr u64              kVersion  = 1;
constexpr u32              kFallback = '?';

struct DocumentFree {
    void operator()(yyjson_doc* document) const noexcept { yyjson_doc_free(document); }
};
using Document = std::unique_ptr<yyjson_doc, DocumentFree>;

using Fail = std::unexpected<FontError>;

// Reads the fields of the atlas's JSON, remembering the first problem.
// The file is generated (`just font-atlas`): checking that every field is
// there and of the right type is enough, its values are trusted.
class Reader {
public:
    explicit Reader(std::string_view source) noexcept : source_(source) {}

    [[nodiscard]] yyjson_val* object(yyjson_val* parent, const char* key) {
        yyjson_val* value = yyjson_obj_get(parent, key);
        if (!yyjson_is_obj(value)) {
            problem(key, "an object");
            return nullptr;
        }
        return value;
    }

    [[nodiscard]] yyjson_val* array(yyjson_val* parent, const char* key) {
        yyjson_val* value = yyjson_obj_get(parent, key);
        if (!yyjson_is_arr(value)) {
            problem(key, "an array");
            return nullptr;
        }
        return value;
    }

    [[nodiscard]] f32 number(yyjson_val* parent, const char* key) {
        const yyjson_val* value = yyjson_obj_get(parent, key);
        if (!yyjson_is_num(value)) {
            problem(key, "a number");
            return 0.0f;
        }
        return static_cast<f32>(yyjson_get_num(value));
    }

    [[nodiscard]] u32 whole(yyjson_val* parent, const char* key) {
        const yyjson_val* value = yyjson_obj_get(parent, key);
        if (!yyjson_is_uint(value) || yyjson_get_uint(value) > std::numeric_limits<u32>::max()) {
            problem(key, "a whole number");
            return 0;
        }
        return static_cast<u32>(yyjson_get_uint(value));
    }

    [[nodiscard]] std::string_view text(yyjson_val* parent, const char* key) {
        const yyjson_val* value = yyjson_obj_get(parent, key);
        if (!yyjson_is_str(value)) {
            problem(key, "a string");
            return {};
        }
        return {yyjson_get_str(value), yyjson_get_len(value)};
    }

    void problem(std::string_view key, std::string_view expected) {
        if (!error_) {
            error_ = std::format("{}: \"{}\" should be {}", source_, key, expected);
        }
    }
    void problem(std::string message) {
        if (!error_) {
            error_ = std::format("{}: {}", source_, message);
        }
    }

    [[nodiscard]] bool failed() const noexcept { return error_.has_value(); }
    [[nodiscard]] Fail fail() const { return Fail(FontError{error_.value_or("")}); }

private:
    std::string_view           source_;
    std::optional<std::string> error_;
};

[[nodiscard]] Glyph read_glyph(Reader& read, yyjson_val* entry, const AtlasInfo& atlas) {
    Glyph glyph{
        .code    = read.whole(entry, "unicode"),
        .advance = read.number(entry, "advance"),
    };
    yyjson_val* plane = yyjson_obj_get(entry, "planeBounds");
    if (plane == nullptr) {
        return glyph; // no ink: a space
    }
    yyjson_val* texels = read.object(entry, "atlasBounds");
    if (texels == nullptr || !yyjson_is_obj(plane)) {
        read.problem("planeBounds", "an object, with atlasBounds");
        return glyph;
    }
    glyph.inked  = true;
    glyph.bounds = {
        .left   = read.number(plane, "left"),
        .bottom = read.number(plane, "bottom"),
        .right  = read.number(plane, "right"),
        .top    = read.number(plane, "top"),
    };
    // Normalized once here: the shader samples the atlas in [0, 1].
    const Vec2 per_texel{
        1.0f / static_cast<f32>(atlas.width),
        1.0f / static_cast<f32>(atlas.height),
    };
    glyph.uv = {
        .min = Vec2{read.number(texels, "left"), read.number(texels, "top")} * per_texel,
        .max = Vec2{read.number(texels, "right"), read.number(texels, "bottom")} * per_texel,
    };
    return glyph;
}

[[nodiscard]] constexpr u64 pair_key(u32 first, u32 second) noexcept {
    return (static_cast<u64>(first) << 32u) | second;
}

} // namespace

std::expected<Font, FontError> Font::parse(std::string_view json, std::string_view source) {
    Reader          read(source);
    yyjson_read_err error{};
    // yyjson only writes to its input with YYJSON_READ_INSITU.
    const Document document(yyjson_read_opts(const_cast<char*>(json.data()), // NOLINT
                                             json.size(), YYJSON_READ_NOFLAG, nullptr, &error));
    if (!document) {
        read.problem(std::format("not JSON ({} at byte {})",
                                 error.msg != nullptr ? error.msg : "unreadable", error.pos));
        return read.fail();
    }
    yyjson_val* root = yyjson_doc_get_root(document.get());
    if (!yyjson_is_obj(root) || read.text(root, "format") != kFormat ||
        read.whole(root, "version") != kVersion) {
        read.problem(std::format("not a font atlas ({} version {})", kFormat, kVersion));
        return read.fail();
    }

    Font        font;
    yyjson_val* atlas = read.object(root, "atlas");
    if (atlas != nullptr) {
        if (read.text(atlas, "type") != "sdf" || read.text(atlas, "yOrigin") != "top") {
            read.problem("atlas",
                         R"(an SDF atlas, y from the top ("type": "sdf", "yOrigin": "top"))");
        }
        font.atlas_ = {
            .width          = read.whole(atlas, "width"),
            .height         = read.whole(atlas, "height"),
            .texels_per_em  = read.number(atlas, "size"),
            .distance_range = read.number(atlas, "distanceRange"),
            .image          = std::string(read.text(atlas, "image")),
        };
        if (font.atlas_.width == 0 || font.atlas_.height == 0) {
            read.problem("atlas", "a size that is not empty");
        }
    }
    if (yyjson_val* metrics = read.object(root, "metrics")) {
        font.metrics_ = {
            .line_height = read.number(metrics, "lineHeight"),
            .ascender    = read.number(metrics, "ascender"),
            .descender   = read.number(metrics, "descender"),
            .cap_height  = read.number(metrics, "capHeight"),
            .x_height    = read.number(metrics, "xHeight"),
        };
    }
    const yyjson_val* glyphs  = read.array(root, "glyphs");
    const yyjson_val* kerning = read.array(root, "kerning");
    if (read.failed()) {
        return read.fail();
    }

    font.glyphs_.reserve(yyjson_arr_size(glyphs));
    usize       index = 0;
    usize       count = 0;
    yyjson_val* entry = nullptr;
    yyjson_arr_foreach(glyphs, index, count, entry) {
        font.glyphs_.push_back(read_glyph(read, entry, font.atlas_));
    }
    font.kerning_.reserve(yyjson_arr_size(kerning));
    yyjson_arr_foreach(kerning, index, count, entry) {
        font.kerning_.push_back({
            .pair    = pair_key(read.whole(entry, "unicode1"), read.whole(entry, "unicode2")),
            .advance = read.number(entry, "advance"),
        });
    }
    if (read.failed()) {
        return read.fail();
    }

    std::ranges::sort(font.glyphs_, {}, &Glyph::code);
    std::ranges::sort(font.kerning_, {}, &KerningPair::pair);
    const auto fallback = std::ranges::lower_bound(font.glyphs_, kFallback, {}, &Glyph::code);
    if (fallback == font.glyphs_.end() || fallback->code != kFallback) {
        read.problem("glyphs", "a list with the question mark (drawn for a missing glyph)");
        return read.fail();
    }
    font.fallback_ = static_cast<usize>(fallback - font.glyphs_.begin());
    for (u32 digit = '0'; digit <= '9'; ++digit) {
        font.digit_advance_ = std::max(font.digit_advance_, font.glyph(digit).advance);
    }
    return font;
}

const Glyph& Font::glyph(u32 code) const noexcept {
    const auto found = std::ranges::lower_bound(glyphs_, code, {}, &Glyph::code);
    return found != glyphs_.end() && found->code == code ? *found : glyphs_[fallback_];
}

f32 Font::kerning(u32 first, u32 second) const noexcept {
    const u64  key   = pair_key(first, second);
    const auto found = std::ranges::lower_bound(kerning_, key, {}, &KerningPair::pair);
    return found != kerning_.end() && found->pair == key ? found->advance : 0.0f;
}

std::expected<FontImage, FontError> decode_font_image(std::span<const std::byte> png,
                                                      std::string_view           source) {
    int width    = 0;
    int height   = 0;
    int channels = 0;
    // One channel asked for: stb converts, should the file ever have more.
    const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): bytes as stb's bytes
        stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(png.data()),
                              static_cast<int>(png.size()), &width, &height, &channels, 1),
        &stbi_image_free);
    if (!pixels) {
        return Fail(
            FontError{std::format("{}: not a PNG image ({})", source, stbi_failure_reason())});
    }
    const auto size = static_cast<usize>(width) * static_cast<usize>(height);
    // Not std::from_range: Linux's C++ library has it only from GCC 15 (C36).
    const std::span<const u8> texels(pixels.get(), size);
    return FontImage{
        .width  = static_cast<u32>(width),
        .height = static_cast<u32>(height),
        .texels = std::vector<u8>(texels.begin(), texels.end()),
    };
}

} // namespace g2t::ui
