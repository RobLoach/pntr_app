# Plays the example with pntr_app_example_tcl, saving screenshots and a GIF to screenshots/.
#
#     mkdir -p screenshots
#     ./pntr_app_example_tcl --script=pntr_app_example_tcl.tcl

frame 30
assert {[size] eq "256 144"}
screenshot screenshots/start.png 2

# Walk right, then jump.
hold key right 40
key space
frame 8
screenshot screenshots/jump.png 2

# Confetti from clicks, and a big pop.
click 60 40
click 190 50 right
frame 15
screenshot screenshots/confetti.png 2

# Drag sparkles across the sky, recording them as a GIF.
recordstart screenshots/sparkles.gif
drag 30 70 220 40 30
frame 20
recordstop

# Hide the help, and show where the mouse is.
key h
frame 5
cursor
screenshot screenshots/cursor.png 2
