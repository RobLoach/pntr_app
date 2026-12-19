# Prints what each failing command says.
proc check {script} {
    catch $script message
    puts $message
}
check {until 3 {expr {[frame 0] == 99}}}
check {until 3 {assert pixel 0 0 white}}
check {until 3 nothing}
check {frame -1}
check {key bogus}
check {key f1x}
check {key a+b+c+d+e+f+g+h+i}
check {click 1 2 bogus}
check {gamepad a 9}
check {gamepaddown}
check {hold nothing a 2}
check {cheat ABC 1 maybe}
check {load pntr_app_tcl_test_missing.sav}
check {type "\t"}
check {seed abc}
check {seed 18446744073709551616}
check {seed --1}
check {arc 1 2}
check {source pntr_app_tcl_test_recursive.tcl}

# A bad fps is refused without changing it, seconds stops at the frame limit, and type holds
# shift for symbols, which the test application records as the key, like 1 for !.
check {fps 0}
puts [fps]
check {seconds 1000000}
check {type "a!?"}
puts [typed]
puts [frame 0]
