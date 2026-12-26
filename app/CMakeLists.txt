# The app's logic apart from main(): the screens' flow, the interface, the
# sound's link to the game (C17). A library so that the tests can reach it.
add_library(g2t_app STATIC leaderboard.cpp profile_sync.cpp game_account.cpp game_flow.cpp interface.cpp game_sound.cpp music_law.cpp game_progress.cpp game_shop.cpp game_missions.cpp)
target_include_directories(g2t_app PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(g2t_app PUBLIC g2t::core g2t::input g2t::anim g2t::platform g2t::save g2t::assets g2t::audio g2t::gfx g2t::ui g2t::sim g2t::world g2t::rules g2t::progress g2t::view)
g2t_set_warnings(g2t_app)

# On Android the game is libg2t.so, loaded by the NativeActivity of android/
# (C35). ANativeActivity_onCreate, sokol_app's entry, is referenced by nobody
# in our code: -u keeps it in the library. The NDK compiles with -g: the
# debug info is dropped at link (49 -> a few MB), the symbol table stays, so
# that a crash's backtrace in logcat still names the functions.
if(ANDROID)
    add_library(g2t SHARED main.cpp)
    target_link_options(g2t PRIVATE -u ANativeActivity_onCreate -Wl,--strip-debug)
else()
    add_executable(g2t main.cpp)
endif()
target_link_libraries(g2t PRIVATE g2t_app)
g2t_set_warnings(g2t)
g2t_configure_web_executable(g2t)
# The program as players get it (C36, presets dist-*): its name, the log in
# a file when no terminal shows it (main.cpp), and per system: the macOS app
# (Info.plist, icon, universal, an ad hoc signature: Apple Silicon runs no
# unsigned code, and a bundle signed as a whole is told « unidentified
# developer », not « damaged »), the Windows program (icon, no console
# window; main() stays the entry). The icons: `just desktop-icons`.
if(G2T_DISTRIBUTION)
    set_target_properties(g2t PROPERTIES OUTPUT_NAME Gregoire2Tours)
    target_compile_definitions(g2t PRIVATE G2T_DISTRIBUTION)
    set(G2T_BUNDLE_VERSION ${G2T_VERSION})
    if(G2T_BUNDLE_VERSION STREQUAL "")
        set(G2T_BUNDLE_VERSION 0.0.0)
    endif()
    if(APPLE)
        configure_file(desktop/Info.plist.in ${CMAKE_CURRENT_BINARY_DIR}/Info.plist @ONLY)
        set(_g2t_icon ${CMAKE_CURRENT_SOURCE_DIR}/desktop/Gregoire2Tours.icns)
        target_sources(g2t PRIVATE ${_g2t_icon})
        set_source_files_properties(${_g2t_icon} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
        set_target_properties(g2t PROPERTIES
            MACOSX_BUNDLE ON
            MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_BINARY_DIR}/Info.plist)
        add_custom_command(TARGET g2t POST_BUILD
            COMMAND codesign --force --sign - --timestamp=none $<TARGET_BUNDLE_DIR:g2t>
            COMMENT "Signing Gregoire2Tours.app (ad hoc)"
            VERBATIM)
    elseif(WIN32)
        target_sources(g2t PRIVATE desktop/Gregoire2Tours.rc)
        string(REPLACE "." "," _g2t_version_rc "${G2T_BUNDLE_VERSION},0")
        set_source_files_properties(desktop/Gregoire2Tours.rc PROPERTIES
            COMPILE_DEFINITIONS "G2T_VERSION_RC=${_g2t_version_rc}")
        set_target_properties(g2t PROPERTIES WIN32_EXECUTABLE ON)
        target_link_options(g2t PRIVATE -Xlinker /entry:mainCRTStartup)
    endif()
endif()

# The game's version, from the last git tag (cmake/Version.cmake): the news screen shows it.
target_compile_definitions(g2t_app PRIVATE G2T_VERSION="${G2T_VERSION}")
target_compile_definitions(g2t PRIVATE G2T_VERSION="${G2T_VERSION}")

# The mixer for the browser's AudioWorklet (C20 T6, `?audio=worklet`, a
# trial): a standalone module, no JavaScript glue nor threads, loaded by
# web/src/audio-worklet.js on the audio thread. It builds only the mixer's
# sources of the audio module (linking the library would bring sokol's link
# options with it).
if(EMSCRIPTEN)
    add_executable(g2t_audio_worklet audio_worklet.cpp music_law.cpp
        ${PROJECT_SOURCE_DIR}/engine/audio/src/mixer.cpp
        ${PROJECT_SOURCE_DIR}/engine/audio/src/orders.cpp)
    target_include_directories(g2t_audio_worklet PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
        ${PROJECT_SOURCE_DIR}/engine/audio/include)
    target_link_libraries(g2t_audio_worklet PRIVATE g2t::core)
    g2t_set_warnings(g2t_audio_worklet)
    set_target_properties(g2t_audio_worklet PROPERTIES
        OUTPUT_NAME g2t-audio
        SUFFIX .wasm)
    g2t_publish_web_files(g2t_audio_worklet g2t-audio.wasm)
    target_link_options(g2t_audio_worklet PRIVATE
        -sSTANDALONE_WASM=1
        --no-entry
        -sFILESYSTEM=0
        -sALLOW_MEMORY_GROWTH=1
        -sINITIAL_MEMORY=16MB
        -sSTACK_SIZE=256KB
        -sASSERTIONS=0)
endif()
