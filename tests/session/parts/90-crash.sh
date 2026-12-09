# SPDX-License-Identifier: GPL-3.0-or-later
# The shell crashes. Last, so nothing after it depends on this.

# This session's shell only, and waits until it's gone. KILL leaves no core dump
# behind.
crash_shell() {
    local pid
    for pid in $(pgrep -x hearth-shell); do
        if grep -qzx "XDG_RUNTIME_DIR=$XDG_RUNTIME_DIR" "/proc/$pid/environ"; then
            kill -KILL "$pid"
            try 5 test ! -e "/proc/$pid"
        fi
    done
}

check "until here the shell never crashed" test "$(grep -c 'hearth-shell stopped' "$work/session.log")" = 0

tile 0
key Return
check "an app is open" window app_id:a-plain state:active
starts="$(grep -cx started "$log")"
crash_shell
check "the shell starts again after a crash" window app_id:hearth-shell
check "  the app is still open" window app_id:a-plain
check "  and the shell knows it" state_is running a-plain
key Home
check "  Home still works" state_is home True
check "  the app wasn't started again" logged_times started "$starts"

crash_shell
check "a second crash in a row: it starts again" hearth-send state
crash_shell
check "a third: a failure screen instead" window app_id:hearth-failure
check "  the session stays" test -S "$XDG_RUNTIME_DIR/$WAYLAND_DISPLAY"
key Return
check "OK starts the shell again" hearth-send state
check "  the failure screen has gone" no_window app_id:hearth-failure
