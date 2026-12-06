# g2t_configure_web_executable(<target>)
#
# Turns the game executable into an ES6 module (g2t-<variant>.mjs + .wasm)
# loaded by the Vite shell in web/. Output goes straight to web/src/generated.

set(G2T_WEB_OUTPUT_DIR ${CMAKE_SOURCE_DIR}/web/src/generated
    CACHE PATH "Where the web build drops its .mjs/.wasm")

function(g2t_configure_web_executable target)
    if(NOT EMSCRIPTEN)
        return()
    endif()

    string(TOLOWER ${G2T_GFX_BACKEND} variant)
    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME g2t-${variant}
        SUFFIX .mjs
        RUNTIME_OUTPUT_DIRECTORY ${G2T_WEB_OUTPUT_DIR})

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
