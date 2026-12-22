#!/bin/bash
# Builds, cooks and packages the scene for Linux into Packaged/Linux, as a Development build.
# Anything already there is replaced. Add more options for Unreal's packager at the end.
set -euo pipefail
. "$(dirname "$0")/settings.sh"

KEEP_GB="${CAB_KEEP_GB:-105}"        # Free disk space that must be left
ROOM_GB="${CAB_ROOM_GB:-15}"         # Space that packaging may need while it runs

if [ ! -d "$SCENE/Content/Generated/Towers" ]; then
	echo "There are no generated assets. Run generate.sh first." >&2
	exit 3
fi
free=$(df -B1000000000 --output=avail "$SCENE" | tail -1 | tr -d ' ')
if [ "$free" -lt $((KEEP_GB + ROOM_GB)) ]; then
	echo "Only $free GB of disk is free, and $((KEEP_GB + ROOM_GB)) GB is needed." >&2
	exit 3
fi

# Unreal's packager keeps its logs here, not in its own folder.
export uebp_LogFolder="$SCENE/Saved/PackageLogs"
mkdir -p "$uebp_LogFolder"
limited package "$UNREAL/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PROJECT" \
	-platform=Linux -clientconfig=Development -build -cook -stage -pak -iostore \
	-stagingdirectory="$SCENE/Packaged" -unattended -nop4 -utf8output "$@"
du -sh "$SCENE/Packaged/Linux"
