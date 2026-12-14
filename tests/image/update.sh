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

# A fresh box on VERSION, whose update server offers NEW (empty: nothing;
# "unreachable": the server can't be reached). As systemd 262's, check-new
# exits with 1 when there's nothing new too; only an answer prints its JSON.
box() {
    rm -rf "$work/root"
    mkdir -p "$work/root/usr/lib" "$work/root/boot/EFI/Linux" "$work/root/sys/firmware/efi/efivars"
    echo "IMAGE_VERSION=$1" >"$work/root/usr/lib/os-release"
    cat >"$work/sysupdate" <<END
#!/bin/sh
echo "\$*" >>"$work/root/sysupdate.log"
case "\$1" in --definitions=*) shift ;; esac
case "\$1" in --json=*) shift ;; esac
[ "$2" = unreachable ] && { echo "Transfer failed: Could not connect to server" >&2; exit 1; }
if [ "\$1" = check-new ]; then
    [ -n "$2" ] && { echo '{"available":"$2"}'; exit 0; }
    echo '{"available":null}'
    exit 1
fi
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
fails() { ! "$@"; }

echo "== install"
box 0.1.0 0.2.0
helper install
check "a new version is installed" installed 0.2.0
check "  and the shell is told" has run/hearth/update-ready 0.2.0

box 0.1.0 ""
check "nothing new: the check succeeds" helper install
check "  is noted" test -s "$work/root/var/lib/hearth/last-check"
check "  installs nothing" test "$(grep -c '^update' "$work/root/sysupdate.log")" = 0
check "  and has nothing to tell" missing run/hearth/update-ready

box 0.2.0 0.3.0
mkdir -p "$work/root/var/lib/hearth"
echo 0.3.0 >"$work/root/var/lib/hearth/bad-versions"
helper install
check "a version that failed to boot isn't installed again" test "$(grep -c '^update' "$work/root/sysupdate.log")" = 0

echo "== paused, off, or from another server (the Updates page)"
box 0.1.0 0.2.0
mkdir -p "$work/root/var/lib/hearth"
echo "until $(($(date +%s) + 3600))" >"$work/root/var/lib/hearth/update-pause"
helper install
check "paused: nothing is checked or installed" missing sysupdate.log
echo "until $(($(date +%s) - 60))" >"$work/root/var/lib/hearth/update-pause"
helper install
check "a pause that's over: updates as usual" installed 0.2.0
check "  and the pause is forgotten" missing var/lib/hearth/update-pause
box 0.1.0 0.2.0
mkdir -p "$work/root/var/lib/hearth"
echo off >"$work/root/var/lib/hearth/update-pause"
helper install
check "off: nothing is checked or installed" missing sysupdate.log
check "  until turned back on" has var/lib/hearth/update-pause off
box 0.1.0 0.2.0
helper install
check "each check is noted for the page" test -s "$work/root/var/lib/hearth/last-check"
box 0.1.0 unreachable
check "an unreachable server: the check fails" fails helper install
check "  and isn't noted as a check" missing var/lib/hearth/last-check
check "  when checks started failing is noted" test -s "$work/root/var/lib/hearth/failing-since"
echo 1000 >"$work/root/var/lib/hearth/failing-since"
helper install || true
check "  and kept by later failures" has var/lib/hearth/failing-since 1000
box 0.1.0 0.2.0
mkdir -p "$work/root/var/lib/hearth"
echo 1000 >"$work/root/var/lib/hearth/failing-since"
helper install
check "a check that works: checks aren't failing" missing var/lib/hearth/failing-since
box 0.1.0 unreachable
mkdir -p "$work/root/var/lib/hearth"
echo 1000 >"$work/root/var/lib/hearth/failing-since"
echo off >"$work/root/var/lib/hearth/update-pause"
helper install
check "updates off: nor are they" missing var/lib/hearth/failing-since
box 0.1.0 0.2.0
mkdir -p "$work/root/var/lib/hearth"
mkdir -p "$work/root/usr/lib/sysupdate.d"
for file in "$repo"/src/image/mkosi.extra/usr/lib/sysupdate.d/*.transfer; do
    sed 's|@UPDATE_URL@|http://hearth.example/|' "$file" >"$work/root/usr/lib/sysupdate.d/$(basename "$file")"
done
echo "http://10.1.2.3:8765/" >"$work/root/var/lib/hearth/update-server"
helper install
check "another server: sysupdate gets its own transfer files" grep -q -- "--definitions=$work/root/run/hearth/sysupdate.d --json=short check-new" "$work/root/sysupdate.log"
check "  pointing there" test "$(grep -h '^Path=http' "$work/root/run/hearth/sysupdate.d"/*.transfer | sort -u)" = "Path=http://10.1.2.3:8765/"
check "  and nothing else changed" diff <(grep -hv '^Path=http' "$work/root/usr/lib/sysupdate.d"/*.transfer) \
    <(grep -hv '^Path=http' "$work/root/run/hearth/sysupdate.d"/*.transfer)
rm "$work/root/var/lib/hearth/update-server"
: >"$work/root/sysupdate.log"
helper install
check "Hearth's own server again: no transfer files of its own" grep -qx -- "--json=short check-new" "$work/root/sysupdate.log"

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
printf 'default hearth-installer_*\n' >"$work/root/boot/loader/loader.conf"
helper tidy-install
check "the stick's own default stays" has boot/loader/loader.conf "default hearth-installer_*"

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
