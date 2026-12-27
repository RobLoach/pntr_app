# hello.tcl: pntr_app_tcl hello.tcl
proc init {} {
    size 160 80
    set ::x 0
}

proc update {} {
    global x
    incr x
    clear skyblue
    fillcircle $x 40 24 gold
    fillcircle [expr {$x - 8}] 34 3 black
    fillcircle [expr {$x + 8}] 34 3 black
    arc $x 40 13 25 155 black 2
    text 76 36 black "Hello!"
}

frame 40
screenshot hello.png
