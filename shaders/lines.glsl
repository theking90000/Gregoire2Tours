// The debug tools' lines (C19): coloured lines in the 3D scene, unlit.
//
// Positions are relative to the camera, which sits at the origin, like
// every shader of the world. Colours are as the screen shows them (sRGB):
// these lines are not lit and not fogged, so unlike the world's shaders
// they are written as they come, without encode_output (like the debug
// text of sokol_debugtext).

@ctype mat4 g2t::Mat4
@ctype vec4 g2t::Vec4

@vs lines_vs
layout(binding = 0) uniform lines_frame {
    mat4 view_projection; // camera at the origin
    vec4 tint;            // multiplies the colour: alpha < 1 for the faint lines behind things
};

layout(location = 0) in vec3 position; // camera-relative
layout(location = 1) in vec4 color0;   // sRGB

out vec4 color;

void main() {
    gl_Position = view_projection * vec4(position, 1.0);
    color = color0 * tint;
}
@end

@fs lines_fs
in vec4 color;
out vec4 frag_color;

void main() {
    frag_color = color;
}
@end

@program lines lines_vs lines_fs
