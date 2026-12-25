#!/bin/bash
# Runs the automatic tests whose names contain FILTER, without a window or the graphics card.
# Build first with build.sh.
#
# Usage: test.sh FILTER
# FILTER: such as CabChase.Project for one module. CabChase alone runs every test.
#
# Exit codes: 0 if every test passed, 1 if one failed or none ran, 3 for too little memory,
# 4 or 5 beside a build (see the engine test's settings.sh).
set -euo pipefail
. "$(dirname "$0")/settings.sh"

if [ $# -ne 1 ] || [ -z "$1" ]; then
	echo "Usage: test.sh FILTER, such as CabChase.Project" >&2
	exit 2
fi
log="$GAME/Saved/TestLogs/${1//[^A-Za-z0-9._-]/_}.log"
mkdir -p "$(dirname "$log")"
code=0
limited test "$UNREAL/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -ExecCmds="Automation RunTests $1; Quit" \
	-unattended -nullrhi -nosplash -nosound -stdout -log > "$log" 2>&1 || code=$?
case "$code" in
3 | 4 | 5)
	grep -E '^(Not starting|Only |Stopped)' "$log" >&2 || true
	exit "$code"
	;;
esac
echo "Log: ${log#"$GAME/"}"
"$GAME/tools/read_results.sh" "$log" "$code"
