#!/bin/bash
# Starts the packaged game once without a window or the graphics card, and closes it again.
# It shows that the game starts and opens its first map, not that anything can be seen.
# Extra options go to the game.
set -euo pipefail
. "$(dirname "$0")/settings.sh"

log="$GAME/Saved/TestLogs/start_check.log"
mkdir -p "$(dirname "$log")"
code=0
limited start timeout -s TERM 120 "$GAME/Packaged/Linux/CabChase.sh" -nullrhi -nosound -unattended -stdout -FullStdOutLogOutput \
	-ExecCmds=quit "$@" > "$log" 2>&1 || code=$?
if [ "$code" -ne 0 ]; then
	tail -5 "$log" >&2
	echo "The game did not start and close properly. Exit code $code." >&2
	exit "$code"
fi
if ! grep -q 'LogLoad: Took .* seconds to LoadMap' "$log"; then
	echo "The game started but did not open its first map." >&2
	exit 1
fi
# Our own errors, such as a file that was not packaged
if grep -aE 'LogCab[A-Za-z]*: Error|LogTemp: Error: LogCab' "$log" >&2; then
	echo "The game started, but something of ours is missing or broken." >&2
	exit 1
fi
echo "The packaged game started, opened its first map and closed."
