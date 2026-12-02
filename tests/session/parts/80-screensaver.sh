# SPDX-License-Identifier: GPL-3.0-or-later
# The screensaver over apps, from labwc's word that nobody has pressed anything:
# after two seconds here, not minutes.

hearth-send test-screensaver-quick

tile 7
key Return
check "an SDL app is in front" window app_id:h-sdl state:active
sleep 4
check "  it keeps the screen on, so no screensaver" state_is screensaver False
key Home

tile 0
key Return
check "an app nobody uses" state_is running a-plain
check "  the screensaver covers it" state_is screensaver True
picture 80-screensaver
downs="$(grep -cx 'key 1000015' "$log")"
key Down
check "  any press ends it" state_is screensaver False
sleep 0.5
check "  and the app doesn't get that press" logged_times "key 1000015" "$downs"

hearth-send test-screensaver-normal
key Home
check "home again" state_is home True
