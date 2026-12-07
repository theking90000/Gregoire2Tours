file(GLOB_RECURSE test_sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

add_executable(g2t_tests ${test_sources})
# Shared test helpers live in tests/support/.
target_include_directories(g2t_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(g2t_tests PRIVATE doctest g2t::core g2t::anim g2t::input g2t::platform g2t::assets g2t::gfx g2t::sim g2t::world g2t::rules g2t::view)
g2t_set_warnings(g2t_tests)
# Test files (tests/data/) and the game's assets are read from the source tree.
target_compile_definitions(g2t_tests PRIVATE
    G2T_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/"
    G2T_SOURCE_DIR="${PROJECT_SOURCE_DIR}/")

add_test(NAME g2t_tests COMMAND g2t_tests)
# macOS leaves LeakSanitizer off by default: turn it on, a leak fails the tests.
if(G2T_SANITIZERS)
    set_tests_properties(g2t_tests PROPERTIES ENVIRONMENT "ASAN_OPTIONS=detect_leaks=1")
endif()
