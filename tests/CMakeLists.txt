file(GLOB_RECURSE test_sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

add_executable(g2t_tests ${test_sources})
# Shared test helpers live in tests/support/.
target_include_directories(g2t_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(g2t_tests PRIVATE doctest g2t_app g2t::core g2t::anim g2t::input g2t::platform g2t::save g2t::assets g2t::audio g2t::gfx g2t::ui g2t::sim g2t::world g2t::rules g2t::progress g2t::view)
g2t_set_warnings(g2t_tests)
# Test files (tests/data/) and the game's assets are read from the source tree.
target_compile_definitions(g2t_tests PRIVATE
    G2T_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/"
    G2T_SOURCE_DIR="${PROJECT_SOURCE_DIR}/")

# A small table of embedded files (C36): the generator of the distribution
# builds, tried on tests/data/embedded/ (every byte value, a hidden file).
file(GLOB_RECURSE g2t_test_embedded CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/data/embedded/*)
g2t_embed_files(g2t_tests
    FUNCTION g2t::test::embedded_test_files
    BASE ${CMAKE_CURRENT_SOURCE_DIR}/data
    FILES ${g2t_test_embedded})

# The test cases are split into several ctest tests (cmake/DoctestCases.cmake,
# read by ctest when it starts), so that `ctest -j` spreads them over every
# core (C23): the slow files' cases one per process, the others by groups.
# A file whose cases take seconds belongs in this list (`just test` waits for
# the longest process).
set(g2t_test_slow_files "*/world/feasibility_tests.cpp" "*/world/world_tests.cpp")
set(g2t_test_group_size 24)
# macOS leaves LeakSanitizer off by default: turn it on, a leak fails the tests.
set(g2t_test_env "")
if(G2T_SANITIZERS)
    set(g2t_test_env "ASAN_OPTIONS=detect_leaks=1")
endif()
file(GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/g2t_tests_cases.cmake CONTENT
"set(G2T_TEST_EXE [==[$<TARGET_FILE:g2t_tests>]==])
set(G2T_TEST_ENV [==[${g2t_test_env}]==])
set(G2T_TEST_SLOW_FILES [==[${g2t_test_slow_files}]==])
set(G2T_TEST_GROUP_SIZE ${g2t_test_group_size})
include([==[${PROJECT_SOURCE_DIR}/cmake/DoctestCases.cmake]==])
")
set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES ${CMAKE_CURRENT_BINARY_DIR}/g2t_tests_cases.cmake)
