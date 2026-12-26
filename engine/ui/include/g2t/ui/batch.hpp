#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/ui/text.hpp>

#include <array>
#include <span>
#include <string_view>
#include <utility>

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
    f32  size  = 16.0f; // em size, points
    Rgba color = kClear;
    // When not clear, the fill is a vertical gradient (C13): `color` at the
    // top of the capitals, `bottom` on the baseline (the menus' titles).
    Rgba       bottom = kClear;
    Outline    outline{}; // width in em
    TextShadow shadow{};
    Digits     digits = Digits::Proportional;
};

// The icons the shader draws (C13): simple silhouettes, each in a square
// but the ribbon, a band whose ends are cut in a V, which takes the
// quad's own proportions.
enum class Icon : u8 {
    Gear,   // eight teeth, a hole
    Trophy, // a bowl, two handles, a stem, a base
    Plus,
    Flag,   // on its pole
    Plane,  // seen from above, nose up
    List,   // three lines and their dots
    Play,   // a triangle pointing right
    Replay, // a ring open at the top right, its arrow
    Home,   // roof, walls, a door
    Back,   // an arrow to the left
    Ribbon,
    Magnet,  // a horseshoe magnet open upwards, its two poles cut off (C25)
    Flame,   // a teardrop flame, its heart cut out (C25: the afterburner)
    Upgrade, // an arrow rising above a bar
    Person,  // head and shoulders, drawn with two rounded boxes
};

// A disc that empties clockwise from noon like a clock (C25: the power-ups'
// gauges): the part left, `share` of the turn, before noon, in a vertical
// gradient; the part spent in its own colour; a border inside the edge and
// an outline around it.
struct PieStyle {
    Rgba    top    = kClear;
    Rgba    bottom = kClear;
    Rgba    spent  = kClear;
    Outline border{};
    Outline outline{};
};

// An icon: a vertical gradient, an outline around it.
struct IconStyle {
    Rgba    top    = kClear;
    Rgba    bottom = kClear;
    Outline outline{};
};

// A style `alpha` (0 to 1) as opaque as it was, every colour of it: an
// element fading in or out (C13, decision 11).
[[nodiscard]] BoxStyle  faded(BoxStyle style, f32 alpha) noexcept;
[[nodiscard]] TextStyle faded(TextStyle style, f32 alpha) noexcept;
[[nodiscard]] IconStyle faded(IconStyle style, f32 alpha) noexcept;
[[nodiscard]] StarStyle faded(StarStyle style, f32 alpha) noexcept;
[[nodiscard]] CoinStyle faded(CoinStyle style, f32 alpha) noexcept;
[[nodiscard]] PieStyle  faded(PieStyle style, f32 alpha) noexcept;

// What a quad draws; every shape is computed by the fragment shader
// (shaders/ui.glsl), without images.
enum class QuadKind : u8 {
    Glyph, // params: shadow offset x, y, softness (texels); colors: fill, outline, shadow,
           // fill at the bottom (a gradient: half = its position at the quad's top, bottom)
    Box,   // params: radius, border, shadow offset, shadow blur; colors: top, bottom,
           // border, shadow, outline; sheen
    Star,  // params: inner ratio; colors: top, bottom, outline
    Coin,  // colors: rim, disc, groove, star, outline
    Icon,  // params: the Icon; colors: top, bottom, outline
    Pie,   // params: the share left, border width; colors: top, bottom, spent, border, outline
};

// One quad of the batch, as the GPU reads it (one instance each). Points,
// y down, from the screen's top left.
struct Quad {
    Rect rect{};         // the part of the screen it covers, before its turn
    Rect local{};        // the shape's coordinates at rect.min and rect.max: atlas uv
                         // for a glyph, points from the shape's centre otherwise
    Vec2 half{};         // the shape's half size; for a glyph, its gradient's position
                         // (0 at the capitals' top, 1 on the baseline) at its top and bottom
    f32  kind    = 0.0f; // a QuadKind
    f32  outline = 0.0f; // its width: texels for a glyph, points for a shape
    Vec4 params{};       // by kind (QuadKind)
    f32  sheen = 0.0f;   // boxes only
    // The quad turned by `angle` (radians, clockwise on the screen) about
    // `pivot` (points): only its corners turn (Batch::rotated, C13).
    f32                 angle = 0.0f;
    Vec2                pivot{};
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
    // The credits of C13 take about 570 quads (their lines' outlines and
    // fills); the title screen about 190.
    static constexpr usize kCapacity = 1024;

    void clear() noexcept;

    void box(const Rect& rect, const BoxStyle& style) noexcept;
    void star(Vec2 center, f32 diameter, const StarStyle& style) noexcept;
    void coin(Vec2 center, f32 diameter, const CoinStyle& style) noexcept;
    // A disc `share` (0 to 1) of it left, emptied clockwise from noon.
    void pie(Vec2 center, f32 diameter, f32 share, const PieStyle& style) noexcept;
    // An icon centred on `center`, `size` points (square but the ribbon).
    void icon(Icon icon, Vec2 center, Vec2 size, const IconStyle& style) noexcept;

    // A line of text, its pen starting at `pen` on the baseline. Outlines
    // and shadows of the whole line first, then the fills, so that an
    // outline never covers the next glyph (C12, decision 15). Returns the
    // line's width.
    f32 text(const Font& font, std::string_view text, Vec2 pen, const TextStyle& style) noexcept;

    // Whatever `draw()` adds, turned by `angle` radians (clockwise on the
    // screen, y down) about `pivot` (C13: the tilted titles). Only the
    // quads' corners turn: shapes and text keep their look. An angle of 0
    // keeps the turn already set; turns do not add up.
    //
    //     batch.rotated(-4.0f * kDegree, center, [&] { batch.text(font, "Pause", pen, title); });
    template <typename Draw>
    void rotated(f32 angle, Vec2 pivot, Draw&& draw) noexcept(noexcept(draw())) {
        const Turn before = turn_;
        if (angle != 0.0f) {
            turn_ = {.angle = angle, .pivot = pivot};
        }
        std::forward<Draw>(draw)();
        turn_ = before;
    }

    // Another batch's quads after these, as they are (turns kept): the
    // screens of a frame each fill their own batch, the renderer draws one
    // (C13: the title over the HUD). Those that do not fit are dropped.
    void append(const Batch& other) noexcept;

    [[nodiscard]] std::span<const Quad> quads() const noexcept {
        return std::span(quads_).first(count_);
    }
    // Quads that did not fit since the last clear().
    [[nodiscard]] u32 dropped() const noexcept { return dropped_; }

private:
    struct Turn {
        f32  angle = 0.0f;
        Vec2 pivot{};
    };

    void push(const Quad& quad) noexcept;

    std::array<Quad, kCapacity> quads_{};
    Turn                        turn_{};
    usize                       count_   = 0;
    u32                         dropped_ = 0;
};

} // namespace g2t::ui
