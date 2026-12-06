# Third-party dependencies, fetched by CPM at pinned commits.
#
# Set CPM_SOURCE_CACHE (e.g. ~/.cache/CPM) to share downloads between presets.

include(CPM)

# ---------------------------------------------------------------- sokol

CPMAddPackage(
    NAME sokol
    GITHUB_REPOSITORY floooh/sokol
    GIT_TAG 53d67d8a17025a75110f77acc805bfbba05e8e80 # 2026-12-03
    DOWNLOAD_ONLY YES)

# One translation unit holds every sokol implementation. On Apple platforms it
# must be compiled as Objective-C (Cocoa + Metal).
if(APPLE)
    set(_sokol_impl ${CMAKE_BINARY_DIR}/sokol/sokol_impl.m)
else()
    set(_sokol_impl ${CMAKE_BINARY_DIR}/sokol/sokol_impl.c)
endif()
file(CONFIGURE OUTPUT ${_sokol_impl} CONTENT [[
#define SOKOL_IMPL
#define SOKOL_NO_ENTRY
#include "sokol_log.h"
#include "sokol_app.h"
#include "sokol_gfx.h"
#include "sokol_glue.h"
#include "sokol_time.h"
]])

add_library(sokol STATIC ${_sokol_impl})
target_include_directories(sokol SYSTEM PUBLIC ${sokol_SOURCE_DIR})

if(G2T_GFX_BACKEND STREQUAL "Metal")
    target_compile_definitions(sokol PUBLIC SOKOL_METAL)
    target_link_libraries(sokol PUBLIC
        "-framework Cocoa" "-framework QuartzCore" "-framework Metal" "-framework MetalKit")
    target_compile_options(sokol PRIVATE -fobjc-arc)
elseif(G2T_GFX_BACKEND STREQUAL "D3D11")
    target_compile_definitions(sokol PUBLIC SOKOL_D3D11)
elseif(G2T_GFX_BACKEND STREQUAL "GL")
    target_compile_definitions(sokol PUBLIC SOKOL_GLCORE)
    if(APPLE)
        target_link_libraries(sokol PUBLIC "-framework Cocoa" "-framework QuartzCore" "-framework OpenGL")
    elseif(UNIX)
        find_package(OpenGL REQUIRED)
        find_package(X11 REQUIRED)
        target_link_libraries(sokol PUBLIC OpenGL::GL X11::X11 X11::Xi X11::Xcursor m dl)
    endif()
elseif(G2T_GFX_BACKEND STREQUAL "WebGPU")
    target_compile_definitions(sokol PUBLIC SOKOL_WGPU)
    target_compile_options(sokol PUBLIC --use-port=emdawnwebgpu)
    target_link_options(sokol PUBLIC --use-port=emdawnwebgpu)
elseif(G2T_GFX_BACKEND STREQUAL "WebGL2")
    target_compile_definitions(sokol PUBLIC SOKOL_GLES3)
    target_link_options(sokol PUBLIC -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2)
else()
    message(FATAL_ERROR "Unknown G2T_GFX_BACKEND '${G2T_GFX_BACKEND}'")
endif()

# ---------------------------------------------------------------- doctest

if(G2T_BUILD_TESTS AND NOT EMSCRIPTEN)
    CPMAddPackage(
        NAME doctest
        GITHUB_REPOSITORY doctest/doctest
        GIT_TAG d44d4f6e66232d716af82f00a063759e9d0e50d6
        DOWNLOAD_ONLY YES)

    add_library(doctest INTERFACE)
    target_include_directories(doctest SYSTEM INTERFACE ${doctest_SOURCE_DIR})
    target_compile_definitions(doctest INTERFACE DOCTEST_CONFIG_NO_EXCEPTIONS_BUT_WITH_ALL_ASSERTS)
endif()
