#!/bin/bash
set -e
cd "$(dirname "$0")"
for job in "$@"; do
 /snap/blender/current/blender -t 12 -b --factory-startup -P "$repo/tools/vehicles/run_build.py" -- "$PWD/build.py" "$PWD" "$repo" "$job" > "${TMPDIR:-/tmp}/cab_parts_${job////_}.txt" 2>&1 || { tail -18 "${TMPDIR:-/tmp}/cab_parts_${job////_}.txt"; exit 1; }
done
