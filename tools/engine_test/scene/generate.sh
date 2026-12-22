#!/bin/bash
# Makes the scene's meshes, textures and materials in Content/Generated. The same settings always
# make the same set. Anything already there is replaced.
#
# Usage: generate.sh [--pictures=FOLDER]
# FOLDER holds the billboard pictures, each as NAME/ad.png. Without it, the billboards get plain
# coloured stand-ins. Other options go to Unreal unchanged.
set -euo pipefail
. "$(dirname "$0")/settings.sh"

options=()
for option in "$@"; do
	case "$option" in
	--pictures=*)
		pictures="${option#--pictures=}"
		if [ ! -d "$pictures" ]; then
			echo "There is no folder $pictures" >&2
			exit 2
		fi
		options+=("-Pictures=$(cd "$pictures" && pwd)")
		;;
	*) options+=("$option") ;;
	esac
done

build_editor
rm -rf "$SCENE/Content/Generated"
limited generate "$UNREAL/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=CabGenerate \
	-unattended -nullrhi -nosplash -nosound -stdout ${options[@]+"${options[@]}"}
du -sh "$SCENE/Content/Generated"
