#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Tests the image's settings helper (src/image/.../usr/lib/hearth/settings) in a
# scratch folder standing in for the box, with stand-ins for systemctl, lsblk
# and the recovery helper, and a folder standing in for a mounted USB stick.

set -uo pipefail

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
helper="$repo/src/image/mkosi.extra/usr/lib/hearth/settings"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

passed=0
failed=0
check() {  # description, command...
    local what="$1"
    shift
    if "$@" >/dev/null 2>&1; then
        passed=$((passed + 1))
        echo "PASS  $what"
    else
        failed=$((failed + 1))
        echo "FAIL  $what"
    fi
}

box() {
    rm -rf "$work/root" "$work/usb"
    mkdir -p "$work/root/run" "$work/root/var/lib" "$work/usb"
    for tool in systemctl recovery; do
        printf '#!/bin/sh\necho "%s $*" >>"%s"\n' "$tool" "$work/root/calls.log" >"$work/$tool"
        chmod +x "$work/$tool"
    done
    printf '#!/bin/sh\nenv | grep -q HEARTH_FROM_SETTINGS=1 && echo "recovery $*" >>"%s"\n' \
        "$work/root/calls.log" >"$work/recovery"
}
helper() {
    HEARTH_ROOT="$work/root" HEARTH_SYSTEMCTL="$work/systemctl" HEARTH_RECOVERY="$work/recovery" \
        HEARTH_LSBLK="$work/lsblk" HEARTH_USB="$work/usb" "$helper" "$@"
}
refused() { ! helper "$@"; }
fails() { ! "$@"; }
has() { [[ -f "$work/root/$1" ]] && [[ "$(cat "$work/root/$1")" == "$2" ]]; }
missing() { [[ ! -e "$work/root/$1" ]]; }
called() { grep -qxF -- "$1" "$work/root/calls.log"; }
# The pause's end, in days from now, rounded.
paused_days() {
    local until
    until="$(sed -n 's/^until //p' "$work/root/var/lib/hearth/update-pause")"
    [[ -n "$until" ]] && (((until - $(date +%s) + 43200) / 86400 == $1))
}
key() {  # name: a new key pair in the scratch folder; prints the public key
    ssh-keygen -q -t ed25519 -N '' -C "$1" -f "$work/$1" >/dev/null
    cat "$work/$1.pub"
}

echo "== updates"
box
helper updates-pause-week
check "paused for a week" paused_days 7
helper updates-pause-month
check "paused for a month" paused_days 30
helper updates-off
check "off until turned back on" has var/lib/hearth/update-pause off
helper updates-on
check "on again" missing var/lib/hearth/update-pause
helper update-server http://10.0.2.2:8765/
check "another update server" has var/lib/hearth/update-server http://10.0.2.2:8765/
check "  only an address: not a word" refused update-server hello
check "  nor a file" refused update-server file:///etc/passwd
check "  nor a second line" refused update-server "$(printf 'http://a/\nPath=http://b/')"
# shellcheck disable=SC2016 # Shell words that must stay words.
check "  nor shell words" refused update-server 'http://a/$(reboot)'
check "  and a refused one changes nothing" has var/lib/hearth/update-server http://10.0.2.2:8765/
helper update-server-default
check "Hearth's own server again" missing var/lib/hearth/update-server
helper go-back
check "going back is the recovery helper's, which allows it for Settings" called "recovery previous"

echo "== reset"
box
helper factory-reset
check "a factory reset is asked of systemd" called "systemctl start systemd-factory-reset-request.service"

echo "== developer mode: SSH"
box
helper ssh-on
check "SSH on, now and at every start" called "systemctl enable --now sshd.service"
check "  for the page to show" has var/lib/hearth/developer-ssh on
helper ssh-off
check "SSH off" called "systemctl disable --now sshd.service"
check "  for the page to show" missing var/lib/hearth/developer-ssh

echo "== developer mode: SSH keys from a USB stick"
box
check "an empty stick has no keys" refused ssh-keys-find
check "  and says so" has run/hearth/ssh-keys-found.txt none
first="$(key first)"
second="$(key second)"
cp "$work/first.pub" "$work/usb/"
{
    echo "# a comment"
    echo "$second"
    echo "not a key at all"
    echo "$first"
} >"$work/usb/authorized_keys"
echo "secret" >"$work/usb/id_ed25519"
check "keys are found" helper ssh-keys-find
check "  each once, and only real ones" test "$(wc -l <"$work/root/run/hearth/ssh-keys-found")" = 2
check "  shown by fingerprint" grep -q "SHA256:.* first (ED25519)" "$work/root/run/hearth/ssh-keys-found.txt"
check "  not let in yet" missing root/.ssh/authorized_keys
check "adding lets them in" helper ssh-keys-add
check "  root's keys" test "$(sort "$work/root/root/.ssh/authorized_keys")" = "$(printf '%s\n%s\n' "$first" "$second" | sort)"
check "  only root may read them" test "$(stat -c %a "$work/root/root/.ssh/authorized_keys")" = 600
check "  listed for the page" test "$(wc -l <"$work/root/var/lib/hearth/ssh-keys.txt")" = 2
check "  and what was found is cleared" missing run/hearth/ssh-keys-found
helper ssh-keys-find
helper ssh-keys-add
check "adding the same keys again adds nothing" test "$(wc -l <"$work/root/root/.ssh/authorized_keys")" = 2
check "nothing found: nothing to add" refused ssh-keys-add
helper ssh-keys-find
helper ssh-keys-cancel
check "found keys can be left out instead" missing run/hearth/ssh-keys-found
check "  and their list too" missing run/hearth/ssh-keys-found.txt
helper ssh-keys-remove
check "removing lets no key in" missing root/.ssh/authorized_keys
check "  and the page's list is empty" missing var/lib/hearth/ssh-keys.txt
printf '#!/bin/sh\n' >"$work/lsblk"
chmod +x "$work/lsblk"
check "no stick: nothing found" fails env -u HEARTH_USB HEARTH_ROOT="$work/root" HEARTH_LSBLK="$work/lsblk" "$helper" ssh-keys-find
check "  and says so" has run/hearth/ssh-keys-found.txt no-stick

echo "== developer mode: more logs"
box
helper more-logs-on
check "more logs" has var/lib/hearth/more-logs on
helper more-logs-off
check "usual logs" missing var/lib/hearth/more-logs

echo "== anything else"
check "is refused" refused reboot
check "  as is nothing" refused

echo "== the services the pages start"
units="$repo/src/image/mkosi.extra/usr/lib/systemd/system"
# %I would unescape "-" to "/": updates-pause-week would reach the helper as
# updates/pause/week.
check "a change reaches the helper as named" grep -qx 'ExecStart=/usr/lib/hearth/settings %i' \
    "$units/hearth-settings@.service"
check "an update server's address is unescaped" grep -qx 'ExecStart=/usr/lib/hearth/settings update-server %I' \
    "$units/hearth-settings-server@.service"

echo
echo "$passed passed, $failed failed"
[[ $failed -eq 0 ]]
