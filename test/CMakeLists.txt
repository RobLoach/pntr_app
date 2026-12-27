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

# TCL, last, as it's skipped without PNTR_APP_BUILD_TEST_TCL to save downloading pntr_tcl.
if (NOT PNTR_APP_BUILD_TEST_TCL)
    return()
endif()

find_package(pntr_tcl)
add_executable(pntr_app_tcl_test
    pntr_app_tcl_test.c
)
target_link_libraries(pntr_app_tcl_test PUBLIC
    pntr
    pntr_app
    pntr_tcl
)
set_property(TARGET pntr_app_tcl_test PROPERTY C_STANDARD 11)
set_property(TARGET pntr_app_tcl_test PROPERTY C_STANDARD_REQUIRED TRUE)
if(MSVC)
    target_compile_options(pntr_app_tcl_test PRIVATE /W4 /WX)
else()
    target_compile_options(pntr_app_tcl_test PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wsign-conversion)
endif()

# The scripts are copied to the build directory and run there, as the files they save and load
# are relative to them, so their screenshots don't end up in the source directory.
file(GLOB test_scripts RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/tcl/*.tcl)
foreach(script ${test_scripts})
    configure_file(${script} ${CMAKE_CURRENT_BINARY_DIR}/${script} COPYONLY)
endforeach()
set(scripts ${CMAKE_CURRENT_BINARY_DIR}/tcl)

add_test(NAME pntr_app_tcl_test
    COMMAND pntr_app_tcl_test --script=${scripts}/pntr_app_tcl_test.tcl
    WORKING_DIRECTORY ${scripts}
)

# The script stops at the first error, saying where it is, and the exit code is 1.
add_test(NAME pntr_app_tcl_test_error
    COMMAND pntr_app_tcl_test --script=${scripts}/pntr_app_tcl_test_error.tcl
    WORKING_DIRECTORY ${scripts}
)
set_tests_properties(pntr_app_tcl_test_error PROPERTIES WILL_FAIL TRUE)
add_test(NAME pntr_app_tcl_test_error_message
    COMMAND pntr_app_tcl_test --script=${scripts}/pntr_app_tcl_test_error.tcl
    WORKING_DIRECTORY ${scripts}
)
set_tests_properties(pntr_app_tcl_test_error_message PROPERTIES PASS_REGULAR_EXPRESSION
    "pntr_app_tcl_test_error.tcl:3: invalid command name \"bogus\"\n$"
)

# The arguments after -- are the script's $argv, and the application doesn't get them.
add_test(NAME pntr_app_tcl_test_args
    COMMAND pntr_app_tcl_test --script=${scripts}/pntr_app_tcl_test_args.tcl -- "two words" --limit=0 --
    WORKING_DIRECTORY ${scripts}
)

# Without --script, a .tcl file is the script, and the arguments after it are the script's too.
add_test(NAME pntr_app_tcl_test_script_args
    COMMAND pntr_app_tcl_test ${scripts}/pntr_app_tcl_test_args.tcl "two words" --limit=0 --
    WORKING_DIRECTORY ${scripts}
)

# What the commands say when they fail.
add_test(NAME pntr_app_tcl_test_errors
    COMMAND pntr_app_tcl_test --script=${scripts}/pntr_app_tcl_test_errors.tcl
    WORKING_DIRECTORY ${scripts}
)
set_tests_properties(pntr_app_tcl_test_errors PROPERTIES PASS_REGULAR_EXPRESSION
    "^still false after 3 frames\nstill failing after 3 frames: pixel 0 0 is #e62937ff, not white\ninvalid command name \"nothing\"\ncount can't be negative\nunknown key \"bogus\"\nunknown key \"f1x\"\nunknown key \"a\\+b\\+c\\+d\\+e\\+f\\+g\\+h\\+i\"\nunknown mouse button \"bogus\", use left, right, middle, x1 or x2\ngamepad index must be from 0 to 3\nwrong # args: should be \"gamepaddown button \\?index\\?\"\ncan't hold \"nothing\", use key, mouse or gamepad\nuse on or off, not \"maybe\"\ncouldn't load \"pntr_app_tcl_test_missing.sav\"\nthere's no key for \"\t\"\nwrong # args: should be \"arc x y radius start end color \\?thickness\\?\"\ntoo many nested evaluations \\(infinite loop\\?\\)\nfps must be positive\n60\nexpected a number from -1000000 to 1000000 but got \"60000000\"\n\na1/\n12\n$"
)

# exit can't be caught, so nothing runs after it, and its code is the exit code.
if(UNIX)
    add_test(NAME pntr_app_tcl_test_exit
        COMMAND sh -c "$<TARGET_FILE:pntr_app_tcl_test> --script=${scripts}/pntr_app_tcl_test_exit.tcl; test $? -eq 3"
        WORKING_DIRECTORY ${scripts}
    )
    set_tests_properties(pntr_app_tcl_test_exit PROPERTIES FAIL_REGULAR_EXPRESSION "reached")

    # A script that never ends stops at --limit.
    add_test(NAME pntr_app_tcl_test_limit
        COMMAND sh -c "printf 'while 1 {}\\n' | $<TARGET_FILE:pntr_app_tcl_test> --limit=1000"
        WORKING_DIRECTORY ${scripts}
    )
    set_tests_properties(pntr_app_tcl_test_limit PROPERTIES PASS_REGULAR_EXPRESSION "^error: stdin:1: command count limit exceeded\n$")

    # An application that stops partway through an input doesn't close with it held down.
    foreach(input "hold key a 10" "hold mouse left 10" "hold gamepad a 10" "drag 0 0 10 10 10")
        string(REPLACE " " "_" name "${input}")
        add_test(NAME pntr_app_tcl_test_stop_${name}
            COMMAND sh -c "printf 'stopat 3\\n${input}\\n' | $<TARGET_FILE:pntr_app_tcl_test>"
            WORKING_DIRECTORY ${scripts}
        )
        set_tests_properties(pntr_app_tcl_test_stop_${name} PROPERTIES PASS_REGULAR_EXPRESSION "Inputs released")
    endforeach()
    add_test(NAME pntr_app_tcl_test_stop_key
        COMMAND sh -c "printf 'stopat 1\\nkey a\\n' | $<TARGET_FILE:pntr_app_tcl_test>"
        WORKING_DIRECTORY ${scripts}
    )
    set_tests_properties(pntr_app_tcl_test_stop_key PROPERTIES PASS_REGULAR_EXPRESSION "Inputs released")
endif()

# Once the application closes, the script can still check it, but asking for more frames fails, and
# closing or exit doesn't hide an earlier failure.
if(UNIX)
    function(add_closed_test name input output)
        add_test(NAME pntr_app_tcl_test_closed_${name}
            COMMAND sh -c "printf 'stopat 1\\n${input}\\n' | $<TARGET_FILE:pntr_app_tcl_test> 2>/dev/null; echo \"exit $?\""
            WORKING_DIRECTORY ${scripts}
        )
        set_tests_properties(pntr_app_tcl_test_closed_${name} PROPERTIES PASS_REGULAR_EXPRESSION "^\n${output}\n$")
    endfunction()
    add_closed_test(last "frame 5" "1\nexit 0")
    add_closed_test(check "key a\\nassert {[frame 0] == 1}" "\n\nexit 0")
    add_closed_test(check_fails "frame\\nassert {[frame 0] == 2}" "1\nerror: stdin:3: .*\nexit 1")
    add_closed_test(frame "frame\\nframe" "1\nerror: stdin:3: the application closed\nexit 1")
    add_closed_test(key "frame\\nkey a" "1\nerror: stdin:3: the application closed\nexit 1")
    add_closed_test(until "until 5 {expr 0}" "error: stdin:2: the application closed\nexit 1")
    add_closed_test(failed_before "bogus\\nframe" "error: stdin:2: invalid command name \"bogus\"\n1\nexit 1")
    add_closed_test(exit "bogus\\nexit" "error: stdin:2: invalid command name \"bogus\"\nexit 1")
endif()

# Commands can come from stdin, each running once it's complete, and replying with a line: its
# result, or the error, without stopping.
if(UNIX)
    add_test(NAME pntr_app_tcl_test_stdin
        COMMAND sh -c "printf 'frame 2\\nproc twice {} {\\n    frame 2\\n}\\ntwice\\nbogus\\nset x [frame 0]\\n' | $<TARGET_FILE:pntr_app_tcl_test>"
        WORKING_DIRECTORY ${scripts}
    )
    set_tests_properties(pntr_app_tcl_test_stdin PROPERTIES PASS_REGULAR_EXPRESSION "^2\n\n4\nerror: stdin:6: invalid command name \"bogus\"\n4\n$")

    # A command that's unfinished when the input ends fails, saying what it's missing.
    add_test(NAME pntr_app_tcl_test_stdin_unfinished
        COMMAND sh -c "printf 'frame 2\\nproc f {} {\\n    frame\\n' | $<TARGET_FILE:pntr_app_tcl_test>; echo \"exit $?\""
        WORKING_DIRECTORY ${scripts}
    )
    set_tests_properties(pntr_app_tcl_test_stdin_unfinished PROPERTIES PASS_REGULAR_EXPRESSION "^2\nerror: stdin:2: missing close-brace\nexit 1\n$")

    # Each reply is one line, with newlines and backslashes escaped, and puts goes to stderr.
    add_test(NAME pntr_app_tcl_test_stdin_replies
        COMMAND sh -c "printf 'puts hello\\nset x \"a\\\\nb\\\\\\\\c\"\\nerror \"bad\\\\nthing\"\\n' | $<TARGET_FILE:pntr_app_tcl_test> 2>/dev/null"
        WORKING_DIRECTORY ${scripts}
    )
    set_tests_properties(pntr_app_tcl_test_stdin_replies PROPERTIES PASS_REGULAR_EXPRESSION "^\na\\\\nb\\\\\\\\c\nerror: stdin:3: bad\\\\nthing\n$")
endif()

# The example that runs any script, and the README's hello.tcl, which still draws the image it shows.
if (TARGET pntr_app_tcl)
    add_test(NAME pntr_app_tcl_example
        COMMAND pntr_app_tcl ${scripts}/pntr_app_tcl_test_example.tcl gold
        WORKING_DIRECTORY ${scripts}
    )

    set(hello ${CMAKE_CURRENT_BINARY_DIR}/hello)
    configure_file(${PROJECT_SOURCE_DIR}/example/hello.tcl ${hello}/hello.tcl COPYONLY)
    configure_file(${PROJECT_SOURCE_DIR}/example/hello.png ${hello}/expected.png COPYONLY)
    file(WRITE ${hello}/check.tcl "source hello.tcl\nassert image expected.png\n")
    add_test(NAME pntr_app_tcl_hello
        COMMAND pntr_app_tcl check.tcl
        WORKING_DIRECTORY ${hello}
    )
endif()

# Plays the example, with the script copied beside its resources, as it saves its screenshots there.
if (TARGET pntr_app_example_tcl)
    configure_file(${PROJECT_SOURCE_DIR}/example/pntr_app_example_tcl.tcl ${PROJECT_BINARY_DIR}/example/pntr_app_example_tcl.tcl COPYONLY)
    file(MAKE_DIRECTORY ${PROJECT_BINARY_DIR}/example/screenshots)
    add_test(NAME pntr_app_example_tcl
        COMMAND pntr_app_example_tcl pntr_app_example_tcl.tcl
        WORKING_DIRECTORY ${PROJECT_BINARY_DIR}/example
    )
endif()
