#!/bin/bash
# Brings what the city is dressed with into Content/City: pieces of walls, litter, billboards, graffiti, and the materials of walls and ground.
# Usage: import_city.sh [looks] [board_paint] [boards] [PIECE...]    Without a word, everything, which takes some minutes. looks is only the materials, board_paint only that of billboards.
# share gives all pieces of tools/city_kit the same paints. It also runs by itself after any of them.
# Run tools/city_look/pictures.py first after a change of a billboard or its words. Commit Content/City afterwards. It goes to Git LFS.
#
# Exit codes: 0 if everything came in, 1 if not, 3 for too little memory, 4 or 5 beside a build.
set -euo pipefail
. "$(dirname "$0")/settings.sh"

log="$GAME/Saved/TestLogs/import_city.log"
export CAB_CITY="$*" CAB_AS_LIBRARY=1
mkdir -p "$(dirname "$log")"
code=0
limited generate "$UNREAL/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$GAME/tools/import_city.py" \
	-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -AllowCommandletRendering -nosplash -nosound -abslog="$log" > "$log.out" 2>&1 || code=$?
case "$code" in 3 | 4 | 5) grep -aE '^(Not starting|Only |Stopped)' "$log.out" >&2 || true; exit "$code" ;; esac
grep -a 'CabImport' "$log" | sed 's/.*CabImport/CabImport/' || true
! grep -a 'Failed to compile Material\|\.usf.*error\|Material.*rror:' "$log" | head -20 | grep . >&2 || { echo "A material does not work" >&2; exit 1; }
grep -aq 'CabImport: all done' "$log" || { echo "Not everything came in. See ${log#"$GAME/"}" >&2; exit 1; }
du -sh "$GAME/Content/City"
