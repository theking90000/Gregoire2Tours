// The world's shaders (C01): flat-shaded, vertex-coloured meshes lit by the
// sun and the sky, fogged into the sky towards the horizon; and the sky
// itself, a gradient behind everything.
//
// Conventions (docs/chantiers/C01-conception.md):
// - every colour is linear RGB; the only conversion to sRGB is the last line
//   of each fragment shader (the swapchain is never sRGB, on any backend);
// - positions are relative to the camera, which sits at the origin;
// - the fragment shaders may run in half precision (mediump on phones, f16:
//   at most 65504), so the distances they see are scaled by 1 / fog end and
//   stay around 1.

@ctype mat4 g2t::Mat4
@ctype vec4 g2t::Vec4

// ---------------------------------------------------------------- shared

@block lighting
// The light of the scene, one block for every shader that shades or shows
// the sky (gfx::Lighting, gfx::Sky, gfx::Fog on the CPU side).
layout(binding = 1) uniform lighting {
    vec4 sun_direction;  // xyz: unit vector towards the sun
    vec4 sun_color;      // rgb: the sun's light (colour × intensity)
    vec4 sky_ambient;    // rgb: light from the sky, on faces looking up
    vec4 ground_ambient; // rgb: light bounced off the ground, on faces looking down
    vec4 horizon_color;  // rgb: the sky at the horizon, and the fog
    vec4 zenith_color;   // rgb: the sky straight up; w: gradient exponent
    vec4 fog;            // x: where the fog starts, as a fraction of where it is total;
                         // y: the height fog's top (camera-relative, in fog lengths),
                         // z: 1 / its depth (in fog lengths), w: its amount at the bottom
    vec4 grading;        // x: exposure, y: where the tone curve's shoulder starts (1: none),
                         // z: the rim light's share on the scenery (C16 T5)
    vec4 mist;           // rgb: the height fog's colour, the sea of mist (C16 T3);
                         // w: the sea's level (camera-relative, in fog lengths, < 0)
    vec4 sun_disc;       // rgb: the sun's disc in the sky; w: cos of its radius (> 1: none)
    vec4 sun_halo;       // rgb: the glow around it; w: its sharpness (an exponent)
    vec4 shadow;         // x: how much of the sun a shadow takes (0: no shadow), y: depth
                         // bias, z: one texel of the shadow map, w: 1 with a shadow map
    vec4 blob;           // the fallback shadow (C16 T4, without a map): a sphere around the
                         // plane, xyz: its centre (camera-relative, in fog lengths), w: radius
    vec4 contact;        // xyz: point on the hangar floor, w: radius in fog lengths
    vec4 rim;            // rgb: the rim light (C16 T5), w: its sharpness (an exponent)
};

// The gradient of the sky above the horizon: horizon colour at the
// horizon, towards the zenith colour as the direction rises. The exponent
// is applied from a little below the horizon: its slope stays finite there,
// no line along the horizon even with a low exponent.
vec3 sky_gradient(float up) {
    const float lift = 0.03;
    float g = zenith_color.w;
    float base = pow(lift, g);
    float height = (pow(clamp(up, 0.0, 1.0) + lift, g) - base) / (pow(1.0 + lift, g) - base);
    return mix(horizon_color.rgb, zenith_color.rgb, clamp(height, 0.0, 1.0));
}

// What lies behind everything in a direction (C16 T3): the sky above the
// horizon; below it, the sea of mist the towers rise from, the mist's
// colour near, the horizon's far away (a ray reaching the sea at the fog's
// end); and the sun's glow over both. The fog fades every object into this:
// no seam between the world and its background.
vec3 sky_color(vec3 direction) {
    vec3 color;
    if (direction.y >= 0.0) {
        color = sky_gradient(direction.y);
    } else {
        float reach = mist.w / min(direction.y, -1e-4); // the sea's distance, in fog lengths
        color = mix(mist.rgb, horizon_color.rgb, smoothstep(0.0, 1.0, reach));
    }
    float facing = max(dot(direction, sun_direction.xyz), 0.0);
    return color + sun_halo.rgb * pow(facing, sun_halo.w);
}

// Light reaching a face with the unit normal `n`, times its colour;
// `visibility` of the sun (C16 T4: 0 in a shadow, 1 in the sun).
vec3 shade(vec3 albedo, vec3 n, float visibility) {
    // Ambient: a hemisphere, the sky above and the ground below, blended
    // by how much the face looks up. Gives the faces their volume even
    // in the shade.
    vec3 ambient = mix(ground_ambient.rgb, sky_ambient.rgb, n.y * 0.5 + 0.5);
    // Sun: Lambert, full on faces facing it, nothing on faces turned away.
    vec3 sun = sun_color.rgb * max(dot(n, sun_direction.xyz), 0.0) * visibility;
    return albedo * (ambient + sun);
}

// The tone curve (C16 T5): straight up to the shoulder, then bending
// smoothly towards white instead of clipping (1: a plain clip).
vec3 tone(vec3 c) {
    float s = grading.y;
    if (s >= 1.0) {
        return clamp(c, 0.0, 1.0);
    }
    vec3 over = max(c - s, 0.0);
    vec3 bent = s + (1.0 - s) * (1.0 - exp(-over / (1.0 - s)));
    return clamp(mix(c, bent, step(vec3(s), c)), 0.0, 1.0);
}

// Exposure and the tone curve, then the exact sRGB encoding (IEC
// 61966-2-1): the one and only conversion from linear light to screen
// values. Then half a step of noise (interleaved gradient noise, per
// pixel): the 8-bit screen would show the sky's soft gradients as bands.
vec3 encode_output(vec3 linear, vec2 pixel) {
    vec3 c = tone(max(linear * grading.x, 0.0));
    vec3 low = c * 12.92;
    vec3 high = 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055;
    vec3 encoded = mix(low, high, step(vec3(0.0031308), c));
    float noise = fract(52.9829189 * fract(dot(pixel, vec2(0.06711056, 0.00583715))));
    return encoded + (noise - 0.5) / 255.0;
}
@end

// ---------------------------------------------------------------- lit meshes

@vs lit_vs
layout(binding = 0) uniform frame {
    mat4 view_projection; // camera at the origin
    mat4 shadow_matrix;   // camera-relative position → shadow map (u, v, depth), C16 T4
    vec4 fog_scale;       // x: 1 / where the fog is total; the world's curvature (C16 T5,
                          // T7, gfx::bent() on the CPU): y metres down per square
                          // metre past z metres ahead
};

layout(location = 0) in vec3 position; // per vertex, model space
layout(location = 1) in vec3 normal;
layout(location = 2) in vec4 color0; // linear
layout(location = 3) in vec4 row0;   // per instance: the model matrix's rows,
layout(location = 4) in vec4 row1;   // rotation × scale in xyz, translation
layout(location = 5) in vec4 row2;   // (camera-relative) in w

out vec3 relative; // camera-relative position, in fog lengths
out vec3 face_normal;
out vec3 vertex_color;
out vec3 shadow_coord; // where the shadow map sees it: u, v, depth

void main() {
    vec4 p = vec4(position, 1.0);
    vec3 world = vec3(dot(row0, p), dot(row1, p), dot(row2, p));
    shadow_coord = (shadow_matrix * vec4(world, 1.0)).xyz;
    // The world bends down ahead (C16 T5, T7, decision 4), straight up to
    // its start: the view only, the shadows are cast and looked up on the
    // straight world.
    float past = max(world.z - fog_scale.z, 0.0);
    world.y -= fog_scale.y * past * past;
    gl_Position = view_projection * vec4(world, 1.0);
    relative = world * fog_scale.x;
    // Uniform scale only: the rotated normal just needs renormalizing,
    // done per fragment.
    face_normal = vec3(dot(row0.xyz, normal), dot(row1.xyz, normal), dot(row2.xyz, normal));
    vertex_color = color0.rgb;
}
@end

@fs lit_fs
@include_block lighting

// The sun's depth, seen from the sun (C16 T4): a depth texture compared in
// the sampler (bilinear: four texels per lookup on every backend).
layout(binding = 0) uniform texture2D shadow_map;
layout(binding = 0) uniform sampler shadow_sampler;
@image_sample_type shadow_map depth
@sampler_type shadow_sampler comparison

in vec3 relative;
in vec3 face_normal;
in vec3 vertex_color;
in vec3 shadow_coord;
out vec4 frag_color;

// Per batch (C16 T5): x, how much of the rim light this mesh takes (1: the
// plane and the obstacles, which must stand out; the ambiance's share for
// the scenery); y, how much the fogs spare it (C16 T6: the obstacles read
// first, 0 for the scenery); z, the share of its colour it gives off, unlit
// (C11 T5: the coins' gold stays bright under a low sun); w: surface band.
layout(binding = 2) uniform batch {
    vec4 emphasis;
    vec4 surface_band;   // xyz: centre in fog lengths, w: inverse reach
    vec4 surface_color;  // rgb: diffuse colour at the joint, w: signed fringe strength
    vec4 surface_axis;   // xy: shore normal in the moving frame (x,z)
};

// How much of the sun reaches this fragment: the shadow map, four lookups
// half a texel around it; outside the map, the sun.
float sun_visibility() {
    float visibility = 1.0;
    if (shadow.w > 0.5) {
        vec3 c = shadow_coord;
        if (c.x > 0.0 && c.x < 1.0 && c.y > 0.0 && c.y < 1.0 && c.z < 1.0) {
            // Faces turned from the sun are already dark: no lookup acne.
            float depth = c.z - shadow.y;
            float t = 0.5 * shadow.z;
            float lit = texture(sampler2DShadow(shadow_map, shadow_sampler), vec3(c.xy + vec2(-t, -t), depth))
                      + texture(sampler2DShadow(shadow_map, shadow_sampler), vec3(c.xy + vec2(t, -t), depth))
                      + texture(sampler2DShadow(shadow_map, shadow_sampler), vec3(c.xy + vec2(-t, t), depth))
                      + texture(sampler2DShadow(shadow_map, shadow_sampler), vec3(c.xy + vec2(t, t), depth));
            // Fading out towards the map's edges: no shadow pops in as the
            // box moves ahead.
            float edge = min(min(c.x, 1.0 - c.x), min(c.y, 1.0 - c.y));
            visibility = mix(1.0, lit * 0.25, smoothstep(0.0, 0.08, edge));
        }
    } else if (blob.w > 0.0) {
        // The fallback: the sun's ray from this fragment passes near the
        // plane's centre, above it: a soft round shadow.
        vec3 to_plane = blob.xyz - relative;
        float along = dot(to_plane, sun_direction.xyz);
        float miss = length(to_plane - along * sun_direction.xyz);
        visibility = along > 0.0 ? smoothstep(0.5 * blob.w, blob.w, miss) : 1.0;
    }
    return mix(1.0, visibility, shadow.x);
}

void tint_surface(inout vec3 albedo, inout vec3 n) {
    // Stagger the edge across the terrain. The two sides meet in the
    // same colour even on slightly uneven or quantized tiles.
    vec3 p = (relative - surface_band.xyz) * surface_band.w;
    p.xz = vec2(dot(p.xz, vec2(surface_axis.y, -surface_axis.x)), dot(p.xz, surface_axis.xy));
    float ripple = abs(fract(1.7 * p.x) - 0.5) + 0.4 * abs(fract(4.3 * p.x) - 0.5);
    float d = abs(p.z) * (1.0 + 0.6 * ripple);
    float low = 1.0 - smoothstep(0.003, 0.014, p.y);
    // Keep painted lines and the posts of fences built into a tile.
    float paint = smoothstep(0.50, 0.83, min(min(albedo.r, albedo.g), albedo.b));
    low *= 1.0 - max(paint, smoothstep(0.0, 0.004, p.y) * (1.0 - abs(n.y)));
    float offset = p.z * sign(surface_color.w) - 0.08 - 0.25 * ripple;
    float crest = 1.0 - smoothstep(0.0, 0.035, abs(offset));
    vec3 tint = mix(surface_color.rgb, vec3(1.0), abs(surface_color.w) * crest);
    albedo = mix(albedo, tint, low * (1.0 - smoothstep(0.0, 1.0, d)));
    // The small vertical lip between the tiles should catch the same
    // sun as the ground, not draw a dark line through the shallows.
    n = mix(n, vec3(0.0, 1.0, 0.0), low * (1.0 - smoothstep(0.0, 0.02, d)));
}

void main() {
    vec3 n = normalize(face_normal);
    vec3 albedo = vertex_color;
    if (emphasis.w > 0.0) {
        tint_surface(albedo, n);
    }
    vec3 color = shade(albedo, n, sun_visibility());
    // The hangar roof already blocks the sun. Fade the ambient light
    // near the contact point, only on the floor beneath the character.
    if (contact.w > 0.0 && n.y > 0.9) {
        vec3 delta = (relative - contact.xyz) / contact.w;
        float floor_mask = 1.0 - smoothstep(0.015, 0.06, abs(delta.y));
        float falloff = 1.0 - smoothstep(0.08, 1.0, length(delta.xz));
        color *= 1.0 - 0.48 * floor_mask * falloff;
    }
    // Rim light (C16 T5): faces seen edge-on glow, detaching the shape from
    // what is behind it.
    vec3 towards_eye = normalize(-relative);
    float edge_on = 1.0 - max(dot(n, towards_eye), 0.0);
    color += rim.rgb * (pow(edge_on, rim.w) * emphasis.x);
    color += albedo * emphasis.z;
    // Height fog (C07): the mist's colour, thicker downwards from its top,
    // hiding the foot of the towers in the sea of mist.
    float below = clamp((fog.y - relative.y) * fog.z, 0.0, 1.0);
    color = mix(color, mist.rgb, fog.w * (1.0 - emphasis.y) * smoothstep(0.0, 1.0, below));
    // Fog: the colour of the sky behind the fragment, reached at the fog's
    // end (where the far plane is: nothing pops in or out of view).
    float fog_distance = length(relative);
    vec3 direction = relative / max(fog_distance, 1e-4);
    // Spared meshes fade later but still fully at the end: none pops in.
    float fade = smoothstep(fog.x, 1.0, fog_distance);
    fade = pow(fade, 1.0 / (1.0 - emphasis.y));
    color = mix(color, sky_color(direction), fade);
    frag_color = vec4(encode_output(color, gl_FragCoord.xy), 1.0);
}
@end

@program lit lit_vs lit_fs

// ---------------------------------------------------------------- shadow map

@vs shadow_vs
// The meshes seen from the sun (C16 T4): depth only.
layout(binding = 0) uniform shadow_frame {
    mat4 light_view_projection; // camera-relative position → the sun's clip space
};

layout(location = 0) in vec3 position; // per vertex, model space
layout(location = 1) in vec4 row0;     // per instance, as in lit_vs
layout(location = 2) in vec4 row1;
layout(location = 3) in vec4 row2;

void main() {
    vec4 p = vec4(position, 1.0);
    vec3 world = vec3(dot(row0, p), dot(row1, p), dot(row2, p));
    gl_Position = light_view_projection * vec4(world, 1.0);
}
@end

@fs shadow_fs
void main() {
}
@end

@program shadow shadow_vs shadow_fs

// ---------------------------------------------------------------- sky

@vs sky_vs
// The camera's view rays: the view direction of a screen point p (in
// normalized device coordinates) is forward + (p - shift).x × right +
// (p - shift).y × up.
layout(binding = 0) uniform sky_frame {
    vec4 right;   // xyz: camera right × tan(horizontal half field of view)
    vec4 up;      // xyz: camera up × tan(vertical half field of view)
    vec4 forward; // xyz: unit view direction
    vec4 shift;   // xy: lens shift
};

out vec3 direction;

void main() {
    // One triangle covering the screen: (-1, -1), (3, -1), (-1, 3).
    vec2 p = vec2(float((gl_VertexIndex << 1) & 2), float(gl_VertexIndex & 2)) * 2.0 - 1.0;
    // On the far plane (depth 1 in every clip convention): drawn after
    // the meshes, only where nothing else is.
    gl_Position = vec4(p, 1.0, 1.0);
    vec2 lens = p - shift.xy;
    direction = forward.xyz + lens.x * right.xyz + lens.y * up.xyz;
}
@end

@fs sky_fs
@include_block lighting

in vec3 direction;
out vec4 frag_color;

void main() {
    vec3 d = normalize(direction);
    vec3 color = sky_color(d);
    // The sun's disc, its edge smoothed over about a pixel.
    float facing = dot(d, sun_direction.xyz);
    float edge = max(fwidth(facing), 1e-5);
    color = mix(color, sun_disc.rgb, smoothstep(sun_disc.w - edge, sun_disc.w + edge, facing));
    frag_color = vec4(encode_output(color, gl_FragCoord.xy), 1.0);
}
@end

@program sky sky_vs sky_fs

// ---------------------------------------------------------------- bubble

@vs bubble_vs
// An energy bubble (C25: the shield): a sphere drawn as one quad facing the
// camera, its look computed per fragment from the sphere it stands for. Two
// triangles from gl_VertexIndex, no buffer.
layout(binding = 0) uniform bubble_frame {
    mat4 bubble_view_projection; // camera at the origin
    vec4 centre;                 // xyz: camera-relative; w: radius (m)
    vec4 right;                  // xyz: the camera's right, unit
    vec4 up;                     // xyz: the camera's up, unit
    vec4 rim_color;              // rgb: the edge's glow (linear); w: its opacity
    vec4 look;                   // x: time (s), y: edge sharpness, z: ripple, w: the centre's
                                 // glow (a share of the edge's)
};

out vec2 local;  // -1..1 across the quad; the sphere's outline at length 1
out vec4 tint;   // rim_color, for the fragments
out vec4 shape;  // look, for the fragments
out vec3 phases; // the ripples' and the shimmer's, in [0, 2 pi)

void main() {
    tint = rim_color;
    shape = look;
    // The time's phases here, in full precision: a fragment shader in half
    // precision (mediump on phones) holds a time of minutes to a quarter of
    // a second or worse, and its ripples would stutter.
    phases = mod(look.x * vec3(5.0, 2.3, 1.7), 6.28318531);
    // (0,0) (1,0) (0,1), (0,1) (1,0) (1,1)
    int i = gl_VertexIndex;
    vec2 corner = vec2(float(i == 1 || i == 4 || i == 5), float(i == 2 || i == 3 || i == 5));
    // A little larger than the sphere: its antialiased edge fits.
    local = (corner * 2.0 - 1.0) * 1.04;
    float r = centre.w;
    // Pulled towards the camera by its radius: the whole bubble shows over
    // what it surrounds (the plane), never cut by it; sized there to the
    // sphere's outline as the camera sees it.
    float away = length(centre.xyz);
    vec3 towards = -centre.xyz / away;
    float near = away - r;
    float half_size = near * r / sqrt(max(away * away - r * r, 1e-4));
    vec3 at = centre.xyz + towards * r + (right.xyz * local.x + up.xyz * local.y) * half_size;
    gl_Position = bubble_view_projection * vec4(at, 1.0);
}
@end

@fs bubble_fs
@include_block lighting

in vec2 local;
in vec4 tint;
in vec4 shape;
in vec3 phases;
out vec4 frag_color;

void main() {
    float d = length(local);
    // Derivatives first, while the flow is uniform (WGSL).
    float pixel = max(fwidth(d), 1e-4);
    float inside = 1.0 - smoothstep(1.0 - pixel, 1.0 + pixel, d);
    // The sphere's normal towards the camera at this point: 1 at the
    // centre, 0 on the outline. Fresnel: the edge glows, the centre stays
    // clear (the plane shows through).
    float facing = sqrt(max(1.0 - d * d, 0.0));
    float edge = pow(1.0 - facing, shape.y);
    // It lives: ripples run out from the centre, a shimmer runs around.
    float angle = atan(local.y, local.x);
    float ripple = 0.5 + 0.5 * sin(d * 18.0 - phases.x);
    float shimmer = 0.5 + 0.5 * sin(angle * 5.0 + phases.y) * sin(angle * 3.0 - phases.z);
    float glow = edge * (1.0 + shape.z * (ripple - 0.5) + 0.6 * shape.z * (shimmer - 0.5))
               + shape.w * (0.4 + 0.6 * ripple) * (1.0 - edge);
    // A soft highlight up and to the left, as on glass.
    vec2 spot = local - vec2(-0.45, 0.52);
    glow += 0.5 * exp(-dot(spot, spot) * 45.0);
    // The thin bright line of its outline.
    glow += 0.9 * smoothstep(0.9, 0.985, d);
    float alpha = clamp(glow, 0.0, 1.0) * inside * tint.w;
    // Over-bright towards white where it glows most (the tone curve bends it).
    vec3 color = tint.rgb * (0.5 + 1.0 * glow) + vec3(0.18) * glow * glow;
    // Premultiplied, partly additive: it lights what is behind it more
    // than it covers it.
    frag_color = vec4(encode_output(color, gl_FragCoord.xy) * alpha, alpha * 0.55);
}
@end

@program bubble bubble_vs bubble_fs
