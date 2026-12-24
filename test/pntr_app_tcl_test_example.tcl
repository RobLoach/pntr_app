# Run by example/pntr_app_tcl.c, with: gold
assert {[size] eq "256 256" && [title] eq "pntr_app_tcl"}
assert pixel 0 0 black
fillcircle 128 128 64 [lindex $argv 0]
frame 2
assert pixel 128 128 gold
