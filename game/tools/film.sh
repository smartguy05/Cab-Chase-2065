#!/bin/bash
# Plays a script of debug commands in the real game, with the graphics card, and keeps its pictures.
# Build first with build.sh. The words of a script are in README.md, under Debug menu.
#
# Usage: film.sh SCRIPT [OPTIONS FOR THE GAME...]    Pictures go to Saved/Shots.
# FILM_S: the most seconds it may take, 90 if not given.
#
# Exit codes: 0 if it ran to its end without an error, 1 if not, 3 for too little memory, 4 or 5 beside a build.
set -euo pipefail
. "$(dirname "$0")/settings.sh"

script="$(realpath "$1")"
shift
log="$GAME/Saved/TestLogs/film.log"
mkdir -p "$(dirname "$log")"
code=0
limited film timeout -s TERM "${FILM_S:-90}" "$UNREAL/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -game -windowed -ResX=1280 -ResY=720 \
	-unattended -nosplash -nosound -stdout -FullStdOutLogOutput -CabScript="$script" "$@" > "$log" 2>&1 || code=$?
case "$code" in 3 | 4 | 5) grep -aE '^(Not starting|Only |Stopped)' "$log" >&2 || true; exit "$code" ;; esac
grep -aE 'CabDebug: |LogCab.*(Error|Warning)|Crash [0-9]' "$log" | sed 's/^\[[^]]*\]\[[^]]*\]//' || true
[ "$code" -eq 0 ] && ! grep -aqE 'LogCab.*Error' "$log" && grep -aq 'CabDebug: script: quit' "$log" || { echo "It did not run to its end properly. Exit code $code. See ${log#"$GAME/"}" >&2; exit 1; }
