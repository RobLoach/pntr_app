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

add_test(NAME pntr_app_headless_test
    COMMAND pntr_app_headless_test --script=${CMAKE_CURRENT_SOURCE_DIR}/pntr_app_headless_test.txt
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# A failing command makes the exit code non-zero.
add_test(NAME pntr_app_headless_test_error
    COMMAND pntr_app_headless_test --script=${CMAKE_CURRENT_SOURCE_DIR}/pntr_app_headless_test_error.txt
)
set_tests_properties(pntr_app_headless_test_error PROPERTIES WILL_FAIL TRUE)
