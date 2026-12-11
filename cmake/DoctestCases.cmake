# Splits the doctest binary into several ctest tests, so that `ctest -j` runs
# them on every core (C23). Read by ctest itself, through the TEST_INCLUDE_FILES
# of tests/CMakeLists.txt, each time it starts: the split always follows the
# binary as built.
#
# - The test cases of the slow files (G2T_TEST_SLOW_FILES, doctest file
#   patterns) run one per process: the longest case sets the total time.
# - The others run in groups of G2T_TEST_GROUP_SIZE: under the sanitizers
#   (LeakSanitizer above all), each process costs ~0.4 s of CPU when they all
#   start together, too much to pay per case.
#
# A test case is picked by its rank (`--first=N --last=N`) in a fixed order
# (`--order-by=file`) among a file filter, never by its name: names hold
# characters that doctest's filters or CMake's lists would misread (`,`, `;`,
# `[`). The slow files' filter and its exclusion split the cases in two, and
# ranks 1..count cover each part: every case runs exactly once, which is
# checked against the binary's own count.
#
# Inputs: G2T_TEST_EXE (the doctest binary), G2T_TEST_ENV (environment of each
# test, e.g. ASAN_OPTIONS=detect_leaks=1; may be empty), G2T_TEST_SLOW_FILES,
# G2T_TEST_GROUP_SIZE.

set(order --order-by=file)

# Names (in `order`) of the test cases passing `filter` into `out_names`.
function(g2t_list_cases filter out_names)
    execute_process(
        COMMAND "${G2T_TEST_EXE}" ${order} ${filter} --list-test-cases --no-version
        OUTPUT_VARIABLE listing
        RESULT_VARIABLE result)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "cannot list the test cases of ${G2T_TEST_EXE}: ${result}")
    endif()
    # One name per line; neutralize what CMake's lists would split or nest on
    # (doctest's own lines become "(doctest) ...").
    string(REPLACE ";" "," listing "${listing}")
    string(REPLACE "[" "(" listing "${listing}")
    string(REPLACE "]" ")" listing "${listing}")
    string(REPLACE "\n" ";" lines "${listing}")
    set(names)
    set(count -1)
    foreach(line IN LISTS lines)
        if(line MATCHES "^\\(doctest\\) unskipped test cases passing the current filters: ([0-9]+)")
            set(count ${CMAKE_MATCH_1})
        elseif(NOT line STREQUAL "" AND NOT line MATCHES "^=+$" AND NOT line MATCHES "^\\(doctest\\)")
            list(APPEND names "${line}")
        endif()
    endforeach()
    list(LENGTH names listed)
    if(NOT listed EQUAL count)
        message(FATAL_ERROR "doctest lists ${listed} test case names but counts ${count}")
    endif()
    set(${out_names} "${names}" PARENT_SCOPE)
endfunction()

function(g2t_add_case_test name)
    add_test("g2t_tests/${name}" "${G2T_TEST_EXE}" ${order} ${ARGN})
    if(G2T_TEST_ENV)
        set_tests_properties("g2t_tests/${name}" PROPERTIES ENVIRONMENT "${G2T_TEST_ENV}")
    endif()
endfunction()

# `number` zero-padded to three digits, into `out`.
function(g2t_pad number out)
    string(LENGTH "${number}" digits)
    if(digits LESS 3)
        math(EXPR missing "3 - ${digits}")
        string(REPEAT "0" ${missing} padding)
    endif()
    set(${out} "${padding}${number}" PARENT_SCOPE)
endfunction()

g2t_list_cases("" all)
list(LENGTH all total)
set(registered 0)

# Slow files: one test case per process.
string(REPLACE ";" "," slow_filter "${G2T_TEST_SLOW_FILES}")
foreach(pattern IN LISTS G2T_TEST_SLOW_FILES)
    g2t_list_cases("--source-file=${pattern}" names)
    get_filename_component(stem "${pattern}" NAME_WE)
    set(rank 0)
    foreach(name IN LISTS names)
        math(EXPR rank "${rank} + 1")
        g2t_pad(${rank} padded)
        g2t_add_case_test("${stem}/${padded} ${name}"
            "--source-file=${pattern}" --first=${rank} --last=${rank})
    endforeach()
    math(EXPR registered "${registered} + ${rank}")
endforeach()

# The other files: groups of consecutive test cases.
if(slow_filter)
    set(rest_filter "--source-file-exclude=${slow_filter}")
else()
    set(rest_filter "")
endif()
g2t_list_cases("${rest_filter}" names)
list(LENGTH names rest)
set(first 1)
while(first LESS_EQUAL rest)
    math(EXPR last "${first} + ${G2T_TEST_GROUP_SIZE} - 1")
    if(last GREATER rest)
        set(last ${rest})
    endif()
    math(EXPR index "${first} - 1")
    list(GET names ${index} name)
    g2t_pad(${first} padded_first)
    g2t_pad(${last} padded_last)
    g2t_add_case_test("${padded_first}-${padded_last} from ${name}"
        ${rest_filter} --first=${first} --last=${last})
    math(EXPR first "${last} + 1")
endwhile()
math(EXPR registered "${registered} + ${rest}")

if(NOT registered EQUAL total)
    message(FATAL_ERROR "the split covers ${registered} test cases, the binary has ${total}: "
                        "does a slow file pattern match two files?")
endif()
