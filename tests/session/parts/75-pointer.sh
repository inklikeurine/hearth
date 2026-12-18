# SPDX-License-Identifier: GPL-3.0-or-later
# The mouse pointer, which an air-mouse remote has: hidden once nobody has used
# anything for three seconds, and again after the mouse moves. labwc keeps the
# key that hides it, so no app gets it. Whether labwc stops drawing the pointer
# can't be seen here.

keys() { grep -c '^key ' "$log"; }
more_hides() { (($(state pointerHides) > $1)); }

tile 0
key Return
check "an app is in front" window app_id:a-plain state:active
before="$(keys)"
hides="$(state pointerHides)"
check "the pointer hides when nobody uses anything" more_hides "$hides"
check "  the app doesn't get the key that hides it" test "$(keys)" = "$before"
hides="$(state pointerHides)"
sleep 1
wlrctl pointer move 200 200
check "  it hides again after the mouse moves" more_hides "$hides"
hides="$(state pointerHides)"
sleep 4
check "  and only once for each time" test "$(state pointerHides)" = "$hides"
key Home
