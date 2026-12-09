# sokol is public for now: modules that draw (view, ui) still create sokol_gfx
# shaders and pipelines directly until gfx grows its own abstractions.
g2t_add_module(gfx DEPS g2t::core g2t::platform sokol PRIVATE_DEPS stb_image_write)
g2t_add_shaders(g2t_gfx ${PROJECT_SOURCE_DIR}/shaders/lit.glsl ${PROJECT_SOURCE_DIR}/shaders/lines.glsl)

# Reading a rendered frame back (C19's screenshots) needs the backend's own
# API: Metal only for now, in Objective-C++.
if(G2T_GFX_BACKEND STREQUAL "Metal")
    target_sources(g2t_gfx PRIVATE src/read_metal.mm)
    set_source_files_properties(src/read_metal.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
    target_compile_definitions(g2t_gfx PRIVATE G2T_READ_METAL=1)
endif()
