g2t_add_module(platform DEPS g2t::core g2t::input PRIVATE_DEPS sokol)

# Where FileLoader finds the assets by default (platform::default_asset_root()).
# In the browser: under the site's base, which must match `base` in
# web/vite.config.ts.
set(G2T_WEB_BASE "/greg/" CACHE STRING "URL path the web build is served under")
if(EMSCRIPTEN)
    set(_g2t_asset_root "${G2T_WEB_BASE}assets/")
    # Downloads go through Emscripten's fetch (src/web/file_fetch.cpp).
    target_link_options(g2t_platform PUBLIC -sFETCH=1)
else()
    set(_g2t_asset_root "${PROJECT_SOURCE_DIR}/assets/")
endif()
target_compile_definitions(g2t_platform PRIVATE G2T_ASSET_ROOT="${_g2t_asset_root}")
