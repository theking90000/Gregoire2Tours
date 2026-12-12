// The interface (C12): every quad of the frame's ui::Batch in one instanced
// draw, each quad saying what it is (QuadKind in engine/ui/batch.hpp): a
// glyph of the SDF atlas (fill, outline, shadow), a rounded box (gradient,
// border, sheen, dark outline, shadow), a star or a coin, all shapes
// computed here, without images. The gallery's mock-up draws the same way
// (tools/gallery/ui-batch.js).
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
layout(location = 4) in float sheen;
layout(location = 5) in vec4 color0;
layout(location = 6) in vec4 color1;
layout(location = 7) in vec4 color2;
layout(location = 8) in vec4 color3;
layout(location = 9) in vec4 color4;

out vec2 coord;
out vec4 shape_v;
out vec4 params_v;
out float sheen_v;
out vec4 c0;
out vec4 c1;
out vec4 c2;
out vec4 c3;
out vec4 c4;

void main() {
    vec2 corner = vec2(float(gl_VertexIndex & 1), float((gl_VertexIndex >> 1) & 1));
    vec2 position = mix(rect.xy, rect.zw, corner);
    coord = mix(local.xy, local.zw, corner);
    shape_v = shape;
    params_v = params;
    sheen_v = sheen;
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
in float sheen_v;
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

// The atlas's signed distance at uv, in texels, positive inside. A lookup
// at a given level needs no derivatives: allowed in the branches below
// (WGSL wants derivatives in uniform control flow).
float atlas_distance(vec2 uv) {
    return (textureLod(sampler2D(atlas_texture, atlas_sampler), uv, 0.0).r - 0.5) * atlas.z;
}

// Glyph: outline width, shadow offset (params.xy) and softness (params.z),
// in texels; colours fill, outline, shadow. `aa`: texels per pixel.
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
    if (c0.a > 0.0) {
        color = over(color, c0, clamp(d / aa + 0.5, 0.0, 1.0));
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
    if (sheen_v > 0.0) {
        // The upper half of the face, inside the border, lighter.
        vec2 upper = vec2(size.x - border - 1.0, size.y * 0.5 - border * 0.5);
        float lit = inside(round_box(coord + vec2(0.0, size.y * 0.5), upper, max(r - border - 1.0, 1.0)), aa);
        body.rgb = mix(body.rgb, vec3(1.0), sheen_v * lit);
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
        } else {
            frag_color = coin(aa);
        }
    }
}
@end

@program ui ui_vs ui_fs
