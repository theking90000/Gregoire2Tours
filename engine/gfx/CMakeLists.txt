# sokol is public for now: modules that draw (view, ui) still create sokol_gfx
# shaders and pipelines directly until gfx grows its own abstractions.
g2t_add_module(gfx DEPS g2t::core g2t::platform sokol)
g2t_add_shaders(g2t_gfx ${PROJECT_SOURCE_DIR}/shaders/lit.glsl ${PROJECT_SOURCE_DIR}/shaders/lines.glsl)
