#!/bin/bash
# usage: session.sh <image-dump-dir> <usb-sysfs-dev> <fes-write args...>
#   e.g. session.sh ./img.dump /sys/bus/usb/devices/1-3 verify 0x400 ./img.dump/boot-resource.fex
# Waits for the robot's next power-on, enters FES (RAM only) after the 10 s the PMU needs, then runs
# fes-write. Everything has to finish inside the 180 s the robot stays on without a running Linux.
set -u
D=$1; dev=$2; shift 2
P=$(dirname "$(readlink -f "$0")")
U=$(mktemp); trap 'rm -f "$U"' EXIT
cp "$D/u-boot.fex" "$U"
printf '\x10' | dd of="$U" bs=1 seek=$((0xe0)) conv=notrunc status=none   # work mode: USB product
for i in $(seq 1 700); do [ -e "$dev/idVendor" ] || break; sleep 0.3; done; echo "off at $(date +%T)"
for i in $(seq 1 700); do [ "$(cat "$dev/speed" 2>/dev/null)" = 12 ] && [ "$(cat "$dev/idProduct" 2>/dev/null)" = efe8 ] && break; sleep 0.3; done
T0=$(date +%s); echo "FEL on at $(date +%T)"
sleep 10
timeout -k 2s 60s "$P/fes-enter" "$D/fes1.fex" "$U" "$D/sunxi.fex" "$D/config.fex" "$D/board.fex" || { echo "enter failed"; exit 1; }
for i in $(seq 1 300); do [ "$(cat "$dev/speed" 2>/dev/null)" = 480 ] && break; sleep 0.1; done
[ "$(cat "$dev/speed" 2>/dev/null)" = 480 ] || { echo "no FES device"; exit 1; }
echo "FES at +$(( $(date +%s) - T0 ))s"; sleep 0.5
timeout -k 2s 150s "$P/fes-write" "$@"; rc=$?
echo "write rc=$rc at +$(( $(date +%s) - T0 ))s"; exit $rc
