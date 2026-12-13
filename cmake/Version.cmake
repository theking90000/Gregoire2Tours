# The game's version (C13 T5; docs/ROADMAP.md §1, « Versions et journal des
# nouveautés »): the last annotated tag v0.N.P reachable from HEAD, without
# its « v » (« 0.16.0 »), in G2T_VERSION. Empty when there is no git or no
# such tag (a source archive): the game then shows no version.
#
# Read when CMake configures; a new tag configures again (the tags are
# among the configure's dependencies).

set(G2T_VERSION "")
find_package(Git QUIET)
if(GIT_FOUND)
    execute_process(
        COMMAND ${GIT_EXECUTABLE} describe --tags --abbrev=0 --match "v[0-9]*"
        WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
        OUTPUT_VARIABLE _g2t_tag
        RESULT_VARIABLE _g2t_tag_result
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
    if(_g2t_tag_result EQUAL 0 AND _g2t_tag MATCHES "^v([0-9]+\\.[0-9]+\\.[0-9]+)$")
        set(G2T_VERSION ${CMAKE_MATCH_1})
    endif()
    execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-parse --path-format=absolute --git-common-dir
        WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
        OUTPUT_VARIABLE _g2t_git_dir
        RESULT_VARIABLE _g2t_git_result
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
    if(_g2t_git_result EQUAL 0)
        foreach(_g2t_refs IN ITEMS "${_g2t_git_dir}/refs/tags" "${_g2t_git_dir}/packed-refs")
            if(EXISTS "${_g2t_refs}")
                set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_g2t_refs}")
            endif()
        endforeach()
    endif()
endif()
if(G2T_VERSION STREQUAL "")
    message(STATUS "Grégoire2Tours: no version tag (v0.N.P), the game shows none")
else()
    message(STATUS "Grégoire2Tours ${G2T_VERSION}")
endif()
