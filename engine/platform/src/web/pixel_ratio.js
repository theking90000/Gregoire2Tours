// Caps the device pixel ratio sokol_app renders at (AGENT.md §8: the only
// JavaScript besides bridge.cpp, linked with --js-library).
//
// sokol_app sizes the canvas's framebuffer with
// emscripten_get_device_pixel_ratio(); replacing that function caps the
// resolution everywhere at once (framebuffer, pointer positions,
// sapp_dpi_scale(), safe area), so everything stays consistent. The cap
// itself is set from C++ (platform::WindowConfig::max_pixel_ratio) through
// bridge.cpp before the window is created.
addToLibrary({
  emscripten_get_device_pixel_ratio: () =>
    Math.min(devicePixelRatio || 1, Module["g2tMaxPixelRatio"] || Infinity),
});
