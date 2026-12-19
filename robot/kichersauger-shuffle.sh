#!/bin/sh
# Runs on the robot (busybox sh). The firmware always plays <id>.ogg, so this
# points <id>.ogg at a random <id>-<n>.ogg: on every status change (start,
# pause, return, dock, so the next announcement differs) and every `seconds`
# while the robot is out and about. Docked or idle it leaves the files alone.
# A symlink swap writes almost nothing, which spares the robot's flash.
#
#   kichersauger-shuffle.sh [dir] [seconds]     seconds = 0 shuffles once, always
set -u

dir="${1:-/data/personalized_voice/KICHER}"
interval="${2:-60}"
poll=10
api="http://127.0.0.1/api/v2/robot/state/attributes"

# Valetudo's status: cleaning, returning, moving, manual_control, docked, idle, ...
status() {
  { wget -qO- "$api" 2>/dev/null || curl -s "$api"; } \
    | grep -o '"__class":"StatusStateAttribute"[^]]*' \
    | grep -o '"value":"[a-z_]*"' | head -n 1 | cut -d'"' -f4
}

shuffle() {
  for first in "$dir"/*-1.ogg; do
    [ -e "$first" ] || continue
    id=$(basename "$first" -1.ogg)
    set -- "$dir/$id"-*.ogg
    n=$(( $(od -An -N2 -tu2 /dev/urandom) % $# + 1 ))
    eval pick=\${$n}
    ln -sf "$(basename "$pick")" "$dir/.$id.tmp" && mv -f "$dir/.$id.tmp" "$dir/$id.ogg"
  done
}

if [ "$interval" -eq 0 ]; then
  shuffle
  exit 0
fi

last=""
elapsed=0
while :; do
  now=$(status)
  if [ -n "$now" ] && [ "$now" != "$last" ]; then
    shuffle
    elapsed=0
  else
    case "$now" in
      cleaning | returning | moving | manual_control)
        elapsed=$((elapsed + poll))
        if [ "$elapsed" -ge "$interval" ]; then
          shuffle
          elapsed=0
        fi
        ;;
    esac
  fi
  last=$now
  sleep "$poll"
done
