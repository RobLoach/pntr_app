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

# The files a script saves and loads are beside it, wherever it's run from.
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/paths/paths.tcl "screenshot paths.png\nsave paths.sav\nload paths.sav\n")
add_test(NAME pntr_app_tcl_test_paths
    COMMAND ${CMAKE_COMMAND} -E chdir ${CMAKE_CURRENT_BINARY_DIR} $<TARGET_FILE:pntr_app_tcl_test> paths/paths.tcl
)
add_test(NAME pntr_app_tcl_test_paths_saved
    COMMAND ${CMAKE_COMMAND} -E md5sum paths.png paths.sav
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/paths
)
set_tests_properties(pntr_app_tcl_test_paths_saved PROPERTIES DEPENDS pntr_app_tcl_test_paths)

# What the commands say when they fail.
add_test(NAME pntr_app_tcl_test_errors
    COMMAND pntr_app_tcl_test --script=${scripts}/pntr_app_tcl_test_errors.tcl
    WORKING_DIRECTORY ${scripts}
)
set_tests_properties(pntr_app_tcl_test_errors PROPERTIES PASS_REGULAR_EXPRESSION
    "^still false after 3 frames\nstill failing after 3 frames: pixel 0 0 is #e62937ff, not white\ninvalid command name \"nothing\"\ncount can't be negative\nunknown key \"bogus\"\nunknown key \"f1x\"\nunknown key \"a\\+b\\+c\\+d\\+e\\+f\\+g\\+h\\+i\"\nunknown mouse button \"bogus\", use left, right, middle, x1 or x2\ngamepad index must be from 0 to 3\nwrong # args: should be \"gamepaddown button \\?index\\?\"\ncan't hold \"nothing\", use key, mouse or gamepad\nuse on or off, not \"maybe\"\ncouldn't load \"pntr_app_tcl_test_missing.sav\"\nthere's no key for \"\t\"\nwrong # args: should be \"arc x y radius start end color \\?thickness\\?\"\ntoo many nested evaluations \\(infinite loop\\?\\)\nfps must be positive\n60\nexpected a number from -1000000 to 1000000 but got \"60000000\"\n\na1/\n12\nnot recording\ncan't record to \"pntr_app_tcl_test_errors\\.png\", use a \\.gif\nwrong # args: should be \"recordstart file\"\nalready recording\n$"
)

# An error is logged as it is, rather than formatted, and whole, however long it is.
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/error_message.tcl "error \"100% done, %s [string repeat abcdefghij 40]!\"\n")
add_test(NAME pntr_app_tcl_test_error_logged COMMAND pntr_app_tcl_test --script=error_message.tcl WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
set_tests_properties(pntr_app_tcl_test_error_logged PROPERTIES PASS_REGULAR_EXPRESSION "error_message.tcl:1: 100% done, %s (abcdefghij)+!\n")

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

    # An error is on its line in stdin, even in a procedure from an earlier command, or in the file it's in.
    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/stdin_source.tcl "proc sourced {} {\n    nope\n}\n")
    add_test(NAME pntr_app_tcl_test_stdin_lines
        COMMAND sh -c "printf 'proc f {} {\\n    oops\\n}\\nf\\nsource stdin_source.tcl\\nsourced\\n' | $<TARGET_FILE:pntr_app_tcl_test>"
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    )
    set_tests_properties(pntr_app_tcl_test_stdin_lines PROPERTIES PASS_REGULAR_EXPRESSION "^\nerror: stdin:2: invalid command name \"oops\"\n\nerror: stdin_source.tcl:2: invalid command name \"nope\"\n$")

    # A line longer than the buffer is run whole, and counted as one line.
    add_test(NAME pntr_app_tcl_test_stdin_long_line
        COMMAND sh -c "printf 'string length %05000d\\nnope\\n' 0 | $<TARGET_FILE:pntr_app_tcl_test>"
        WORKING_DIRECTORY ${scripts}
    )
    set_tests_properties(pntr_app_tcl_test_stdin_long_line PROPERTIES PASS_REGULAR_EXPRESSION "^5000\nerror: stdin:2: invalid command name \"nope\"\n$")

    # The mouse stays inside the screen after any command that resizes it.
    add_test(NAME pntr_app_tcl_test_stdin_resize
        COMMAND sh -c "printf 'size 100 50\\nscale 2\\nmouse 150 80\\ncrop 0 0 10 10\\nmouse\\nmouse 50 50\\n' | $<TARGET_FILE:pntr_app_tcl_test>"
        WORKING_DIRECTORY ${scripts}
    )
    set_tests_properties(pntr_app_tcl_test_stdin_resize PROPERTIES PASS_REGULAR_EXPRESSION "^100 50\n\n150 80\n\n9 9\n9 9\n$")

    # Each reply is one line, with newlines and backslashes escaped, and puts goes to stderr.
    add_test(NAME pntr_app_tcl_test_stdin_replies
        COMMAND sh -c "printf 'puts hello\\nset x \"a\\\\nb\\\\\\\\c\"\\nerror \"bad\\\\nthing\"\\n' | $<TARGET_FILE:pntr_app_tcl_test> 2>/dev/null"
        WORKING_DIRECTORY ${scripts}
    )
    set_tests_properties(pntr_app_tcl_test_stdin_replies PROPERTIES PASS_REGULAR_EXPRESSION "^\na\\\\nb\\\\\\\\c\nerror: stdin:3: bad\\\\nthing\n$")
endif()

# The example that runs any script, and the README's hello.tcl, which still records the GIF it shows.
if (TARGET pntr_app_tcl)
    add_test(NAME pntr_app_tcl_example
        COMMAND pntr_app_tcl ${scripts}/pntr_app_tcl_test_example.tcl gold
        WORKING_DIRECTORY ${scripts}
    )

    # An error in the script's close fails, even after exit.
    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/close.tcl "proc close {} {assert 0}\nframe\nexit\n")
    add_test(NAME pntr_app_tcl_close COMMAND pntr_app_tcl ${CMAKE_CURRENT_BINARY_DIR}/close.tcl)
    set_tests_properties(pntr_app_tcl_close PROPERTIES WILL_FAIL TRUE)

    # An error in update is logged whole too, and a script's extension can be in any case.
    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/LONG.TCL "proc update {} {error \"100% done, %s [string repeat abcdefghij 90]!\"}\nframe\n")
    add_test(NAME pntr_app_tcl_long_error COMMAND pntr_app_tcl LONG.TCL WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    set_tests_properties(pntr_app_tcl_long_error PROPERTIES PASS_REGULAR_EXPRESSION "LONG.TCL:1: 100% done, %s (abcdefghij)+!\n")

    # exit in the script's update stops the script that ran the frame, from a file or stdin.
    if(UNIX)
        file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/exit_update.tcl "proc update {} {exit 4}\ncatch {frame}\nputs reached\n")
        add_test(NAME pntr_app_tcl_exit_update
            COMMAND sh -c "$<TARGET_FILE:pntr_app_tcl> exit_update.tcl 2>&1; echo \"exit $?\"; $<TARGET_FILE:pntr_app_tcl> < exit_update.tcl 2>&1; echo \"exit $?\""
            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        )
        set_tests_properties(pntr_app_tcl_exit_update PROPERTIES PASS_REGULAR_EXPRESSION "^exit 4\n\nexit 4\n$")

        # close has the same --limit as the rest of the script.
        file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/close_limit.tcl "proc close {} {while {[incr i] < 1000} {}}\nframe\nexit\n")
        add_test(NAME pntr_app_tcl_close_limit
            COMMAND sh -c "$<TARGET_FILE:pntr_app_tcl> --limit=100 close_limit.tcl 2>&1; echo \"exit $?\"; $<TARGET_FILE:pntr_app_tcl> close_limit.tcl 2>&1; echo \"exit $?\""
            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        )
        set_tests_properties(pntr_app_tcl_close_limit PROPERTIES PASS_REGULAR_EXPRESSION "^close_limit.tcl:1: command count limit exceeded\nexit 1\nexit 0\n$")

        # An error in update stops the script too, even when it's caught, or it ran out of commands.
        file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/fail_update.tcl "proc update {} {nope}\ncatch {frame}\nputs reached\n")
        file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/fail_limit.tcl "proc update {} {while 1 {}}\ncatch {frame}\nputs reached\n")
        add_test(NAME pntr_app_tcl_fail_update
            COMMAND sh -c "$<TARGET_FILE:pntr_app_tcl> fail_update.tcl 2>&1; echo \"exit $?\"; $<TARGET_FILE:pntr_app_tcl> --limit=100 fail_limit.tcl 2>&1; echo \"exit $?\""
            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        )
        set_tests_properties(pntr_app_tcl_fail_update PROPERTIES PASS_REGULAR_EXPRESSION "^fail_update.tcl:1: invalid command name \"nope\"\nexit 1\nfail_limit.tcl:1: command count limit exceeded\nexit 1\n$")
    endif()

    set(hello ${CMAKE_CURRENT_BINARY_DIR}/hello)
    configure_file(${PROJECT_SOURCE_DIR}/example/hello.tcl ${hello}/hello.tcl COPYONLY)
    add_test(NAME pntr_app_tcl_hello
        COMMAND pntr_app_tcl hello.tcl
        WORKING_DIRECTORY ${hello}
    )
    add_test(NAME pntr_app_tcl_hello_gif
        COMMAND ${CMAKE_COMMAND} -E compare_files ${hello}/hello.gif ${PROJECT_SOURCE_DIR}/example/hello.gif
    )
    set_tests_properties(pntr_app_tcl_hello_gif PROPERTIES DEPENDS pntr_app_tcl_hello)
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
