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

# Headless
add_executable(pntr_app_headless_test
    pntr_app_headless_test.c
)
target_link_libraries(pntr_app_headless_test PUBLIC
    pntr
    pntr_app
)
set_property(TARGET pntr_app_headless_test PROPERTY C_STANDARD 11)
set_property(TARGET pntr_app_headless_test PROPERTY C_STANDARD_REQUIRED TRUE)
if(MSVC)
    target_compile_options(pntr_app_headless_test PRIVATE /W4 /WX)
else()
    target_compile_options(pntr_app_headless_test PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wsign-conversion)
endif()

# The scripts run from the build directory, where the screenshots are saved.
file(GLOB headless_scripts RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} pntr_app_headless_test*.txt)
foreach(script ${headless_scripts})
    configure_file(${script} ${CMAKE_CURRENT_BINARY_DIR}/${script} COPYONLY)
endforeach()

add_test(NAME pntr_app_headless_test
    COMMAND pntr_app_headless_test --script=pntr_app_headless_test.txt
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# A failing command makes the exit code non-zero.
add_test(NAME pntr_app_headless_test_error
    COMMAND pntr_app_headless_test --script=pntr_app_headless_test_error.txt
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
set_tests_properties(pntr_app_headless_test_error PROPERTIES WILL_FAIL TRUE)

# The replies, in order.
add_test(NAME pntr_app_headless_test_replies
    COMMAND pntr_app_headless_test --script=pntr_app_headless_test_replies.txt
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
set_tests_properties(pntr_app_headless_test_replies PROPERTIES PASS_REGULAR_EXPRESSION
    "^ok\nok hello world\nok 1\nok 64 32\nok\nok 3 4\nerror: pixel is #e62937ff\nok\nerror: size is 64 32\nerror: unknown assertion, use image, pixel, mouse, size, fps or frame\nok\nok\nerror: 2048 pixels differ\nerror: could not load the image, or it's a different size\nerror: usage: arc <x> <y> <radius> <start> <end> <color> \\[thickness\\]\nerror: the file name needs a single %d, like frame%03d.png\nerror: includes are nested too deeply\n(error: a command in the included file failed\n)+error: unknown command\n$"
)
