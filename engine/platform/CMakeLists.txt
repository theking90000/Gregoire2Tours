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

# No service and no extra libraries in an ordinary offline build.
set(G2T_ONLINE_URL "" CACHE STRING "Origin of the optional signed API, without a trailing slash")
if(NOT G2T_ONLINE_URL STREQUAL "")
    if(NOT G2T_ONLINE_URL MATCHES "^(https://[a-zA-Z0-9.-]+|http://(localhost|127[.]0[.]0[.]1|\\[::1\\]))(:[0-9]+)?$")
        message(FATAL_ERROR "G2T_ONLINE_URL must be an HTTPS origin or HTTP on loopback")
    endif()
    # Separate identities for test and production servers.
    string(SHA256 _g2t_service "${G2T_ONLINE_URL}")
    string(SUBSTRING "${_g2t_service}" 0 32 _g2t_service)
    target_compile_definitions(g2t_platform PRIVATE G2T_ONLINE_URL="${G2T_ONLINE_URL}" G2T_SERVICE="${_g2t_service}")
    if(NOT EMSCRIPTEN)
        find_package(CURL REQUIRED)
        find_package(OpenSSL 3 REQUIRED COMPONENTS Crypto)
        find_package(Threads REQUIRED)
        target_link_libraries(g2t_platform PRIVATE CURL::libcurl OpenSSL::Crypto Threads::Threads yyjson)
    endif()
endif()
