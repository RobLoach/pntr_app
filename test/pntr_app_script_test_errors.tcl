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
check {click 1 2 bogus}
check {gamepad a 9}
check {hold nothing a 2}
check {cheat ABC 1 maybe}
check {load pntr_app_script_test_missing.sav}
check {type "\t"}
check {arc 1 2}
check {source pntr_app_script_test_recursive.tcl}
puts [frame 0]
