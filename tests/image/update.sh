#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Tests the image's update helper (src/image/.../usr/lib/hearth/update) in a
# scratch folder standing in for the box, with a stand-in for systemd-sysupdate.

set -uo pipefail

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
helper="$repo/src/image/mkosi.extra/usr/lib/hearth/update"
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

# A fresh box on VERSION, whose update server offers NEW (empty: nothing).
box() {
    rm -rf "$work/root"
    mkdir -p "$work/root/usr/lib" "$work/root/boot/EFI/Linux" "$work/root/sys/firmware/efi/efivars"
    echo "IMAGE_VERSION=$1" >"$work/root/usr/lib/os-release"
    cat >"$work/sysupdate" <<END
#!/bin/sh
echo "\$*" >>"$work/root/sysupdate.log"
[ "\$1" = check-new ] && [ -n "$2" ] && echo "$2"
exit 0
END
    chmod +x "$work/sysupdate"
}
helper() {
    HEARTH_ROOT="$work/root" HEARTH_SYSUPDATE="$work/sysupdate" HEARTH_BOOT=/boot HEARTH_WAIT=1 \
        "$helper" "$@"
}
has() { [[ -f "$work/root/$1" ]] && [[ "$(cat "$work/root/$1")" == "$2" ]]; }
missing() { [[ ! -e "$work/root/$1" ]]; }
installed() { grep -qx "update $1" "$work/root/sysupdate.log"; }

echo "== install"
box 0.1.0 0.2.0
helper install
check "a new version is installed" installed 0.2.0
check "  and the shell is told" has run/hearth/update-ready 0.2.0

box 0.1.0 ""
helper install
check "nothing new: nothing installed" test "$(grep -c '^update' "$work/root/sysupdate.log")" = 0
check "  and nothing to tell" missing run/hearth/update-ready

box 0.2.0 0.3.0
mkdir -p "$work/root/var/lib/hearth"
echo 0.3.0 >"$work/root/var/lib/hearth/bad-versions"
helper install
check "a version that failed to boot isn't installed again" test "$(grep -c '^update' "$work/root/sysupdate.log")" = 0

echo "== after-boot"
box 0.2.0 ""
touch "$work/root/boot/EFI/Linux/hearth_0.2.0.efi" "$work/root/boot/EFI/Linux/hearth_0.3.0+0-3.efi"
helper after-boot
check "a rolled-back version is remembered" has var/lib/hearth/bad-versions 0.3.0
check "  and the shell can say so" has var/lib/hearth/rolled-back 0.3.0
rm "$work/root/var/lib/hearth/rolled-back"
helper after-boot
check "  once" has var/lib/hearth/bad-versions 0.3.0
check "  and said once" missing var/lib/hearth/rolled-back

box 0.2.0 ""
touch "$work/root/boot/EFI/Linux/hearth_0.1.0+0-3.efi" "$work/root/boot/EFI/Linux/hearth_0.3.0+2-1.efi"
helper after-boot
check "an older version, or one with tries left, isn't a rollback" missing var/lib/hearth/bad-versions

echo "== tidy-install"
box 0.1.0 ""
mkdir -p "$work/root/boot/hearth" "$work/root/boot/loader/entries"
touch "$work/root/boot/hearth/hearth_0.1.0.efi"
printf 'uki /hearth/hearth_0.1.0.efi\n' >"$work/root/boot/loader/entries/hearth-commit_1.0.1.0.conf"
printf '#timeout 3\ndefault hearth-*\n' >"$work/root/boot/loader/loader.conf"
helper tidy-install
check "the installer's boot file moves where updates look" test -f "$work/root/boot/EFI/Linux/hearth_0.1.0.efi"
check "  its own entry goes" missing boot/hearth
check "  and so does its entry file" missing boot/loader/entries/hearth-commit_1.0.1.0.conf
check "  and its default, which updates never match" has boot/loader/loader.conf "#timeout 3"
helper tidy-install
check "  a second time changes nothing" test -f "$work/root/boot/EFI/Linux/hearth_0.1.0.efi"

box 0.1.0 ""
mkdir -p "$work/root/boot/loader"
printf 'default hearth_*@installer\n' >"$work/root/boot/loader/loader.conf"
helper tidy-install
check "the stick's own default stays" has boot/loader/loader.conf "default hearth_*@installer"

echo "== wait-home"
box 0.2.0 ""
mkdir -p "$work/root/run/hearth"
touch "$work/root/run/hearth/home-shown"
check "the home screen showed: a good boot" helper wait-home
rm "$work/root/run/hearth/home-shown"
check "no home screen, but not on trial: still good" helper wait-home
touch "$work/root/sys/firmware/efi/efivars/LoaderBootCountPath-4a67b082-0a4c-41cf-b6c7-440b29bb8c4f"
check "no home screen on trial: a failed boot" bash -c "! HEARTH_ROOT='$work/root' HEARTH_WAIT=1 '$helper' wait-home"

echo "$passed passed, $failed failed"
((failed == 0))
