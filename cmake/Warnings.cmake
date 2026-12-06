# g2t_set_warnings(<target>)
#
# Strict warnings, as errors, for our own code only: dependencies are built
# with their own flags and never with -Werror.
function(g2t_set_warnings target)
    target_compile_options(${target} PRIVATE
        -Wall -Wextra -Wpedantic
        -Wconversion -Wsign-conversion -Wshadow
        -Wnon-virtual-dtor -Wold-style-cast -Woverloaded-virtual
        -Wnull-dereference -Wimplicit-fallthrough
        -Werror)
endfunction()
