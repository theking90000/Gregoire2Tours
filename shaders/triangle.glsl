// Bootstrap shader: a vertex-coloured triangle spinning around the origin.

@vs vs
layout(binding = 0) uniform vs_params {
    vec2  scale; // aspect-ratio correction
    float angle; // radians
};

layout(location = 0) in vec2 position;
layout(location = 1) in vec4 color0;

out vec4 color;

void main() {
    const float c = cos(angle);
    const float s = sin(angle);
    const vec2  rotated = vec2(c * position.x - s * position.y, s * position.x + c * position.y);
    gl_Position = vec4(rotated * scale, 0.0, 1.0);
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

@program triangle vs fs
