# CMAKE Modules
set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../cmake")

find_package(pntr)

add_executable(pntr_app_test
    pntr_app_test.c
)
target_compile_options(pntr_app_test PRIVATE -Wall -Wextra -Wconversion -Wsign-conversion -Wfloat-conversion)
target_link_libraries(pntr_app_test PUBLIC
    pntr
    pntr_app
)
target_compile_definitions(pntr_app_test PUBLIC PNTR_APP_CLI)

# C11 Standard
set_property(TARGET pntr_app_test PROPERTY C_STANDARD 11)
set_property(TARGET pntr_app_test PROPERTY C_STANDARD_REQUIRED TRUE)

# Strict Warnings and Errors
if(MSVC)
    target_compile_options(pntr_app_test PRIVATE /W4 /WX)
else()
    target_compile_options(pntr_app_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

list(APPEND CMAKE_CTEST_ARGUMENTS "--output-on-failure")
add_test(NAME pntr_app_test COMMAND pntr_app_test)

# Script
add_executable(pntr_app_script_test
    pntr_app_script_test.c
)
target_link_libraries(pntr_app_script_test PUBLIC
    pntr
    pntr_app
)
set_property(TARGET pntr_app_script_test PROPERTY C_STANDARD 11)
set_property(TARGET pntr_app_script_test PROPERTY C_STANDARD_REQUIRED TRUE)
if(MSVC)
    target_compile_options(pntr_app_script_test PRIVATE /W4 /WX)
else()
    target_compile_options(pntr_app_script_test PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wsign-conversion)
endif()

# The scripts are run from the source directory, and save their screenshots in the build directory.
set(scripts ${CMAKE_CURRENT_SOURCE_DIR})

add_test(NAME pntr_app_script_test
    COMMAND pntr_app_script_test --script=${scripts}/pntr_app_script_test.txt
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# A failing command makes the exit code non-zero.
add_test(NAME pntr_app_script_test_error
    COMMAND pntr_app_script_test --script=${scripts}/pntr_app_script_test_error.txt
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
set_tests_properties(pntr_app_script_test_error PROPERTIES WILL_FAIL TRUE)

# The replies, in order, with where each error is.
add_test(NAME pntr_app_script_test_replies
    COMMAND pntr_app_script_test --script=${scripts}/pntr_app_script_test_replies.txt
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
set_tests_properties(pntr_app_script_test_replies PROPERTIES PASS_REGULAR_EXPRESSION
    "^ok\nok hello world\nok 1\nok 64 32\nok\nok 3 4\nerror: [^\n]*pntr_app_script_test_replies.txt:8: still failing after 3 frames: frame is 4\nerror: [^\n]*pntr_app_script_test_replies.txt:9: unknown command \"assert\", see help\nerror: [^\n]*pntr_app_script_test_replies.txt:10: pixel is #e62937ff\nok\nerror: [^\n]*pntr_app_script_test_replies.txt:12: size is 64 32\nerror: [^\n]*pntr_app_script_test_replies.txt:13: unknown command \"assert\", see help\nok\nok\nerror: [^\n]*pntr_app_script_test_replies.txt:16: 2048 pixels differ\nerror: [^\n]*pntr_app_script_test_replies.txt:17: could not load pntr_app_script_test_missing.png\nerror: [^\n]*pntr_app_script_test_replies.txt:18: usage: arc <x> <y> <radius> <start> <end> <color> \\[thickness\\]\nerror: [^\n]*pntr_app_script_test_replies.txt:19: the file name needs a single %d, like frame%03d.png\nerror: [^\n]*pntr_app_script_test_recursive.txt:2: includes are nested too deeply\n(error: [^\n]*pntr_app_script_test_recursive.txt:2: a command in the included file failed\n)+error: [^\n]*pntr_app_script_test_replies.txt:20: a command in the included file failed\nerror: [^\n]*pntr_app_script_test_replies.txt:21: unknown command \"bogus\", see help\n$"
)

# With --fail-fast, nothing runs after the first failure.
add_test(NAME pntr_app_script_test_fail_fast
    COMMAND pntr_app_script_test --fail-fast --script=${scripts}/pntr_app_script_test_fail_fast.txt
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
set_tests_properties(pntr_app_script_test_fail_fast PROPERTIES PASS_REGULAR_EXPRESSION
    "^ok\nerror: [^\n]*pntr_app_script_test_fail_fast.txt:3: unknown command \"bogus\", see help\n$"
)
