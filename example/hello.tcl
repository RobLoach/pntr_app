# hello.tcl: pntr_app_tcl hello.tcl
proc init {} {
    size 160 80
}

# A face that keeps its eyes on the mouse, and is startled when it gets close.
proc update {} {
    lassign [mouse] mouseX mouseY
    clear skyblue
    fillcircle 80 42 30 gold
    foreach x {68 92} {
        set angle [expr {atan2($mouseY - 34, $mouseX - $x)}]
        fillcircle $x 34 8 white
        fillcircle [expr {round($x + 4 * cos($angle))}] [expr {round(34 + 4 * sin($angle))}] 4 black
    }
    if {hypot($mouseX - 80, $mouseY - 42) < 30} {
        fillcircle 80 56 5 black
    } else {
        arc 80 44 18 25 155 black 2
    }
    text 4 4 black "Hello!"
    cursor
}

# Move the mouse in a figure eight, and record it as a GIF that loops.
fps 30
recordstart hello.gif
for {set i 0} {$i < 60} {incr i} {
    set angle [expr {$i * acos(-1) / 30}]
    mouse [expr {round(80 + 70 * sin($angle))}] [expr {round(40 + 30 * sin(2 * $angle))}]
    frame
}
recordstop
