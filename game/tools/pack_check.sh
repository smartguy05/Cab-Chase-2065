#!/bin/bash
# Starts the packaged game once with the two sample packs: the good one must change a number, and the
# broken one must be refused while the game goes on. The packs are taken away again afterwards.
# Package first with package.sh.
set -euo pipefail
GAME="$(cd "$(dirname "$0")/.." && pwd)"
samples="$GAME/Source/CabContent/Private/Tests/Data/Packs"
packs="$GAME/Packaged/Linux/CabChase/Packs"
log="$GAME/Saved/TestLogs/start_check.log"

for pack in faster_cabs broken_sample; do
	if [ -e "$packs/$pack" ]; then
		echo "There is already a pack called $pack beside the packaged game. Move it away first." >&2
		exit 2
	fi
done
trap 'rm -rf "$packs/faster_cabs" "$packs/broken_sample"; rmdir "$packs" 2>/dev/null || true' EXIT
mkdir -p "$packs"
cp -r "$samples/faster_cabs" "$samples/broken_sample" "$packs/"
# The debug menu's switches print what the game now uses. See CabDebugSwitches.h.
"$GAME/tools/start_check.sh" -CabShowTuning=flight.top_speed_kmh.base -CabShowPacks

bad=0
expect() { # WORDS_IN_THE_LOG
	grep -E "LogCab(Content|Debug)" "$log" | grep -qF "$1" || { echo "The game's log does not say: $1" >&2; bad=1; }
}
expect "The content is ready"
expect "faster_cabs changed what game had set: tuning  flight.top_speed_kmh.base is now 200"
expect "Broken sample was left out"
expect "CabDebug: tuning flight.top_speed_kmh.base = 200 from faster_cabs"
expect "CabDebug: pack faster_cabs 1.0 on"
expect "CabDebug: pack broken_sample 1.0 broken"
[ "$bad" = 0 ] && echo "The good pack changed a number, and the broken one was left out."
exit "$bad"
