#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Runs a test program in a labwc with no screen, on Qt's Wayland platform, and
# exits with the program's exit code. Qt's offscreen platform gets OpenGL only
# through an X display, so without a desktop to borrow the QML tests can't draw.
# The test has its own runtime folder, so it never reaches the desktop it runs on.
#   tests/qml/in-labwc.sh PROGRAM [ARGUMENTS...]

set -uo pipefail

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/runtime" "$work/labwc"
chmod 700 "$work/runtime"

# labwc runs its startup command without a shell, so the test goes in a script.
# Its $? and $LABWC_PID are the inner script's, so they stay unexpanded here.
# shellcheck disable=SC2016
{
    echo '#!/usr/bin/env bash'
    printf '%q ' "$@"
    printf '>%q 2>&1\n' "$work/output"
    printf 'echo $? >%q\n' "$work/status"
    echo 'kill "$LABWC_PID"'
} >"$work/inside"
chmod +x "$work/inside"

env -u DISPLAY -u WAYLAND_DISPLAY XDG_RUNTIME_DIR="$work/runtime" QT_QPA_PLATFORM=wayland \
    WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_LIBINPUT_NO_DEVICES=1 \
    labwc -C "$work/labwc" -s "$work/inside" >"$work/labwc.log" 2>&1

[[ -f "$work/output" ]] && cat "$work/output"
if [[ ! -f "$work/status" ]]; then
    echo "in-labwc.sh: labwc ended before the test did:" >&2
    cat "$work/labwc.log" >&2
    exit 1
fi
exit "$(<"$work/status")"
