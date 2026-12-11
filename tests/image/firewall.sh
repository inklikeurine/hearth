#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Tests the image's firewall (src/image/.../usr/lib/hearth/firewall.nft) with
# real packets: the box is a private network namespace with the firewall
# loaded, joined by a virtual cable to a second one standing in for everything
# else. The second one has a home-network address and a public one, so the same
# cable carries both. Each service's port is opened and closed by the command
# its unit's drop-in runs.

set -uo pipefail

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
extra="$repo/src/image/mkosi.extra"
ruleset="$extra/usr/lib/hearth/firewall.nft"
units="$extra/usr/lib/systemd/system"

# Runs again as root of its own user and network namespaces: no admin rights needed.
if [[ -z "${HEARTH_FIREWALL_TEST_NS:-}" ]]; then
    exec env HEARTH_FIREWALL_TEST_NS=1 unshare --map-root-user --net "$0" "$@"
fi

work="$(mktemp -d)"
pids=()
cleanup() {
    kill "${pids[@]}" 2>/dev/null
    rm -rf "$work"
}
trap cleanup EXIT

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
refused() { ! "$@"; }

# The rest of the world, in a namespace of its own, cabled to the box.
unshare --net sleep 600 &
world=$!
pids+=("$world")
sleep 0.2
outside() { nsenter --target "$world" --net "$@"; }

ip link set lo up
ip link add box type veth peer name world netns "$world"
ip address add 192.168.50.1/24 dev box
ip address add 203.0.113.1/24 dev box
ip address add fd50::1/64 dev box nodad
ip address add 2001:db8::1/64 dev box nodad
ip link set box up
outside ip link set lo up
outside ip address add 192.168.50.2/24 dev world
outside ip address add 203.0.113.2/24 dev world
outside ip address add fd50::2/64 dev world nodad
outside ip address add 2001:db8::2/64 dev world nodad
outside ip link set world up

# A listener that answers every TCP connection and every UDP message.
cat >"$work/listen.py" <<'EOF'
import socket, sys
kind, host, port = sys.argv[1], sys.argv[2], int(sys.argv[3])
family = socket.AF_INET6 if ":" in host else socket.AF_INET
s = socket.socket(family, socket.SOCK_STREAM if kind == "tcp" else socket.SOCK_DGRAM)
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
if family == socket.AF_INET6:
    s.setsockopt(socket.IPPROTO_IPV6, socket.IPV6_V6ONLY, 1)
s.bind((host, port))
if kind == "tcp":
    s.listen()
    while True:
        c, _ = s.accept()
        c.close()
while True:
    data, peer = s.recvfrom(100)
    s.sendto(data, peer)
EOF
# Succeeds if something at HOST:PORT answers within a second.
cat >"$work/ask.py" <<'EOF'
import socket, sys
kind, host, port = sys.argv[1], sys.argv[2], int(sys.argv[3])
family = socket.AF_INET6 if ":" in host else socket.AF_INET
s = socket.socket(family, socket.SOCK_STREAM if kind == "tcp" else socket.SOCK_DGRAM)
s.settimeout(1)
if kind == "tcp":
    s.connect((host, port))
else:
    s.sendto(b"hello", (host, port))
    s.recvfrom(100)
EOF
listen() {  # tcp|udp, address, port: on the box
    python3 -I "$work/listen.py" "$@" &
    pids+=("$!")
}
listen_outside() {
    # Not through outside(): the listener must be the process that's stopped.
    nsenter --target "$world" --net python3 -I "$work/listen.py" "$@" &
    pids+=("$!")
}
from_home() { outside python3 -I "$work/ask.py" "$1" 192.168.50.1 "$2"; }
from_internet() { outside python3 -I "$work/ask.py" "$1" 203.0.113.1 "$2"; }
from_home6() { outside python3 -I "$work/ask.py" "$1" fd50::1 "$2"; }
from_internet6() { outside python3 -I "$work/ask.py" "$1" 2001:db8::1 "$2"; }

# The command a unit's drop-in runs on start or stop, run as written.
hook() {  # unit, ExecStartPost|ExecStopPost
    local line
    line="$(sed -n "s/^$2=-\{0,1\}//p" "$units/$1.service.d/hearth.conf")"
    [[ -n "$line" ]] && eval "$line"
}

for spec in "tcp 0.0.0.0 22" "tcp :: 22" "udp 0.0.0.0 5353" "udp :: 5353" "tcp 0.0.0.0 1714" "udp 0.0.0.0 53" \
    "tcp 127.0.0.1 8080"; do
    # shellcheck disable=SC2086 # The spec is three words on purpose.
    listen $spec
done
listen_outside tcp 0.0.0.0 8000
sleep 0.5

echo "== before the firewall: everything answers"
check "SSH answers the home network" from_home tcp 22
check "SSH answers the internet" from_internet tcp 22

echo "== the firewall loaded, nothing running"
check "the ruleset loads" nft -f "$ruleset"
check "  and loads again over itself" nft -f "$ruleset"
check "SSH doesn't answer the home network" refused from_home tcp 22
check "  nor the internet" refused from_internet tcp 22
check "mDNS doesn't answer the home network" refused from_home udp 5353
check "phone pairing's port doesn't answer the home network" refused from_home tcp 1714
check "DNS doesn't answer the home network: the filter is for this box only" refused from_home udp 53
check "the box reaches itself" python3 -I "$work/ask.py" tcp 127.0.0.1 8080
check "the box reaches the internet and hears back" python3 -I "$work/ask.py" tcp 203.0.113.2 8000

echo "== SSH started (Developer mode)"
check "its drop-in opens port 22" hook sshd ExecStartPost
check "SSH answers the home network" from_home tcp 22
check "  over IPv6 too" from_home6 tcp 22
check "SSH doesn't answer the internet" refused from_internet tcp 22
check "  nor over IPv6" refused from_internet6 tcp 22
check "mDNS still doesn't answer" refused from_home udp 5353
check "starting it twice is fine" hook sshd ExecStartPost

echo "== SSH stopped"
check "its drop-in closes port 22" hook sshd ExecStopPost
check "SSH doesn't answer the home network" refused from_home tcp 22

echo "== mDNS running"
check "its drop-in opens port 5353" hook avahi-daemon ExecStartPost
check "mDNS answers the home network" from_home udp 5353
check "  over IPv6 too" from_home6 udp 5353
check "mDNS doesn't answer the internet" refused from_internet udp 5353
check "  nor over IPv6" refused from_internet6 udp 5353
check "SSH still doesn't answer" refused from_home tcp 22
check "its drop-in closes port 5353 when it stops" hook avahi-daemon ExecStopPost
check "mDNS doesn't answer the home network then" refused from_home udp 5353

echo "== SSH's settings"
check "SSH takes keys only" grep -q "^ExecStart=/usr/sbin/sshd -D -o PasswordAuthentication=no -o KbdInteractiveAuthentication=no -o GSSAPIAuthentication=no " \
    "$units/sshd.service.d/hearth.conf"

echo
echo "$passed passed, $failed failed"
[[ $failed -eq 0 ]]
