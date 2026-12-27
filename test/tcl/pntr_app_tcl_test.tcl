# The script for pntr_app_tcl_test.c, which checks what it did.

# No arguments, without --.
assert {$argc == 0 && $argv eq ""}

# Input
frame 3
key a
key shift+down
type "Hi 2"
click 10 5 right
wheel -1
gamepad start 1
keydown b
frame
keyup b
frame
hold key c 5
assert {[typed] eq "aHi 2bc"}
hold gamepad x 3 2
drag 0 0 20 10 4

# Waiting: already true, and true after 4 more frames.
until 10 {assert {[typed] eq "aHi 2bc"}}
until 10 {expr {[frame 0] == 41}}

# Time
seconds 0.5
fps 30
seconds 1

# Events
drop "some folder/file.txt"
cheat ABC 2
cheat DEF 3 off
cheatreset
reset
clipboard "hello world"
assert {[clipboard] eq "hello world"}
assert {[title] eq "pntr_app_tcl_test"}
save pntr_app_tcl_test.sav
load pntr_app_tcl_test.sav
# A save that can't be written fails, as does loading a file that isn't a save.
assert {[catch {save missing/pntr_app_tcl_test.sav} message] && $message eq {couldn't save "missing/pntr_app_tcl_test.sav"}}
assert {[catch {load pntr_app_tcl_test_exit.tcl} message] && $message eq {couldn't load "pntr_app_tcl_test_exit.tcl"}}

# expr's random numbers are the application's, so seed and srand() both set them.
seed 1234
set first [expr {rand()}]
assert {$first >= 0 && $first < 1 && $first != rand()}
assert {srand(1234) == $first}
assert {srand(-5) != $first}
seed -5
assert {rand() == srand(-5)}
seed 1234
# The next one is checked by pntr_app_tcl_test.c.
assert {rand() == $first}

# Key names ignore case.
keydown ENTER
keyup Enter

# Screen
size 32 16
frame
screenshot pntr_app_tcl_test.png
screenshot pntr_app_tcl_test_2x.png 2
assert pixel 0 0 #e62937
assert image pntr_app_tcl_test.png
assert {[size] eq "32 16"}
lassign [mouse] x y
assert {$x == 20 && $y == 10}
assert {[fps] == 30}
record pntr_app_tcl_test_%02d.png 3
assert {[catch {record bad_%d.png abc} message] && $message eq {expected integer but got "abc"}}
assert {[catch {record bad_%d.png -1} message] && $message eq "frames can't be negative"}

# A name ending in .gif records one animated GIF, which at 30 frames per second has every
# frame, and plays for as long as the frames took: 6 of them are 20 hundredths of a second.
record pntr_app_tcl_test.gif 6
assert {[gif pntr_app_tcl_test.gif] eq "32 16 6 20"}

# recordstart and recordstop record across other commands, replacing the file.
recordstart pntr_app_tcl_test.GIF
frame
key f2
recordstop
assert {[gif pntr_app_tcl_test.GIF] eq "32 16 3 10"}
assert {[catch {record pntr_app_tcl_test.gif abc} message] && $message eq {expected integer but got "abc"}}
puts [ascii 16]

# Drawing, on a larger screen
size 64 32
image pntr_app_tcl_test.png 0 0
rect 0 0 32 16 white
fillrect 2 2 4 4 green
line 0 15 31 15 blue 2
circle 26 8 3 yellow
fillcircle 26 8 1 orange
text 8 4 white Hi
pixel 34 3 yellow
arc 48 20 8 0 180 purple
polyline pink 2 40 2 60 2 60 10
cursor

# A hidden mouse cursor isn't drawn.
assert {[mouseshown] == 1}
assert {[showmouse 0] == 1 && [mouseshown] == 0}
lassign [mouse] x y
set under [pixel $x $y]
cursor red
assert {[pixel $x $y] eq $under}
showmouse 1
assert pixel 3 3 green
assert pixel 34 3 yellow
assert pixel 48 27 purple
assert pixel 60 6 pink
screenshot pntr_app_tcl_test_draw.png

# Sound: a sound that isn't looping plays until the end of the frame after it starts.
assert {[sounds] == 0}
beep
frame
assert {[sounds] == 1}
frame
assert {[sounds] == 0}
beep loop
frame 2
assert {[sounds] == 1}
assert {[hush] eq ""}
assert {[sounds] == 0 && [soundsplayed] == 2}

# Modifiers on their own are held for as long as any other key.
key alt
hold key ctrl+alt 3

# Scripts
source pntr_app_tcl_test_source.tcl
assert {[frame 0] == 126}
puts [format "done after %d frames" [frame 0]]
exit

# Nothing runs after exit.
frame 100
