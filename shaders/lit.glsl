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
    vec4 grading;        // x: exposure
    vec4 mist;           // rgb: the height fog's colour, the sea of mist (C16 T3);
                         // w: the sea's level (camera-relative, in fog lengths, < 0)
    vec4 sun_disc;       // rgb: the sun's disc in the sky; w: cos of its radius (> 1: none)
    vec4 sun_halo;       // rgb: the glow around it; w: its sharpness (an exponent)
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

// Light reaching a face with the unit normal `n`, times its colour.
vec3 shade(vec3 albedo, vec3 n) {
    // Ambient: a hemisphere, the sky above and the ground below, blended
    // by how much the face looks up. Gives the faces their volume even
    // in the shade.
    vec3 ambient = mix(ground_ambient.rgb, sky_ambient.rgb, n.y * 0.5 + 0.5);
    // Sun: Lambert, full on faces facing it, nothing on faces turned away.
    vec3 sun = sun_color.rgb * max(dot(n, sun_direction.xyz), 0.0);
    return albedo * (ambient + sun);
}

// Exposure, then the exact sRGB encoding (IEC 61966-2-1): the one and only
// conversion from linear light to screen values. Then half a step of noise
// (interleaved gradient noise, per pixel): the 8-bit screen would show the
// sky's soft gradients as bands.
vec3 encode_output(vec3 linear, vec2 pixel) {
    vec3 c = clamp(linear * grading.x, 0.0, 1.0);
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
    vec4 fog_scale;       // x: 1 / where the fog is total
};

layout(location = 0) in vec3 position; // per vertex, model space
layout(location = 1) in vec3 normal;
layout(location = 2) in vec4 color0; // linear
layout(location = 3) in vec4 row0;   // per instance: the model matrix's rows,
layout(location = 4) in vec4 row1;   // rotation × scale in xyz, translation
layout(location = 5) in vec4 row2;   // (camera-relative) in w

out vec3 relative; // camera-relative position, in fog lengths
out vec3 face_normal;
out vec3 albedo;

void main() {
    vec4 p = vec4(position, 1.0);
    vec3 world = vec3(dot(row0, p), dot(row1, p), dot(row2, p));
    gl_Position = view_projection * vec4(world, 1.0);
    relative = world * fog_scale.x;
    // Uniform scale only: the rotated normal just needs renormalizing,
    // done per fragment.
    face_normal = vec3(dot(row0.xyz, normal), dot(row1.xyz, normal), dot(row2.xyz, normal));
    albedo = color0.rgb;
}
@end

@fs lit_fs
@include_block lighting

in vec3 relative;
in vec3 face_normal;
in vec3 albedo;
out vec4 frag_color;

void main() {
    vec3 color = shade(albedo, normalize(face_normal));
    // Height fog (C07): the mist's colour, thicker downwards from its top,
    // hiding the foot of the towers in the sea of mist.
    float below = clamp((fog.y - relative.y) * fog.z, 0.0, 1.0);
    color = mix(color, mist.rgb, fog.w * smoothstep(0.0, 1.0, below));
    // Fog: the colour of the sky behind the fragment, reached at the fog's
    // end (where the far plane is: nothing pops in or out of view).
    float fog_distance = length(relative);
    vec3 direction = relative / max(fog_distance, 1e-4);
    color = mix(color, sky_color(direction), smoothstep(fog.x, 1.0, fog_distance));
    frag_color = vec4(encode_output(color, gl_FragCoord.xy), 1.0);
}
@end

@program lit lit_vs lit_fs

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
