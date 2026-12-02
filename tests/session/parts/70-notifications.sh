# SPDX-License-Identifier: GPL-3.0-or-later
# A real app's notification, sent with notify-send over the test's own bus.

check "nothing new to start with" state_is unseen 0
DBUS_SESSION_BUS_ADDRESS="$HEARTH_TEST_BUS" notify-send "Test notice" "From a real app"
check "an app's notification reaches the bell" state_is unseen 1
picture 70-popup
tile 0
key Up
# The bell, wherever the status row's focus was left.
key Left
key Return
check "  it's in the list" state_is notifications True
picture 70-notifications
check "  and seen once the list is open" state_is unseen 0
key XF86Back
