// The interface (C12): every quad of the frame's ui::Batch in one instanced
// draw, each quad saying what it is (QuadKind in engine/ui/batch.hpp): a
// glyph of the SDF atlas (fill — flat or a vertical gradient, C13 —,
// outline, shadow), a rounded box (gradient, border, sheen, dark outline,
// shadow), a star, a coin, an icon (C13: ui::Icon) or a pie (C25), all shapes computed
// here, without images. Any quad can be turned about a point (C13): only
// its corners turn, its local coordinates do not. The gallery's mock-up
// draws the same way (tools/gallery/ui-batch.js).
//
// Positions are in points, y down from the screen's top left. Colours are
// sRGB, as the screen shows them, blended as they are (C12, decision 12;
// like the debug lines, lines.glsl): no encode_output. The output is
// premultiplied (blend: one, one minus source alpha).

@ctype vec4 g2t::Vec4

@vs ui_vs
layout(binding = 0) uniform ui_screen {
    vec4 screen; // xy: its size in points
};

// One quad (an instance): its four corners come from the vertex index, as
// a triangle strip.
layout(location = 0) in vec4 rect;   // x0 y0 x1 y1, points
layout(location = 1) in vec4 local;  // the shape's coordinates at (x0, y0) and (x1, y1)
layout(location = 2) in vec4 shape;  // half size (xy), kind (z), outline width (w)
layout(location = 3) in vec4 params; // by kind
layout(location = 4) in vec4 extra;  // sheen (x), turn: angle (y, radians) about (zw)
layout(location = 5) in vec4 color0;
layout(location = 6) in vec4 color1;
layout(location = 7) in vec4 color2;
layout(location = 8) in vec4 color3;
layout(location = 9) in vec4 color4;

out vec2 coord;
out vec4 shape_v;
out vec4 params_v;
out vec2 extra_v; // sheen (x), a glyph's gradient position (y)
out vec4 c0;
out vec4 c1;
out vec4 c2;
out vec4 c3;
out vec4 c4;

void main() {
    vec2 corner = vec2(float(gl_VertexIndex & 1), float((gl_VertexIndex >> 1) & 1));
    vec2 position = mix(rect.xy, rect.zw, corner);
    // Turned about the pivot, clockwise on the screen (y down); an angle
    // of 0 leaves the corner where it is.
    vec2 arm = position - extra.zw;
    float c = cos(extra.y);
    float s = sin(extra.y);
    position = extra.zw + vec2(arm.x * c - arm.y * s, arm.x * s + arm.y * c);
    coord = mix(local.xy, local.zw, corner);
    shape_v = shape;
    params_v = params;
    extra_v = vec2(extra.x, mix(shape.x, shape.y, corner.y));
    c0 = color0;
    c1 = color1;
    c2 = color2;
    c3 = color3;
    c4 = color4;
    gl_Position = vec4(position.x / screen.x * 2.0 - 1.0, 1.0 - position.y / screen.y * 2.0, 0.0, 1.0);
}
@end

@fs ui_fs
layout(binding = 1) uniform ui_atlas {
    vec4 atlas; // xy: its size in texels; z: its distance range in texels
};
layout(binding = 0) uniform texture2D atlas_texture;
layout(binding = 0) uniform sampler atlas_sampler;

in vec2 coord;
in vec4 shape_v;
in vec4 params_v;
in vec2 extra_v;
in vec4 c0;
in vec4 c1;
in vec4 c2;
in vec4 c3;
in vec4 c4;

out vec4 frag_color;

// A straight-alpha layer, `coverage` of it, over a premultiplied colour.
vec4 over(vec4 below, vec4 layer, float coverage) {
    float alpha = layer.a * coverage;
    return vec4(layer.rgb * alpha + below.rgb * (1.0 - alpha), alpha + below.a * (1.0 - alpha));
}

// How much of a pixel the shape whose signed distance is d (negative
// inside) covers, its edge `aa` wide.
float inside(float d, float aa) {
    return clamp(0.5 - d / aa, 0.0, 1.0);
}

float round_box(vec2 p, vec2 size, float r) {
    vec2 q = abs(p) - size + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

// A five-pointed star pointing up (y up), outer radius r, k the depth of
// its hollows (Inigo Quilez's sdStar5: 0.5 a classic star).
float star(vec2 p, float r, float k) {
    const vec2 k1 = vec2(0.809016994375, -0.587785252292);
    const vec2 k2 = vec2(-0.809016994375, -0.587785252292);
    p.x = abs(p.x);
    p -= 2.0 * max(dot(k1, p), 0.0) * k1;
    p -= 2.0 * max(dot(k2, p), 0.0) * k2;
    p.x = abs(p.x);
    p.y -= r;
    vec2 ba = k * vec2(-k1.y, k1.x) - vec2(0.0, 1.0);
    float h = clamp(dot(p, ba) / dot(ba, ba), 0.0, r);
    return length(p - ba * h) * sign(p.y * ba.x - p.x * ba.y);
}

// An equilateral triangle pointing up (y up), r its half side (Inigo
// Quilez's sdEquilateralTriangle).
float equilateral(vec2 p, float r) {
    const float k = 1.7320508;
    p.x = abs(p.x) - r;
    p.y = p.y + r / k;
    if (p.x + k * p.y > 0.0) {
        p = vec2(p.x - k * p.y, -k * p.x - p.y) / 2.0;
    }
    p.x -= clamp(p.x, -2.0 * r, 0.0);
    return -length(p) * sign(p.y);
}

// An icon (ui::Icon, the mock-up's ICONS), q in [-1, 1] across its height,
// y up; the ribbon takes its own proportions (`size`: its half size in
// points). Signed distance in units of the half height.
float icon_distance(int id, vec2 q, vec2 size) {
    if (id == 0) { // gear: eight teeth, a hole
        float a = atan(q.y, q.x);
        float r = 0.74 + 0.2 * smoothstep(-0.25, 0.25, cos(8.0 * a));
        return max((length(q) - r) * 0.8, -(length(q) - 0.3));
    }
    if (id == 1) { // trophy: a bowl, two handles, a stem, a base
        float d = max(length(q - vec2(0.0, 0.42)) - 0.58, q.y - 0.8);
        d = min(d, abs(length(vec2(abs(q.x) - 0.55, q.y - 0.42)) - 0.2) - 0.08);
        d = min(d, round_box(q - vec2(0.0, -0.3), vec2(0.1, 0.3), 0.0));
        return min(d, round_box(q - vec2(0.0, -0.74), vec2(0.42, 0.14), 0.06));
    }
    if (id == 2) { // plus
        return min(round_box(q, vec2(0.62, 0.19), 0.06), round_box(q, vec2(0.19, 0.62), 0.06));
    }
    if (id == 3) { // flag on its pole
        return min(round_box(q - vec2(-0.52, 0.0), vec2(0.08, 0.86), 0.04),
                   round_box(q - vec2(0.08, 0.4), vec2(0.56, 0.34), 0.06));
    }
    if (id == 4) { // plane seen from above, nose up: fuselage, swept wings, tail
        float d = round_box(q, vec2(0.13, 0.9), 0.13);
        d = min(d, equilateral(vec2(q.x, (q.y + 0.05) * 2.4), 0.9) / 2.4 - 0.02);
        return min(d, equilateral(vec2(q.x, (q.y + 0.66) * 2.6), 0.4) / 2.6 - 0.02);
    }
    if (id == 5) { // list: three lines and their dots
        float d = 1e9;
        for (int i = 0; i < 3; i++) {
            float y = 0.55 - 0.55 * float(i);
            d = min(d, round_box(q - vec2(0.2, y), vec2(0.5, 0.11), 0.11));
            d = min(d, length(q - vec2(-0.6, y)) - 0.14);
        }
        return d;
    }
    if (id == 6) { // play, pointing right
        return equilateral(vec2(q.y, q.x - 0.12), 0.62) - 0.06;
    }
    if (id == 7) { // replay: a ring open at the top right, its arrow at the ring's top end
        float ring = abs(length(q) - 0.56) - 0.15;
        ring = max(ring, min(q.x, q.y + 0.1)); // open where x > 0 and y > -0.1
        return min(ring, equilateral(vec2(q.y - 0.56, q.x - 0.12), 0.32) - 0.02);
    }
    if (id == 8) { // home: roof, walls, a door
        float d = min(equilateral(q - vec2(0.0, 0.32), 0.78) - 0.04,
                      round_box(q - vec2(0.0, -0.32), vec2(0.5, 0.42), 0.0));
        return max(d, -round_box(q - vec2(0.0, -0.5), vec2(0.15, 0.26), 0.05));
    }
    if (id == 9) { // back: an arrow to the left
        return min(round_box(q - vec2(0.2, 0.0), vec2(0.52, 0.15), 0.06),
                   equilateral(vec2(q.y, -(q.x + 0.3)), 0.5) - 0.04);
    }
    if (id == 11) { // magnet: a thick U open upwards, its poles cut off by a gap
        float arc = max(abs(length(q - vec2(0.0, 0.05)) - 0.5) - 0.19, q.y - 0.05);
        float legs = round_box(vec2(abs(q.x) - 0.5, q.y - 0.42), vec2(0.19, 0.37), 0.04);
        float d = min(arc, legs);
        return max(d, 0.07 - abs(q.y - 0.43)); // the gap above which the poles stand
    }
    if (id == 12) { // flame: a teardrop pointing up, a smaller one cut out of its foot
        float outer = max(length(q - vec2(0.55, -0.2)) - 0.95, length(q - vec2(-0.55, -0.2)) - 0.95);
        outer = min(outer, length(q - vec2(0.0, -0.4)) - 0.48);
        float inner = max(length(q - vec2(0.42, -0.42)) - 0.62, length(q - vec2(-0.42, -0.42)) - 0.62);
        inner = min(inner, length(q - vec2(0.0, -0.56)) - 0.2);
        return max(outer, -inner);
    }
    if (id == 13) { // upgrade: an arrow rising above a bar
        float head = equilateral(q - vec2(0.0, 0.30), 0.55) - 0.045;
        float stem = round_box(q + vec2(0.0, 0.19), vec2(0.19, 0.28), 0.04);
        float bar = round_box(q + vec2(0.0, 0.76), vec2(0.46, 0.10), 0.06);
        return min(head, min(stem, bar));
    }
    // ribbon: a band whose ends are cut in a V
    vec2 p = q * size.y;
    float notch = size.y * 0.7;
    float cut = notch * (1.0 - abs(p.y) / size.y) - (size.x - abs(p.x));
    return max(round_box(p, size, 0.0), cut * 0.7) / size.y;
}

// The atlas's signed distance at uv, in texels, positive inside. A lookup
// at a given level needs no derivatives: allowed in the branches below
// (WGSL wants derivatives in uniform control flow).
float atlas_distance(vec2 uv) {
    return (textureLod(sampler2D(atlas_texture, atlas_sampler), uv, 0.0).r - 0.5) * atlas.z;
}

// Glyph: outline width, shadow offset (params.xy) and softness (params.z),
// in texels; colours fill, outline, shadow, and the fill at the bottom of
// the capitals (c3, a vertical gradient when not clear: extra_v.y runs from
// 0 at their top to 1 on the baseline). `aa`: texels per pixel.
vec4 glyph(float aa) {
    vec4 color = vec4(0.0);
    float outline = shape_v.w;
    if (c2.a > 0.0) {
        float s = atlas_distance(coord - params_v.xy / atlas.xy) + outline;
        float soft = params_v.z + aa * 0.5;
        color = over(color, c2, smoothstep(-soft, soft, s));
    }
    float d = atlas_distance(coord);
    if (c1.a > 0.0) {
        color = over(color, c1, clamp((d + outline) / aa + 0.5, 0.0, 1.0));
    }
    vec4 fill = c3.a > 0.0 ? mix(c0, c3, clamp(extra_v.y, 0.0, 1.0)) : c0;
    if (fill.a > 0.0) {
        color = over(color, fill, clamp(d / aa + 0.5, 0.0, 1.0));
    }
    return color;
}

// Box: radius, border width, shadow offset, shadow blur (params), dark
// outline width (shape.w), sheen; colours top, bottom, border, shadow,
// outline. `aa`: points per pixel.
vec4 box(float aa) {
    vec4 color = vec4(0.0);
    vec2 size = shape_v.xy;
    float r = min(params_v.x, min(size.x, size.y));
    float border = params_v.y;
    if (c3.a > 0.0) {
        float s = round_box(coord - vec2(0.0, params_v.z), size, r);
        color = over(color, c3, 1.0 - smoothstep(-params_v.w, params_v.w, s));
    }
    float d = round_box(coord, size, r);
    if (c4.a > 0.0) {
        color = over(color, c4, inside(d - shape_v.w, aa));
    }
    vec4 body = mix(c0, c1, clamp(coord.y / (2.0 * size.y) + 0.5, 0.0, 1.0));
    if (extra_v.x > 0.0) {
        // The upper half of the face, inside the border, lighter.
        vec2 upper = vec2(size.x - border - 1.0, size.y * 0.5 - border * 0.5);
        float lit = inside(round_box(coord + vec2(0.0, size.y * 0.5), upper, max(r - border - 1.0, 1.0)), aa);
        body.rgb = mix(body.rgb, vec3(1.0), extra_v.x * lit);
    }
    vec4 face = border > 0.0 ? mix(c2, body, inside(d + border, aa)) : body;
    return over(color, face, inside(d, aa));
}

// Star: inner ratio (params.x), outline width (shape.w); colours top,
// bottom, outline.
vec4 star_shape(float aa) {
    float radius = shape_v.x;
    float outline = shape_v.w;
    float rounding = radius * 0.08;
    float d = star(vec2(coord.x, -coord.y), radius - outline - rounding, params_v.x) - rounding;
    vec4 color = over(vec4(0.0), c2, inside(d - outline, aa));
    vec4 face = mix(c0, c1, clamp(coord.y / (2.0 * radius) + 0.5, 0.0, 1.0));
    // One side of each branch a little darker: the star in relief, like the coin's.
    face.rgb *= 1.0 - 0.12 * step(0.0, coord.x * 0.3 + coord.y);
    return over(color, face, inside(d, aa));
}

// Coin: outline width (shape.w); colours rim, disc, groove, star, outline.
vec4 coin(float aa) {
    float radius = shape_v.x;
    float l = length(coord);
    vec4 color = over(vec4(0.0), c4, inside(l - radius, aa));
    color = over(color, c0, inside(l - (radius - shape_v.w), aa));
    color = over(color, c2, inside(l - radius * 0.7, aa));
    color = over(color, c1, inside(l - radius * 0.62, aa));
    float s = star(vec2(coord.x, -coord.y + radius * 0.03), radius * 0.46, 0.45);
    vec4 emblem = vec4(c3.rgb * (1.0 - 0.1 * step(0.0, coord.x * 0.3 + coord.y)), c3.a);
    return over(color, emblem, inside(s, aa));
}

// Icon: the ui::Icon (params.x), outline width (shape.w); colours top,
// bottom, outline. Distances in points.
vec4 icon_shape(float aa) {
    vec2 size = shape_v.xy;
    float d = icon_distance(int(params_v.x + 0.5), vec2(coord.x, -coord.y) / size.y, size) * size.y;
    vec4 color = vec4(0.0);
    if (c2.a > 0.0) {
        color = over(color, c2, inside(d - shape_v.w, aa));
    }
    vec4 face = mix(c0, c1, clamp(coord.y / (2.0 * size.y) + 0.5, 0.0, 1.0));
    return over(color, face, inside(d, aa));
}

// Pie: the share left (params.x), border width (params.y), outline width
// (shape.w, around the disc); colours top, bottom (the part left), spent,
// border, outline. The part spent grows clockwise from noon (y down).
vec4 pie(float aa) {
    float radius = shape_v.x;
    float l = length(coord);
    float share = params_v.x;
    vec4 color = over(vec4(0.0), c4, inside(l - radius - shape_v.w, aa));
    float disc = inside(l - radius, aa);
    color = over(color, c2, disc);
    // Clockwise from noon, 0 to 1 around; the part left is [1 - share, 1).
    float turn = fract(atan(coord.x, -coord.y) / 6.28318531 + 1.0);
    float from = (1.0 - share - turn) * 6.28318531 * l; // < 0 past the part spent
    float noon = coord.y < 0.0 ? coord.x : -l;          // < 0 left of noon, above
    float sector = share > 0.999 ? -l : max(from, noon);
    vec4 face = mix(c0, c1, clamp(coord.y / (2.0 * radius) + 0.5, 0.0, 1.0));
    color = over(color, face, inside(max(l - radius, sector), aa) * step(0.001, share));
    float border = params_v.y;
    if (border > 0.0) {
        color = over(color, c3, disc * (1.0 - inside(l - radius + border, aa)));
    }
    return color;
}

void main() {
    // Before branching on the kind: derivatives need uniform control flow.
    vec2 pixel = fwidth(coord);
    float kind = shape_v.z;
    if (kind < 0.5) {
        frag_color = glyph(max(length(pixel * atlas.xy) * 0.7071, 1e-3));
    } else {
        float aa = max(length(pixel) * 0.7071, 1e-3);
        if (kind < 1.5) {
            frag_color = box(aa);
        } else if (kind < 2.5) {
            frag_color = star_shape(aa);
        } else if (kind < 3.5) {
            frag_color = coin(aa);
        } else if (kind < 4.5) {
            frag_color = icon_shape(aa);
        } else {
            frag_color = pie(aa);
        }
    }
}
@end

@program ui ui_vs ui_fs
