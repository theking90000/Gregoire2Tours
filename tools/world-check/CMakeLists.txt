# world-check: the world's validator run over every segment and thousands of
# seeds (C07, B4), writing build/world/segments-report.json for the gallery.
# A native development tool, never shipped with the game (`just segments`).
add_executable(world-check main.cpp json_writer.cpp progression.cpp)
target_link_libraries(world-check PRIVATE g2t::core g2t::assets g2t::sim g2t::world g2t::rules g2t::view)
g2t_set_warnings(world-check)
