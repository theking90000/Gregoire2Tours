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
# On Android there is no main(): sokol_app's NativeActivity entry calls
# sokol_main() (engine/platform/src/app.cpp), so no SOKOL_NO_ENTRY there (C35).
# The window sokol_app draws into is private to it; one accessor lets the
# platform layer size the framebuffer (the pixel-ratio cap) on Android.
if(ANDROID)
    set(_sokol_entry "")
    set(_sokol_android_extra [[
/* engine/platform/src/android/window.cpp: the window sokol_app draws into
   (null while the app is in the background), on sokol_app's loop thread. */
ANativeWindow* g2t_sapp_android_window(void) { return _sapp.android.current.window; }
]])
else()
    set(_sokol_entry "#define SOKOL_NO_ENTRY")
    set(_sokol_android_extra "")
endif()
file(CONFIGURE OUTPUT ${_sokol_impl} CONTENT [[
#define SOKOL_IMPL
@_sokol_entry@
#include "sokol_log.h"
#include "sokol_app.h"
#include "sokol_gfx.h"
#include "sokol_glue.h"
#include "sokol_time.h"
#include "sokol_debugtext.h"
#include "sokol_audio.h"
@_sokol_android_extra@
]] @ONLY)

add_library(sokol STATIC ${_sokol_impl})
# util/: sokol_debugtext.h, the on-screen debug text (C19).
target_include_directories(sokol SYSTEM PUBLIC ${sokol_SOURCE_DIR} ${sokol_SOURCE_DIR}/util)
# sokol_audio.h (engine/audio, C17): CoreAudio on Apple platforms, PulseAudio
# on Linux; WebAudio and WASAPI need nothing more.
# On Android, AAudio (C35, decision 3).
if(APPLE)
    target_link_libraries(sokol PUBLIC "-framework AudioToolbox")
elseif(ANDROID)
    target_link_libraries(sokol PUBLIC aaudio)
elseif(UNIX AND NOT EMSCRIPTEN)
    target_link_libraries(sokol PUBLIC pulse-simple pulse)
endif()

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
elseif(G2T_GFX_BACKEND STREQUAL "GLES3")
    # Android (C35): sokol_app's NativeActivity, EGL and OpenGL ES 3.
    target_compile_definitions(sokol PUBLIC SOKOL_GLES3)
    target_link_libraries(sokol PUBLIC GLESv3 EGL android log)
elseif(G2T_GFX_BACKEND STREQUAL "WebGL2")
    target_compile_definitions(sokol PUBLIC SOKOL_GLES3)
    target_link_options(sokol PUBLIC -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2)
else()
    message(FATAL_ERROR "Unknown G2T_GFX_BACKEND '${G2T_GFX_BACKEND}'")
endif()

# ---------------------------------------------------------------- doctest

if(G2T_BUILD_TESTS AND NOT EMSCRIPTEN AND NOT ANDROID)
    CPMAddPackage(
        NAME doctest
        GITHUB_REPOSITORY doctest/doctest
        GIT_TAG d44d4f6e66232d716af82f00a063759e9d0e50d6
        DOWNLOAD_ONLY YES)

    add_library(doctest INTERFACE)
    target_include_directories(doctest SYSTEM INTERFACE ${doctest_SOURCE_DIR})
    target_compile_definitions(doctest INTERFACE DOCTEST_CONFIG_NO_EXCEPTIONS_BUT_WITH_ALL_ASSERTS)
endif()

# ---------------------------------------------------------------- cgltf

# glTF reader (engine/assets). Header-only: one translation unit holds the
# implementation.
CPMAddPackage(
    NAME cgltf
    GITHUB_REPOSITORY jkuhlmann/cgltf
    GIT_TAG 360db1a95480fe102ae9c69b27c5d101167ff5ba # v1.15, 2025-02-09
    DOWNLOAD_ONLY YES)

set(_cgltf_impl ${CMAKE_BINARY_DIR}/cgltf/cgltf_impl.c)
file(CONFIGURE OUTPUT ${_cgltf_impl} CONTENT [[
#define CGLTF_IMPLEMENTATION
#include "cgltf.h"
]])

add_library(cgltf STATIC ${_cgltf_impl})
target_include_directories(cgltf SYSTEM PUBLIC ${cgltf_SOURCE_DIR})

# ---------------------------------------------------------------- meshoptimizer

# Only the decoders: the game reads meshes compressed by tools/assets
# (EXT_meshopt_compression), the encoders run in the bun scripts.
CPMAddPackage(
    NAME meshoptimizer
    GITHUB_REPOSITORY zeux/meshoptimizer
    GIT_TAG 9e1f07b159d3cb777f1c67ed31fc11fd117986f4 # v1.3, 2026-09-25
    DOWNLOAD_ONLY YES)

add_library(meshoptimizer STATIC
    ${meshoptimizer_SOURCE_DIR}/src/indexcodec.cpp
    ${meshoptimizer_SOURCE_DIR}/src/vertexcodec.cpp
    ${meshoptimizer_SOURCE_DIR}/src/vertexfilter.cpp)
target_include_directories(meshoptimizer SYSTEM PUBLIC ${meshoptimizer_SOURCE_DIR}/src)

# ---------------------------------------------------------------- stb_image_write

# PNG writer for the screenshots of the debug tools (engine/gfx, C19).
# Header-only: one translation unit holds the implementation.
CPMAddPackage(
    NAME stb
    GITHUB_REPOSITORY nothings/stb
    GIT_TAG 6b5799bae8a1fe3792691ef4b72ae26434c3e799 # 2026-11-19
    DOWNLOAD_ONLY YES)

set(_stb_impl ${CMAKE_BINARY_DIR}/stb/stb_image_write_impl.c)
file(CONFIGURE OUTPUT ${_stb_impl} CONTENT [[
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
]])

add_library(stb_image_write STATIC ${_stb_impl})
target_include_directories(stb_image_write SYSTEM PUBLIC ${stb_SOURCE_DIR})

# ---------------------------------------------------------------- stb_image

# PNG reader for the interface's font atlases (engine/ui, C12), from the same
# stb checkout. PNG only, from memory (the files come through FileLoader).
set(_stb_image_impl ${CMAKE_BINARY_DIR}/stb/stb_image_impl.c)
file(CONFIGURE OUTPUT ${_stb_image_impl} CONTENT [[
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
]])

add_library(stb_image STATIC ${_stb_image_impl})
target_include_directories(stb_image SYSTEM PUBLIC ${stb_SOURCE_DIR})
target_compile_definitions(stb_image PUBLIC STBI_ONLY_PNG STBI_NO_STDIO)

# ---------------------------------------------------------------- stb_vorbis

# OGG Vorbis decoder for the sounds (engine/audio, C17), from the same stb
# checkout. From memory only (the files come through FileLoader).
set(_stb_vorbis_impl ${CMAKE_BINARY_DIR}/stb/stb_vorbis_impl.c)
file(CONFIGURE OUTPUT ${_stb_vorbis_impl} CONTENT [[
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include "stb_vorbis.c"
]])

add_library(stb_vorbis STATIC ${_stb_vorbis_impl})
target_include_directories(stb_vorbis SYSTEM PUBLIC ${stb_SOURCE_DIR})
target_compile_definitions(stb_vorbis INTERFACE STB_VORBIS_HEADER_ONLY STB_VORBIS_NO_STDIO
    STB_VORBIS_NO_PUSHDATA_API)

# ---------------------------------------------------------------- yyjson

# JSON reader for the asset catalog (engine/assets) and the other data
# files; also the writer of the save's documents (engine/save, C30). cgltf's
# embedded jsmn is private to its implementation and only tokenizes (see
# C02, Décisions).
CPMAddPackage(
    NAME yyjson
    GITHUB_REPOSITORY ibireme/yyjson
    GIT_TAG 6447536015f3d600f3d65323b10976103b337ca7 # 0.13.0, 2026-09-08
    DOWNLOAD_ONLY YES)

add_library(yyjson STATIC ${yyjson_SOURCE_DIR}/src/yyjson.c)
target_include_directories(yyjson SYSTEM PUBLIC ${yyjson_SOURCE_DIR}/src)
# Reading and writing (the save, C30); the extras (JSON Pointer, Patch) stay out.
target_compile_definitions(yyjson PUBLIC YYJSON_DISABLE_UTILS=1)
