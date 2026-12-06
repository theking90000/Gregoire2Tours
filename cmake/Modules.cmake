# g2t_add_module(<name> [DEPS <targets>...])
#
# Declares the static library g2t_<name> from the conventional layout of a
# module directory: include/g2t/<name>/*.hpp (public) and src/*.cpp (private).
function(g2t_add_module name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "DEPS;PRIVATE_DEPS")
    file(GLOB_RECURSE sources CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

    add_library(g2t_${name} STATIC ${sources})
    add_library(g2t::${name} ALIAS g2t_${name})
    target_include_directories(g2t_${name}
        PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/include
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(g2t_${name} PUBLIC ${arg_DEPS} PRIVATE ${arg_PRIVATE_DEPS})
    g2t_set_warnings(g2t_${name})
endfunction()
