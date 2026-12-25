#!/bin/bash
# Runs the packaged game once at 1920 x 1080 or less with a limit on the frame rate, without a window on
# the screen. It notes how busy the graphics card is every 3 seconds, and stops if the card had a problem
# since the computer started. Give the game's own options at the end.
#
# Usage: run_capped.sh NAME FPS SECONDS [game options]
# NAME: for this run's log and notes, in the folder CAB_OUT, normally Saved/Capped.
# FPS: 62 for busy, 56 for drop and 45 for split keep a Radeon desktop card near or under 70% use.
#
# Exit codes: the game's own, 4 or 5 beside a build (see settings.sh), or 9 for the graphics card.
set -uo pipefail
. "$(dirname "$0")/settings.sh"

if [ $# -lt 3 ]; then
	echo "Usage: run_capped.sh NAME FPS SECONDS [game options]" >&2
	exit 2
fi
name="$1" fps="$2" seconds="$3"
shift 3
out="${CAB_OUT:-$SCENE/Saved/Capped}"
mkdir -p "$out"

# The first card that says how busy it is. Only AMD's driver has this file.
card=''
for file in /sys/class/drm/card*/device/gpu_busy_percent; do
	[ -r "$file" ] && card="$file" && break
done
use() { [ -n "$card" ] && timeout 2 cat "$card"; }
# In its first minute the computer reports the error that made it restart, so that minute does not count.
since="$(date -d "$(uptime -s) 60 seconds" '+%F %T')"
problems() { journalctl -k -b 0 --since "$since" --no-pager | grep -cE 'device lost|Recovery Failed|Hardware Error|ring .*timeout'; }

if [ "$(problems)" != 0 ] || { [ -n "$card" ] && [ -z "$(use)" ]; }; then
	echo "The graphics card had a problem since the computer started. Restart it first." >&2
	exit 9
fi

: > "$out/$name.use"
# Of two options with the same name, Unreal takes the first.
limited "cap-$name" timeout -s TERM $((seconds + 90)) "$SCENE/Packaged/Linux/CabEngineTest.sh" \
	"$@" -RenderOffscreen -windowed -unattended -nosound -stdout -ResX=1920 -ResY=1080 -Seconds="$seconds" \
	"-ExecCmds=t.MaxFPS $fps" > "$out/$name.log" 2>&1 &
game=$!
while kill -0 "$game" 2>/dev/null; do
	sleep 3
	use >> "$out/$name.use"
done
wait "$game"
code=$?

grep -hE 'Not starting|Stopped, because|CabTest (settings|result|late|frames|window|warning|recording)' "$out/$name.log" | cut -c1-330 | tail -9
sort -n "$out/$name.use" | awk '{ a[NR] = $1 } END { if (NR) print "Graphics card use: middle " a[int((NR + 1) / 2)] "%, most " a[NR] "%" }'
echo "$name: exit code $code"
if [ "$(problems)" != 0 ]; then
	echo "The graphics card had a problem during this run. Run nothing more." >&2
	exit 9
fi
exit "$code"
