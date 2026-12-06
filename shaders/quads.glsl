// Flat-coloured axis-aligned rectangles, drawn instanced: one unit quad,
// stretched and placed by each instance.

@vs vs
layout(binding = 0) uniform vs_params {
    vec2 scale; // layout units → clip space, aspect ratio included
};

layout(location = 0) in vec2 corner; // per vertex: a corner of the unit quad, in [-1, 1]
layout(location = 1) in vec4 rect;   // per instance: center (xy), half size (zw)
layout(location = 2) in vec4 color0; // per instance

out vec4 color;

void main() {
    const vec2 position = rect.xy + corner * rect.zw;
    gl_Position = vec4(position * scale, 0.0, 1.0);
    color = color0;
}
@end

@fs fs
in vec4 color;
out vec4 frag_color;

void main() {
    frag_color = color;
}
@end

@program quads vs fs
