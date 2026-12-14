# The app's logic apart from main(): the screens' flow, the interface, the
# sound's link to the game (C17). A library so that the tests can reach it.
add_library(g2t_app STATIC game_flow.cpp interface.cpp game_sound.cpp game_progress.cpp)
target_include_directories(g2t_app PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(g2t_app PUBLIC g2t::core g2t::input g2t::anim g2t::platform g2t::save g2t::assets g2t::audio g2t::gfx g2t::ui g2t::sim g2t::world g2t::rules g2t::progress g2t::view)
g2t_set_warnings(g2t_app)

add_executable(g2t main.cpp)
target_link_libraries(g2t PRIVATE g2t_app)
g2t_set_warnings(g2t)
g2t_configure_web_executable(g2t)
# The game's version, from the last git tag (cmake/Version.cmake): the news screen shows it.
target_compile_definitions(g2t_app PRIVATE G2T_VERSION="${G2T_VERSION}")
