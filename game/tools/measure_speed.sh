#!/usr/bin/env bash
# How fast the packaged game is, in one place in each layer, against the speed budget in docs/production/technical-plan.md.
# Run tools/package.sh first. Anything after the name goes to the game, such as -nosound.
# With "path" first, it flies the same flight each time and says how evenly the picture came, at the 60 a second that players have.
# Put its table into the technical plan at the end of each build step.
# Usage: tools/measure_speed.sh [path] [more for the game]
set -euo pipefail
cd "$(dirname "$0")/.."
. tools/settings.sh
mkdir -p Saved/TestLogs
log=Saved/TestLogs/speed.log
if [ "${1:-}" = path ]; then
	shift
	limited film timeout -s TERM 180 "$GAME/Packaged/Linux/CabChase.sh" -windowed -ResX=1920 -ResY=1080 -unattended -nosound -stdout -FullStdOutLogOutput \
		-CabSaves="$GAME/Saved/SpeedTest" -CabScript="$GAME/tools/films/speed_path.txt" "$@" > "$log" 2>&1
	# The first line is the start, which does not count
	grep -ao "CabDebug: [0-9]* frames: .*" "$log" | awk 'NR > 1 { split("Traffic,Climb,Halo,Fall,Shade,Sump,Chase", n, ","); print n[NR - 1] ": " substr($0, 11) }'
	exit
fi
limited film timeout -s TERM 150 "$GAME/Packaged/Linux/CabChase.sh" -windowed -ResX=1920 -ResY=1080 -unattended -stdout -FullStdOutLogOutput \
	-CabSaves="$GAME/Saved/SpeedTest" -CabScript="$GAME/tools/films/speed.txt" -ExecCmds="t.MaxFPS 0" "$@" > "$log" 2>&1
# Every second line counts. The others are for getting there
grep -ao "CabDebug: [0-9]* frames: .*" "$log" | awk 'NR % 2 == 0 { split("Middles,Glassline,Halo,Shade,Sump", n, ","); print n[NR / 2] ": " substr($0, 11) }'
