cmake_minimum_required(VERSION 3.28)

project(Gregoire2Tours
    VERSION 0.1.0
    DESCRIPTION "Endless 3D runner: a plane flying through an infinite world"
    LANGUAGES C CXX)

if(WIN32)
    # The program's icon and description (app/desktop/Gregoire2Tours.rc, C36).
    enable_language(RC)
endif()
if(APPLE)
    # sokol_app / sokol_gfx need Objective-C on Apple platforms (Metal, Cocoa),
    # compiled by the same clang as the rest of the code.
    if(NOT CMAKE_OBJC_COMPILER)
        set(CMAKE_OBJC_COMPILER ${CMAKE_C_COMPILER})
    endif()
    enable_language(OBJC)
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# No C++20 modules here: skip the dependency-scanning pass they would need.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
# Modules repeat their transitive dependencies on the link line; let CMake
# de-duplicate them (CMake ≥ 3.31, silently ignored before).
set(CMAKE_LINK_LIBRARIES_STRATEGY REORDER_FREELY)

# ---------------------------------------------------------------- options

if(EMSCRIPTEN)
    set(_g2t_default_backend WebGPU)
elseif(ANDROID)
    # OpenGL ES 3 (C35, decision 3): the shaders' glsl300es, as for WebGL2.
    set(_g2t_default_backend GLES3)
elseif(APPLE)
    set(_g2t_default_backend Metal)
elseif(WIN32)
    set(_g2t_default_backend D3D11)
else()
    set(_g2t_default_backend GL)
endif()

set(G2T_GFX_BACKEND ${_g2t_default_backend} CACHE STRING "sokol_gfx backend")
set_property(CACHE G2T_GFX_BACKEND PROPERTY STRINGS Metal D3D11 GL WebGPU WebGL2 GLES3)

option(G2T_BUILD_TESTS "Build the doctest suites" ${PROJECT_IS_TOP_LEVEL})
option(G2T_SANITIZERS  "Build with AddressSanitizer + UBSan (native only)" OFF)
option(G2T_THREAD_SANITIZER "Build with ThreadSanitizer (native only; the sound's threads, C20 T6)" OFF)
# The distribution builds (presets dist-*, C36): the program as players get
# it. assets/ and CHANGELOG.md copied into it and read from there (the others
# read the disk), its name, icon, macOS app bundle, no console on Windows.
option(G2T_DISTRIBUTION "Build the program as players get it, data inside (native, C36)" OFF)

# ---------------------------------------------------------------- flags

if(G2T_SANITIZERS AND NOT EMSCRIPTEN)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
    # -O1, as AddressSanitizer advises (C23): the same checks, tests about five
    # times faster than -O0; the debugger may show some variables optimized out.
    add_compile_options(-O1)
endif()

if(G2T_THREAD_SANITIZER AND NOT EMSCRIPTEN)
    if(G2T_SANITIZERS)
        message(FATAL_ERROR "ThreadSanitizer and AddressSanitizer do not mix: pick one")
    endif()
    add_compile_options(-fsanitize=thread -fno-omit-frame-pointer -O1)
    add_link_options(-fsanitize=thread)
endif()

# The web release build is optimized for size, with link-time optimization
# (C20 T4, measured on web-webgl2: .wasm 600 -> 501 KB gzip, and a rebuild
# after a one-file change 13 -> 9 s, wasm-opt -Os being faster than -O3).
# The game's own work per frame is ~2 ms on an iPhone: speed is not the
# limit. After CMAKE_<LANG>_FLAGS_RELEASE's -O3 on the command lines: these
# win.
if(EMSCRIPTEN)
    add_compile_options($<$<CONFIG:Release>:-Os> $<$<CONFIG:Release>:-flto>)
    add_link_options($<$<CONFIG:Release>:-Os> $<$<CONFIG:Release>:-flto>)
endif()

# Exceptions and RTTI are off everywhere (see AGENT.md §5).
add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions> $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>)
if(WIN32)
    # Windows (C36: Clang on Microsoft's library): its standard library told
    # that exceptions and RTTI are off, and the C library's functions
    # (fopen, getenv…) not reported as unsafe.
    add_compile_definitions(_HAS_EXCEPTIONS=0 _HAS_STATIC_RTTI=0 _CRT_SECURE_NO_WARNINGS)
endif()

# ---------------------------------------------------------------- toolchain

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
include(Warnings)
include(Modules)
include(Dependencies)
include(Shaders)
include(Emscripten)
include(EmbedFiles)
include(Version)

# ---------------------------------------------------------------- modules

add_subdirectory(engine/core)
add_subdirectory(engine/anim)
add_subdirectory(engine/input)
add_subdirectory(engine/platform)
add_subdirectory(engine/save)
add_subdirectory(engine/assets)
add_subdirectory(engine/audio)
add_subdirectory(engine/gfx)
add_subdirectory(engine/ui)

add_subdirectory(game/sim)
add_subdirectory(game/world)
add_subdirectory(game/rules)
add_subdirectory(game/progress)
add_subdirectory(game/view)

add_subdirectory(app)

# Development tools in C++ (native only, never shipped).
if(NOT EMSCRIPTEN AND NOT ANDROID)
    add_subdirectory(tools/world-check)
endif()

if(G2T_BUILD_TESTS AND NOT EMSCRIPTEN AND NOT ANDROID)
    enable_testing()
    add_subdirectory(tests)
endif()
