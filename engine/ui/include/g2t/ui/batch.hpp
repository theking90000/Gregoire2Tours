#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/ui/text.hpp>

#include <array>
#include <span>
#include <string_view>

namespace g2t::ui {

// A line around a shape (outside it), or a border (inside its edge). For
// text, its width is in em, so that it follows the text's size.
struct Outline {
    f32  width = 0.0f;
    Rgba color = kClear;
};

// A soft shadow under a shape: moved `offset` points down, blurred over
// `blur` points.
struct DropShadow {
    f32  offset = 0.0f;
    f32  blur   = 0.0f;
    Rgba color  = kClear;
};

// A rounded box: panels, pills, buttons (C12, decision 5).
struct BoxStyle {
    Rgba       top    = kClear; // a vertical gradient, top to bottom
    Rgba       bottom = kClear;
    f32        radius = 0.0f; // of the corners; at most half the short side
    Outline    border{};      // inside the edge
    Outline    outline{};     // around the box, outside
    DropShadow shadow{};
    f32        sheen = 0.0f; // the upper half of the face, lightened towards white
};

// A five-pointed star, pointing up.
struct StarStyle {
    Rgba    top    = kClear; // a vertical gradient, top to bottom
    Rgba    bottom = kClear;
    f32     inner  = 0.5f; // the depth of its hollows: 0.5 a classic star, lower fatter
    Outline outline{};
};

// A coin seen from the front: a rim, a groove, a disc and a star.
struct CoinStyle {
    Rgba    rim    = kClear;
    Rgba    disc   = kClear;
    Rgba    groove = kClear;
    Rgba    star   = kClear;
    Outline outline{};
};

// The text's shadow, in em: moved by `offset` (y down), its edge softened
// over `softness`.
struct TextShadow {
    Vec2 offset{};
    f32  softness = 0.0f;
    Rgba color    = kClear;
};

struct TextStyle {
    f32        size  = 16.0f; // em size, points
    Rgba       color = kClear;
    Outline    outline{}; // width in em
    TextShadow shadow{};
    Digits     digits = Digits::Proportional;
};

// What a quad draws; every shape is computed by the fragment shader
// (shaders/ui.glsl), without images.
enum class QuadKind : u8 {
    Glyph, // params: shadow offset x, y, softness (texels); colors: fill, outline, shadow
    Box,   // params: radius, border, shadow offset, shadow blur; colors: top, bottom,
           // border, shadow, outline; sheen
    Star,  // params: inner ratio; colors: top, bottom, outline
    Coin,  // colors: rim, disc, groove, star, outline
};

// One quad of the batch, as the GPU reads it (one instance each). Points,
// y down, from the screen's top left.
struct Quad {
    Rect                rect{};  // the part of the screen it covers
    Rect                local{}; // the shape's coordinates at rect.min and rect.max: atlas uv
                                 // for a glyph, points from the shape's centre otherwise
    Vec2                half{};  // the shape's half size (shapes only)
    f32                 kind    = 0.0f; // a QuadKind
    f32                 outline = 0.0f; // its width: texels for a glyph, points for a shape
    Vec4                params{};       // by kind (QuadKind)
    f32                 sheen = 0.0f;   // boxes only
    std::array<Rgba, 5> colors{};
};

// The interface of one frame, as quads in the order they are drawn: what
// ui::Renderer sends to the GPU in one draw call (C12, decision 7). Fixed
// capacity, never allocates; quads past it are dropped and counted. Text
// is laid out with the font whose atlas the renderer holds.
//
//     batch.clear();
//     batch.box(pill, pill_style);
//     batch.text(font, "48210", pen, digits_style);
//     renderer.draw(batch, screen.size);
class Batch {
public:
    static constexpr usize kCapacity = 512;

    void clear() noexcept;

    void box(const Rect& rect, const BoxStyle& style) noexcept;
    void star(Vec2 center, f32 diameter, const StarStyle& style) noexcept;
    void coin(Vec2 center, f32 diameter, const CoinStyle& style) noexcept;

    // A line of text, its pen starting at `pen` on the baseline. Outlines
    // and shadows of the whole line first, then the fills, so that an
    // outline never covers the next glyph (C12, decision 15). Returns the
    // line's width.
    f32 text(const Font& font, std::string_view text, Vec2 pen, const TextStyle& style) noexcept;

    [[nodiscard]] std::span<const Quad> quads() const noexcept {
        return std::span(quads_).first(count_);
    }
    // Quads that did not fit since the last clear().
    [[nodiscard]] u32 dropped() const noexcept { return dropped_; }

private:
    void push(const Quad& quad) noexcept;

    std::array<Quad, kCapacity> quads_{};
    usize                       count_   = 0;
    u32                         dropped_ = 0;
};

} // namespace g2t::ui
