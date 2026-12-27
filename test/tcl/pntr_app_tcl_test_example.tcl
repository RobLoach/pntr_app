# Run by example/pntr_app_tcl.c, with: gold
assert {[size] eq "256 256" && [title] eq "pntr_app_tcl"}
assert pixel 0 0 black
fillcircle 128 128 64 [lindex $argv 0]
proc init {} { incr ::started }
set started 0
frame 2
assert {$started == 1}
assert pixel 128 128 gold

# The application's callbacks.
set calls {}
proc update {} { lappend ::calls update }
proc event {type args} { lappend ::calls "$type $args" }
key a
click 10 5 right
assert {$calls eq "{keydown a} update {keyup a} update {mouse 10 5} {mousedown right} update {mouseup right} update"}
proc update {} { return false }
frame
assert {[catch frame]}
