g2t_add_module(platform DEPS g2t::core g2t::input PRIVATE_DEPS sokol)

# Where FileLoader finds the assets by default (platform::default_asset_root()).
# In the browser: under G2T_WEB_BASE, the site's base given to Vite for
# `just web` (default /greg/), and <base>v/<build>/ for `just build`, whose
# Vite copies the game's data there (C34: each published build reads its own).
set(G2T_WEB_BASE "/greg/" CACHE STRING "URL path the game's assets/ and CHANGELOG.md are under")
if(EMSCRIPTEN)
    set(_g2t_asset_root "${G2T_WEB_BASE}assets/")
    # Downloads go through Emscripten's fetch (src/web/file_fetch.cpp).
    target_link_options(g2t_platform PUBLIC -sFETCH=1)
    # Caps the device pixel ratio (WindowConfig::max_pixel_ratio).
    set(_g2t_pixel_ratio_js ${CMAKE_CURRENT_SOURCE_DIR}/src/web/pixel_ratio.js)
    target_link_options(g2t_platform PUBLIC "--js-library=${_g2t_pixel_ratio_js}")
    set_property(TARGET g2t_platform APPEND PROPERTY INTERFACE_LINK_DEPENDS ${_g2t_pixel_ratio_js})
elseif(ANDROID)
    # Inside the APK (C35): android/ packs assets/ and CHANGELOG.md in the
    # APK's assets, read through the AAssetManager (src/android/).
    set(_g2t_asset_root "assets/")
    target_link_libraries(g2t_platform PRIVATE android log)
elseif(G2T_DISTRIBUTION)
    # Inside the program (C36, decision 2): the paths of the embedded files
    # (src/file_disk.cpp), as on Android. Any other file is still read from
    # disk. A new asset is picked up by the next build (CONFIGURE_DEPENDS).
    set(_g2t_asset_root "assets/")
    file(GLOB_RECURSE _g2t_data CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/assets/*)
    g2t_embed_files(g2t_platform
        FUNCTION g2t::platform::embedded_files
        BASE ${PROJECT_SOURCE_DIR}
        FILES ${_g2t_data} ${PROJECT_SOURCE_DIR}/CHANGELOG.md)
    target_compile_definitions(g2t_platform PRIVATE G2T_EMBED_DATA)
else()
    set(_g2t_asset_root "${PROJECT_SOURCE_DIR}/assets/")
endif()
target_compile_definitions(g2t_platform PRIVATE G2T_ASSET_ROOT="${_g2t_asset_root}")
