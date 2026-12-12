# The interface's toolkit (C12): SDF text, shapes drawn by the shader, in one
# batch and one draw call. Generic: it knows nothing of scores or coins.
g2t_add_module(ui DEPS g2t::core g2t::input g2t::gfx g2t::platform PRIVATE_DEPS yyjson stb_image)
g2t_add_shaders(g2t_ui ${PROJECT_SOURCE_DIR}/shaders/ui.glsl)
