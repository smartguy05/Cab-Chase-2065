#!/bin/bash
# Builds, cooks and packages the game for Linux into Packaged/Linux, as a Development build.
# Anything already there is replaced. Add more options for Unreal's packager at the end.
set -euo pipefail
. "$(dirname "$0")/settings.sh"

NEED_DISK_GB=40
free=$(df -B1000000000 --output=avail "$GAME" | tail -1 | tr -d ' ')
if [ "$free" -lt "$NEED_DISK_GB" ]; then
	echo "Only $free GB of disk is free, and $NEED_DISK_GB GB is needed." >&2
	exit 3
fi

# Unreal's packager keeps its logs here, not in its own folder.
export uebp_LogFolder="$GAME/Saved/PackageLogs"
mkdir -p "$uebp_LogFolder"
# -NoUBTMakefiles makes the builder look at content/ again, so that new data files are found.
limited package "$UNREAL/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PROJECT" \
	-platform=Linux -clientconfig=Development -build -cook -stage -pak -iostore -ubtargs=-NoUBTMakefiles \
	-stagingdirectory="$GAME/Packaged" -unattended -nop4 -utf8output "$@"
du -sh "$GAME/Packaged/Linux"
