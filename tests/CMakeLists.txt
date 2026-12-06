file(GLOB_RECURSE test_sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

add_executable(g2t_tests ${test_sources})
target_link_libraries(g2t_tests PRIVATE doctest g2t::core g2t::sim)
g2t_set_warnings(g2t_tests)

add_test(NAME g2t_tests COMMAND g2t_tests)
