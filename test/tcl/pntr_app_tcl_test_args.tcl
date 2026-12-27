# Run with the arguments: "two words" --limit=0 --
assert {$argc == 3 && [llength $argv] == 3}
assert {[lindex $argv 0] eq "two words" && [lindex $argv 1] eq "--limit=0" && [lindex $argv 2] eq "--"}
assert {[string match *pntr_app_tcl_test_args.tcl $argv0]}
