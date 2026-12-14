add_executable(g2t main.cpp game_flow.cpp interface.cpp)
target_link_libraries(g2t PRIVATE g2t::core g2t::input g2t::anim g2t::platform g2t::assets g2t::audio g2t::gfx g2t::ui g2t::sim g2t::world g2t::rules g2t::view)
g2t_set_warnings(g2t)
g2t_configure_web_executable(g2t)
# The game's version, from the last git tag (cmake/Version.cmake): the news screen shows it.
target_compile_definitions(g2t PRIVATE G2T_VERSION="${G2T_VERSION}")
