#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Tests the image's recovery helper (src/image/.../usr/lib/hearth/recovery) in a
# scratch folder standing in for the box, with stand-ins for systemctl,
# journalctl, lsblk, mount and umount.

set -uo pipefail

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
helper="$repo/src/image/mkosi.extra/usr/lib/hearth/recovery"
updater="$repo/src/image/mkosi.extra/usr/lib/hearth/update"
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

counting="sys/firmware/efi/efivars/LoaderBootCountPath-4a67b082-0a4c-41cf-b6c7-440b29bb8c4f"

# A box on VERSION, started with the kernel command line CMDLINE.
box() {
    rm -rf "$work/root"
    mkdir -p "$work/root/usr/lib" "$work/root/boot/EFI/Linux" "$work/root/proc" "$work/root/run/hearth" \
        "$work/root/sys/firmware/efi/efivars" "$work/root/etc" "$work/root/usr/share/hearth/recovery"
    echo "IMAGE_VERSION=$1" >"$work/root/usr/lib/os-release"
    echo "usrhash=abc ${2:-}" >"$work/root/proc/cmdline"
    cp "$repo/src/image/mkosi.extra/usr/share/hearth/recovery/50-hearth-recovery.rules" "$work/root/usr/share/hearth/recovery/"
    printf 'root:x:0:0::/root:/bin/bash\nhearth:x:1000:1000::/home/hearth:/bin/bash\n' >"$work/root/etc/passwd"
    printf '#!/bin/sh\necho "$*" >>"%s"\n' "$work/root/systemctl.log" >"$work/systemctl"
    chmod +x "$work/systemctl"
}
helper() {
    HEARTH_ROOT="$work/root" HEARTH_BOOT=/boot HEARTH_SYSTEMCTL="$work/systemctl" \
        HEARTH_JOURNALCTL="$work/journalctl" HEARTH_LSBLK="$work/lsblk" \
        HEARTH_MOUNT="$work/mount" HEARTH_UMOUNT="$work/umount" "$helper" "$@"
}
refused() { ! helper "$@"; }
has() { [[ -f "$work/root/$1" ]] && [[ "$(cat "$work/root/$1")" == "$2" ]]; }
missing() { [[ ! -e "$work/root/$1" ]]; }
menu_open() { [[ -e "$work/root/run/hearth-recovery" && -e "$work/root/etc/polkit-1/rules.d/50-hearth-recovery.rules" ]]; }
menu_closed() { [[ ! -e "$work/root/run/hearth-recovery" && ! -e "$work/root/etc/polkit-1/rules.d/50-hearth-recovery.rules" ]]; }
failed_starts() { echo "$1" >"$work/root/var/lib/hearth/failed-starts"; }

echo "== at-boot: counting failed starts"
box 0.2.0
helper at-boot
check "each start is counted until Hearth shows" has var/lib/hearth/failed-starts 1
check "  and starts as usual" menu_closed
failed_starts 2
helper at-boot
check "the third start still starts as usual" menu_closed
check "  counted" has var/lib/hearth/failed-starts 3
helper at-boot
check "after three that never showed Hearth: the recovery menu" menu_open
check "  saying why" has run/hearth-recovery "3 starts in a row didn't reach the home screen"
helper started
check "the menu showing starts the count again" missing var/lib/hearth/failed-starts
helper at-boot
check "  so the next start is as usual" menu_closed
check "  and the menu's rights are gone" missing etc/polkit-1/rules.d/50-hearth-recovery.rules

box 0.3.0
mkdir -p "$work/root/var/lib/hearth"
failed_starts 3
touch "$work/root/$counting"
helper at-boot
check "a start on trial isn't counted: systemd-boot goes back a version itself" menu_closed
check "  and the count stays" has var/lib/hearth/failed-starts 3

box 0.2.0
mkdir -p "$work/root/var/lib/hearth"
failed_starts junk
helper at-boot
check "an unreadable count starts again from 1" has var/lib/hearth/failed-starts 1

echo "== at-boot: the boot menu's Recovery entry"
box 0.2.0 hearth.recovery
helper at-boot
check "Recovery chosen at the boot menu opens the menu" menu_open
check "  saying why" has run/hearth-recovery "chosen at the boot menu"
box 0.2.0 hearth.recoveryx
helper at-boot
check "only the exact word counts" menu_closed

echo "== at-boot: the version to go back to"
box 0.2.0 hearth.recovery
touch "$work/root/boot/EFI/Linux/hearth_0.1.0.efi" "$work/root/boot/EFI/Linux/hearth_0.2.0+1-1.efi"
helper at-boot
check "the older version is offered" has run/hearth/previous-version 0.1.0
box 0.2.0 hearth.recovery
touch "$work/root/boot/EFI/Linux/hearth_0.2.0.efi" "$work/root/boot/EFI/Linux/hearth_0.3.0+0-2.efi"
helper at-boot
check "a newer one isn't" has run/hearth/previous-version ""
box 0.3.0 hearth.recovery
mkdir -p "$work/root/var/lib/hearth"
echo 0.2.0 >"$work/root/var/lib/hearth/bad-versions"
touch "$work/root/boot/EFI/Linux/hearth_0.2.0+0-2.efi" "$work/root/boot/EFI/Linux/hearth_0.3.0.efi"
helper at-boot
check "nor one that failed to boot" has run/hearth/previous-version ""
box 0.2.0
touch "$work/root/boot/EFI/Linux/hearth_0.1.0.efi" "$work/root/boot/EFI/Linux/hearth_0.2.0.efi"
helper at-boot
check "on every start, for the Updates page too" has run/hearth/previous-version 0.1.0

echo "== at-boot: safe mode"
box 0.2.0
mkdir -p "$work/root/var/lib/hearth"
echo 1 >"$work/root/var/lib/hearth/safe-next"
helper at-boot
check "safe mode chosen for this start" test -e "$work/root/run/hearth/safe-mode"
check "  once" missing var/lib/hearth/safe-next

echo "== the menu's choices"
box 0.2.0
check "previous: refused outside the menu" refused previous
check "safe-mode: refused outside the menu" refused safe-mode
check "factory-reset: refused outside the menu" refused factory-reset
check "diagnostics: refused outside the menu" refused diagnostics
touch "$work/root/boot/EFI/Linux/hearth_0.1.0.efi" "$work/root/boot/EFI/Linux/hearth_0.2.0.efi"
check "previous: allowed for Settings' helper" env HEARTH_FROM_SETTINGS=1 \
    HEARTH_ROOT="$work/root" HEARTH_BOOT=/boot HEARTH_SYSTEMCTL="$work/systemctl" "$helper" previous
check "  which goes back as the menu does" test -e "$work/root/boot/EFI/Linux/hearth_0.2.0+0.efi"

box 0.2.0 hearth.recovery
touch "$work/root/boot/EFI/Linux/hearth_0.1.0.efi" "$work/root/boot/EFI/Linux/hearth_0.2.0+1-2.efi"
helper at-boot
check "previous" helper previous
check "  leaves this version no tries, so systemd-boot starts the one before" test -e "$work/root/boot/EFI/Linux/hearth_0.2.0+0.efi"
check "  only once" test "$(find "$work/root/boot/EFI/Linux" -name 'hearth_0.2.0*' | wc -l)" = 1
check "  and updates skip it" has var/lib/hearth/bad-versions 0.2.0
echo "IMAGE_VERSION=0.1.0" >"$work/root/usr/lib/os-release"
HEARTH_ROOT="$work/root" HEARTH_BOOT=/boot "$updater" after-boot >/dev/null
check "  with no 'failed to boot' message on the version before" missing var/lib/hearth/rolled-back
rm "$work/root/var/lib/hearth/bad-versions"
HEARTH_ROOT="$work/root" HEARTH_BOOT=/boot "$updater" after-boot >/dev/null
check "  nor after a factory reset empties the bad list" missing var/lib/hearth/rolled-back

box 0.1.0 hearth.recovery
touch "$work/root/boot/EFI/Linux/hearth_0.1.0.efi"
helper at-boot
check "previous with nothing to go back to fails" refused previous
check "  and changes nothing" test -e "$work/root/boot/EFI/Linux/hearth_0.1.0.efi"

box 0.2.0 hearth.recovery
helper at-boot
helper safe-mode
check "safe-mode: chosen for the next start" has var/lib/hearth/safe-next 1
helper factory-reset
check "factory-reset: asks systemd to erase the data partition at the next start" \
    grep -qx "start systemd-factory-reset-request.service" "$work/root/systemctl.log"

echo "== diagnostics"
box 0.2.0 hearth.recovery
helper at-boot
mkdir -p "$work/root/etc/NetworkManager/system-connections" "$work/root/sys/class/dmi/id" "$work/usb"
printf '[connection]\nid=Smith Family\n[wifi]\nssid=Smith Family 5G\n' >"$work/root/etc/NetworkManager/system-connections/home.nmconnection"
echo "alice:x:1001:1001::/home/alice:/bin/bash" >>"$work/root/etc/passwd"
echo "CZC1234XYZ" >"$work/root/sys/class/dmi/id/product_serial"
echo "0123456789abcdef0123456789abcdef" >"$work/root/etc/machine-id"
cat >"$work/journalctl" <<'END'
#!/bin/bash
# Boot 0 and -1 exist; -1 never showed Hearth's first screen.
case "$*" in
*"-b -1 -q -n 1"* | *"-b 0"*) ;;
*"-b -1"*hearth-recovery-started*) exit 0 ;;
*"-n 1"*) exit 1 ;;
esac
cat <<LOG
Dec 10 04:53:35 box NetworkManager: connected to 'Smith Family 5G' as alice
Dec 10 04:53:36 box kernel: eth0 aa:bb:cc:dd:ee:0f 192.168.1.23 fe80::1c2b:3cff:fe4d:5e6f 2001:db8:85a3:0:0:8a2e:370:7334 prefix 2001:db8::/32
Dec 10 04:53:37 box kernel: serial CZC1234XYZ machine 0123456789abcdef0123456789abcdef
Dec 10 04:53:38 box hearth-shell: QQmlEngine::load done
LOG
END
chmod +x "$work/journalctl"
HEARTH_USB="$work/usb" helper diagnostics >/dev/null 2>&1
out="$(find "$work/usb" -mindepth 1 -maxdepth 1 -type d -name 'hearth-diagnostics-*')"
check "diagnostics go to the stick in a folder of their own" test -n "$out"
check "  and the menu is told its name" has run/hearth/diagnostics "$(basename "$out")"
check "  with versions, hardware and this start's log" test -s "$out/versions.txt" -a -s "$out/hardware.txt" -a -s "$out/log-this-start.txt"
check "  and the last start that failed" test -s "$out/log-last-failed-start.txt"
for secret in "Smith Family" alice CZC1234XYZ 0123456789abcdef 192.168.1.23 aa:bb:cc:dd:ee:0f fe80::1c2b 2001:db8; do
    check "  without '$secret'" bash -c "! grep -rqF -- '$secret' '$out'"
done
check "  but with the times, the built-in user and code names left alone" \
    bash -c "grep -qF '04:53:35 box' '$out/log-this-start.txt' && grep -qF 'hearth-shell: QQmlEngine::load' '$out/log-this-start.txt'"
check "  and nothing left behind on the box" missing run/hearth-diagnostics

# A stand-in for lsblk -Pnpo NAME,PKNAME,TRAN,FSTYPE: one drive or partition a
# line, as "NAME PKNAME TRAN FSTYPE", with - for an empty column. lsblk gives
# TRAN only on a whole drive's row.
drives() {
    {
        echo '#!/bin/sh'
        echo "cat <<'LSBLK'"
        for row in "$@"; do
            read -r name parent tran fs <<<"$row"
            printf 'NAME="%s" PKNAME="%s" TRAN="%s" FSTYPE="%s"\n' \
                "${name/#-/}" "${parent/#-/}" "${tran/#-/}" "${fs/#-/}"
        done
        echo 'LSBLK'
    } >"$work/lsblk"
    chmod +x "$work/lsblk"
}
# mount and umount note what they were given.
# shellcheck disable=SC2016 # The stand-ins' own $1.
{
    printf '#!/bin/sh\necho "$1" >"%s"\n' "$work/mounted" >"$work/mount"
    printf '#!/bin/sh\necho "$1" >"%s"\n' "$work/unmounted" >"$work/umount"
}
chmod +x "$work/mount" "$work/umount"
stick() { [[ "$(cat "$work/mounted")" == "$1" ]] && compgen -G "$work/root/run/hearth-usb/hearth-diagnostics-*"; }

drives "/dev/vda - virtio -" "/dev/vda1 /dev/vda - ext4" "/dev/sda - usb -" "/dev/sda1 /dev/sda - vfat"
check "a stick with partitions: diagnostics go to its partition" helper diagnostics
check "  /dev/sda1, with the files on it" stick /dev/sda1
check "  unmounted after" grep -qx "$work/root/run/hearth-usb" "$work/unmounted"
rm -rf "$work/root/run/hearth-usb" "$work/mounted"
drives "/dev/vda - virtio -" "/dev/vda1 /dev/vda - ext4" "/dev/sdb - usb exfat"
check "a stick with no partitions: diagnostics go to the stick itself" helper diagnostics
check "  /dev/sdb, with the files on it" stick /dev/sdb

drives "/dev/vda - virtio -" "/dev/vda1 /dev/vda - ext4" "/dev/sda - usb -" "/dev/sda1 /dev/sda - -"
check "no USB stick with a file system: diagnostics fail" refused diagnostics
check "  and the menu is told why" has run/hearth/diagnostics no-stick
drives "/dev/vda - virtio -" "/dev/vda1 /dev/vda - ext4"
check "no USB stick: diagnostics fail" refused diagnostics
check "  and the menu is told why" has run/hearth/diagnostics no-stick

echo "$passed passed, $failed failed"
((failed == 0))
