# A code that the system can't return is refused.
assert {[catch {exit 256} message] && $message eq "exit code must be from 0 to 255"}
assert {[catch {exit -1}]}

# exit stops the script, even within catch.
catch {exit 3}
puts reached
