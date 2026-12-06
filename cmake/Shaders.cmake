# g2t_add_shaders(<target> <shader.glsl>...)
#
# Cross-compiles annotated GLSL with sokol-shdc into C headers placed in
# <build>/gen/shaders/<name>.glsl.h, and adds <build>/gen to <target>'s
# include path:  #include <shaders/triangle.glsl.h>
#
# Every header carries all shader languages we target, so a single build of
# the shaders serves every sokol_gfx backend.

set(_shdc_commit 4f5b2796806875dcf0a5a5dfa9f9dab462726a5e) # floooh/sokol-tools-bin

cmake_host_system_information(RESULT _host_arch QUERY OS_PLATFORM)
if(CMAKE_HOST_APPLE AND _host_arch MATCHES "arm64")
    set(_shdc_path osx_arm64/sokol-shdc)
    set(_shdc_sha256 54b98765886f4abd3bb86ffcf8c75c5073073a7fb009e7f693fb2f4d9ce3baa6)
elseif(CMAKE_HOST_APPLE)
    set(_shdc_path osx/sokol-shdc)
    set(_shdc_sha256 8d8b74e0f612f556a0f57ea5a49c1c64bf990eed518001db626332a9ef887afc)
elseif(CMAKE_HOST_WIN32)
    set(_shdc_path win32/sokol-shdc.exe)
    set(_shdc_sha256 10bd643a869cbacff606c28aa44f79a55ad545981c907889b6fb28bc8977b380)
elseif(_host_arch MATCHES "aarch64|arm64")
    set(_shdc_path linux_arm64/sokol-shdc)
    set(_shdc_sha256 da5e56ec9dc736b9fb7b43c881b2fe5616b2dd4beef7518dcfb5d60deb0eb50c)
else()
    set(_shdc_path linux/sokol-shdc)
    set(_shdc_sha256 2554534631a7c7c6c2261dc6d20a603cdabf0cc1390e293f5ca06d345bb48c13)
endif()

set(G2T_SHDC ${CMAKE_BINARY_DIR}/tools/${_shdc_path})
if(NOT EXISTS ${G2T_SHDC})
    message(STATUS "Downloading sokol-shdc (${_shdc_path})")
    file(DOWNLOAD
        https://raw.githubusercontent.com/floooh/sokol-tools-bin/${_shdc_commit}/bin/${_shdc_path}
        ${G2T_SHDC}
        EXPECTED_HASH SHA256=${_shdc_sha256}
        STATUS _shdc_status)
    list(GET _shdc_status 0 _shdc_code)
    if(NOT _shdc_code EQUAL 0)
        file(REMOVE ${G2T_SHDC})
        message(FATAL_ERROR "sokol-shdc download failed: ${_shdc_status}")
    endif()
    file(CHMOD ${G2T_SHDC} PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE)
endif()

# metal_macos can only be produced by sokol-shdc running on macOS.
set(G2T_SHADER_LANGUAGES glsl410:glsl300es:hlsl5:wgsl)
if(CMAKE_HOST_APPLE)
    string(APPEND G2T_SHADER_LANGUAGES :metal_macos)
endif()

function(g2t_add_shaders target)
    set(gen_dir ${CMAKE_BINARY_DIR}/gen)
    foreach(shader IN LISTS ARGN)
        get_filename_component(source ${shader} ABSOLUTE)
        get_filename_component(name ${shader} NAME)
        set(output ${gen_dir}/shaders/${name}.h)
        add_custom_command(
            OUTPUT ${output}
            COMMAND ${G2T_SHDC}
                --input ${source}
                --output ${output}
                --slang ${G2T_SHADER_LANGUAGES}
                --no-log-cmdline
                --dependency-file ${output}.d
            DEPENDS ${source}
            DEPFILE ${output}.d
            COMMENT "sokol-shdc ${name}"
            VERBATIM)
        target_sources(${target} PRIVATE ${output})
    endforeach()
    # SYSTEM: generated code is not ours and does not follow our warning set.
    target_include_directories(${target} SYSTEM PRIVATE ${gen_dir})
endfunction()
