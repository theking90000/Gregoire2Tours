#include <g2t/ui/batch.hpp>

#include <algorithm>

namespace g2t::ui {

namespace {

// Room around a shape for its anti-aliased edge, in points.
constexpr f32 kEdge = 2.0f;

[[nodiscard]] constexpr f32 kind(QuadKind kind) noexcept {
    return static_cast<f32>(kind);
}

// A quad around a shape centred on `center`, `reach` points from it each
// way: its local coordinates are points from the centre.
[[nodiscard]] constexpr Quad shape_quad(QuadKind shape, Vec2 center, Vec2 half,
                                        Vec2 reach) noexcept {
    return {
        .rect  = {.min = center - reach, .max = center + reach},
        .local = {.min = -reach, .max = reach},
        .half  = half,
        .kind  = kind(shape),
    };
}

} // namespace

BoxStyle faded(BoxStyle style, f32 alpha) noexcept {
    style.top           = faded(style.top, alpha);
    style.bottom        = faded(style.bottom, alpha);
    style.border.color  = faded(style.border.color, alpha);
    style.outline.color = faded(style.outline.color, alpha);
    style.shadow.color  = faded(style.shadow.color, alpha);
    style.sheen *= saturate(alpha);
    return style;
}

TextStyle faded(TextStyle style, f32 alpha) noexcept {
    style.color         = faded(style.color, alpha);
    style.bottom        = faded(style.bottom, alpha);
    style.outline.color = faded(style.outline.color, alpha);
    style.shadow.color  = faded(style.shadow.color, alpha);
    return style;
}

IconStyle faded(IconStyle style, f32 alpha) noexcept {
    style.top           = faded(style.top, alpha);
    style.bottom        = faded(style.bottom, alpha);
    style.outline.color = faded(style.outline.color, alpha);
    return style;
}

StarStyle faded(StarStyle style, f32 alpha) noexcept {
    style.top           = faded(style.top, alpha);
    style.bottom        = faded(style.bottom, alpha);
    style.outline.color = faded(style.outline.color, alpha);
    return style;
}

CoinStyle faded(CoinStyle style, f32 alpha) noexcept {
    style.rim           = faded(style.rim, alpha);
    style.disc          = faded(style.disc, alpha);
    style.groove        = faded(style.groove, alpha);
    style.star          = faded(style.star, alpha);
    style.outline.color = faded(style.outline.color, alpha);
    return style;
}

PieStyle faded(PieStyle style, f32 alpha) noexcept {
    style.top           = faded(style.top, alpha);
    style.bottom        = faded(style.bottom, alpha);
    style.spent         = faded(style.spent, alpha);
    style.border.color  = faded(style.border.color, alpha);
    style.outline.color = faded(style.outline.color, alpha);
    return style;
}

void Batch::clear() noexcept {
    count_   = 0;
    dropped_ = 0;
    turn_    = {};
}

void Batch::push(const Quad& quad) noexcept {
    if (count_ == quads_.size()) {
        ++dropped_;
        return;
    }
    Quad& added = quads_[count_++];
    added       = quad;
    added.angle = turn_.angle;
    added.pivot = turn_.pivot;
}

void Batch::append(const Batch& other) noexcept {
    const usize room = quads_.size() - count_;
    const usize kept = std::min(room, other.count_);
    std::ranges::copy(other.quads().first(kept), std::span(quads_).subspan(count_).begin());
    count_ += kept;
    dropped_ += other.dropped_ + static_cast<u32>(other.count_ - kept);
}

void Batch::box(const Rect& rect, const BoxStyle& style) noexcept {
    const f32  shadow = style.shadow.color.a > 0 ? style.shadow.offset + style.shadow.blur : 0.0f;
    const f32  grow   = std::max(style.outline.width, shadow) + kEdge;
    const Vec2 half   = rect.size() * 0.5f;
    Quad       quad   = shape_quad(QuadKind::Box, rect.center(), half, half + Vec2{grow, grow});
    quad.outline      = style.outline.width;
    quad.params       = {style.radius, style.border.width, style.shadow.offset, style.shadow.blur};
    quad.sheen        = style.sheen;
    quad.colors       = {
        style.top, style.bottom, style.border.color, style.shadow.color, style.outline.color,
    };
    push(quad);
}

void Batch::star(Vec2 center, f32 diameter, const StarStyle& style) noexcept {
    const f32 radius = diameter * 0.5f;
    Quad      quad =
        shape_quad(QuadKind::Star, center, {radius, radius}, {radius + kEdge, radius + kEdge});
    quad.outline = style.outline.width;
    quad.params  = {style.inner, 0.0f, 0.0f, 0.0f};
    quad.colors  = {style.top, style.bottom, style.outline.color, kClear, kClear};
    push(quad);
}

void Batch::coin(Vec2 center, f32 diameter, const CoinStyle& style) noexcept {
    const f32 radius = diameter * 0.5f;
    Quad      quad =
        shape_quad(QuadKind::Coin, center, {radius, radius}, {radius + kEdge, radius + kEdge});
    quad.outline = style.outline.width;
    quad.colors  = {style.rim, style.disc, style.groove, style.star, style.outline.color};
    push(quad);
}

void Batch::pie(Vec2 center, f32 diameter, f32 share, const PieStyle& style) noexcept {
    const f32 radius = diameter * 0.5f;
    const f32 reach  = radius + style.outline.width + kEdge;
    Quad      quad   = shape_quad(QuadKind::Pie, center, {radius, radius}, {reach, reach});
    quad.outline     = style.outline.width;
    quad.params      = {std::clamp(share, 0.0f, 1.0f), style.border.width, 0.0f, 0.0f};
    quad.colors = {style.top, style.bottom, style.spent, style.border.color, style.outline.color};
    push(quad);
}

void Batch::icon(Icon icon, Vec2 center, Vec2 size, const IconStyle& style) noexcept {
    if (icon == Icon::Person) {
        const f32  side = std::min(size.x, size.y);
        const auto part = [&](f32 y, f32 radius, f32 width) {
            const Vec2 at   = center + Vec2{0.0f, y * side};
            const Vec2 half = Vec2{width * 0.5f, radius} * side;
            box({.min = at - half, .max = at + half}, {.top     = style.top,
                                                       .bottom  = style.bottom,
                                                       .radius  = radius * side,
                                                       .outline = style.outline});
        };
        part(-0.25f, 0.23f, 0.46f);
        part(0.27f, 0.19f, 0.86f);
        return;
    }
    const Vec2 half  = size * 0.5f;
    const f32  reach = style.outline.width + kEdge;
    Quad       quad  = shape_quad(QuadKind::Icon, center, half, half + Vec2{reach, reach});
    quad.outline     = style.outline.width;
    quad.params      = {static_cast<f32>(icon), 0.0f, 0.0f, 0.0f};
    quad.colors      = {style.top, style.bottom, style.outline.color, kClear, kClear};
    push(quad);
}

f32 Batch::text(const Font& font, std::string_view text, Vec2 pen,
                const TextStyle& style) noexcept {
    // The outline and the shadow in the atlas's texels, the shader's unit.
    const f32         texels = font.atlas().texels_per_em;
    const TextShadow& shadow = style.shadow;
    // A gradient runs down the capitals: 0 at their top, 1 on the baseline.
    const bool gradient = style.bottom.a > 0;
    const f32  cap      = font.metrics().cap_height;
    const Quad glyph_quad{
        .kind    = kind(QuadKind::Glyph),
        .outline = style.outline.width * texels,
        .params  = Vec4{shadow.offset.x, shadow.offset.y, shadow.softness, 0.0f} * texels,
    };
    const auto pass = [&](const std::array<Rgba, 5>& colors) {
        return layout_line(font, text, style.size, style.digits, [&](const Glyph& glyph, f32 x) {
            if (!glyph.inked) {
                return;
            }
            // Bounds in em, y up from the pen; the screen's y goes down.
            const GlyphBounds& bounds = glyph.bounds;
            const Vec2         origin = pen + Vec2{x, 0.0f};
            Quad               quad   = glyph_quad;
            quad.rect                 = {
                .min = origin + (Vec2{bounds.left, -bounds.top} * style.size),
                .max = origin + (Vec2{bounds.right, -bounds.bottom} * style.size),
            };
            quad.local  = glyph.uv;
            quad.colors = colors;
            if (gradient && cap > 0.0f) {
                quad.half = {(cap - bounds.top) / cap, (cap - bounds.bottom) / cap};
            }
            push(quad);
        });
    };
    const bool behind = style.outline.color.a > 0 || style.shadow.color.a > 0;
    const bool fill   = style.color.a > 0 || gradient;
    f32        width  = 0.0f;
    if (behind) {
        width = pass({kClear, style.outline.color, style.shadow.color, kClear, kClear});
    }
    if (fill) {
        width = pass({style.color, kClear, kClear, gradient ? style.bottom : kClear, kClear});
    }
    return behind || fill ? width : measure(font, text, style.size, style.digits);
}

} // namespace g2t::ui
