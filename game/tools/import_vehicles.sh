#!/bin/bash
# Brings the models of tools/vehicles into Content/Vehicles, and the landmarks of tools/middles into Content/Places. Anything already there is replaced.
# Usage: import_vehicles.sh [NAME...]    Such as hackney or quay. Without a name, all of them, which takes 10 minutes.
# With paint for a name, only the paint of the cabs that are already in, after a change of that material.
# Run it again after a model changes, then commit Content/Vehicles, which goes to Git LFS.
#
# Exit codes: 0 if every vehicle came in, 1 if not, 3 for too little memory, 4 or 5 beside a build.
set -euo pipefail
. "$(dirname "$0")/settings.sh"

log="$GAME/Saved/TestLogs/import_vehicles.log"
export CAB_VEHICLES="$*"
mkdir -p "$(dirname "$log")"
code=0
limited generate "$UNREAL/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$GAME/tools/import_vehicles.py" \
	-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -AllowCommandletRendering -nosplash -nosound -abslog="$log" > "$log.out" 2>&1 || code=$?
case "$code" in 3 | 4 | 5) grep -aE '^(Not starting|Only |Stopped)' "$log.out" >&2 || true; exit "$code" ;; esac
grep -a 'CabImport' "$log" | sed 's/.*CabImport/CabImport/' || true
grep -aq 'CabImport: all done' "$log" || { echo "Not every vehicle came in. See ${log#"$GAME/"}" >&2; exit 1; }
du -sh "$GAME/Content/Vehicles"
