# g2t_configure_web_executable(<target>)
#
# Turns the game executable into an ES6 module (g2t-<variant>.mjs + .wasm)
# loaded by the Vite shell in web/. Emscripten first writes an intermediate
# Wasm with unminified imports. Keep it in the preset's build directory until
# the linker has finished both the Wasm and its matching JavaScript.

if(CMAKE_SCRIPT_MODE_FILE)
    file(MAKE_DIRECTORY "${DEST}")
    # Both presets publish the same AudioWorklet. Never share a temporary
    # file, or wake Vite for an identical copy.
    string(RANDOM nonce)
    set(changed "")
    foreach(name IN LISTS FILES)
        if(EXISTS "${DEST}/${name}")
            file(SHA256 "${SOURCE}/${name}" incoming)
            file(SHA256 "${DEST}/${name}" current)
            if(incoming STREQUAL current)
                continue()
            endif()
        endif()
        file(COPY_FILE "${SOURCE}/${name}" "${DEST}/.${name}.${nonce}.tmp")
        list(APPEND changed "${name}")
    endforeach()
    # Stage all copies first, then replace each file atomically, JS last.
    foreach(name IN LISTS changed)
        file(RENAME "${DEST}/.${name}.${nonce}.tmp" "${DEST}/${name}")
    endforeach()
    return()
endif()

set(G2T_WEB_OUTPUT_DIR ${CMAKE_SOURCE_DIR}/web/src/generated
    CACHE PATH "Where the web build drops its .mjs/.wasm")

function(g2t_publish_web_files target)
    set(outputs ${ARGN})
    list(TRANSFORM outputs PREPEND "${G2T_WEB_OUTPUT_DIR}/")
    add_custom_command(
        OUTPUT ${outputs}
        COMMAND ${CMAKE_COMMAND} "-DSOURCE=$<TARGET_FILE_DIR:${target}>"
                "-DDEST=${G2T_WEB_OUTPUT_DIR}" "-DFILES=${ARGN}"
                -P "${CMAKE_CURRENT_FUNCTION_LIST_FILE}"
        DEPENDS ${target} "${CMAKE_CURRENT_FUNCTION_LIST_FILE}"
        COMMENT "Publishing ${target} for Vite"
        VERBATIM)
    add_custom_target(${target}_publish ALL DEPENDS ${outputs})
endfunction()

function(g2t_configure_web_executable target)
    if(NOT EMSCRIPTEN)
        return()
    endif()

    string(TOLOWER ${G2T_GFX_BACKEND} variant)
    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME g2t-${variant}
        SUFFIX .mjs)
    # Ninja otherwise knows only the .mjs and cannot restore a missing
    # linker side output. Deleting the public files only repeats the copy.
    add_custom_command(TARGET ${target} POST_BUILD
        BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/g2t-${variant}.wasm"
        COMMAND ${CMAKE_COMMAND} -E true)
    g2t_publish_web_files(${target} g2t-${variant}.wasm g2t-${variant}.mjs)

    target_link_options(${target} PRIVATE
        -sMODULARIZE=1
        -sEXPORT_ES6=1
        -sEXPORT_NAME=createGame
        -sENVIRONMENT=web
        -sALLOW_MEMORY_GROWTH=1
        -sSTACK_SIZE=1MB
        # sokol_app drives the frame loop through requestAnimationFrame: main()
        # returns right away and the runtime must stay alive afterwards.
        -sEXIT_RUNTIME=0
        $<$<CONFIG:Debug>:-sASSERTIONS=2>
        $<$<NOT:$<CONFIG:Debug>>:-sASSERTIONS=0>)
endfunction()
