#!/bin/bash
# Makes the scene's meshes, textures and materials in Content/Generated. The same settings always
# make the same set. Anything already there is replaced.
#
# Usage: generate.sh [--pictures=FOLDER] [--vehicles=FOLDER]
# --pictures: the billboard pictures, each as NAME/ad.png. Without it, the billboards get plain
# coloured stand-ins.
# --vehicles: the vehicle packs, each as PACK/vehicles/NAME/NAME.glb. Normally tools/vehicles in this
# repository. A vehicle without its model gets a simple shape of the same size. --vehicles= with
# nothing after it uses only simple shapes.
# Other options go to Unreal unchanged.
set -euo pipefail
. "$(dirname "$0")/settings.sh"

options=()
vehicles="$SCENE/../../vehicles"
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
	--vehicles=*)
		vehicles="${option#--vehicles=}"
		if [ -n "$vehicles" ] && [ ! -d "$vehicles" ]; then
			echo "There is no folder $vehicles" >&2
			exit 2
		fi
		;;
	*) options+=("$option") ;;
	esac
done

if [ -n "$vehicles" ] && [ -d "$vehicles" ]; then
	options+=("-Vehicles=$(cd "$vehicles" && pwd)")
fi

build_editor
rm -rf "$SCENE/Content/Generated"
limited generate "$UNREAL/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=CabGenerate \
	-unattended -nullrhi -nosplash -nosound -stdout ${options[@]+"${options[@]}"}
du -sh "$SCENE/Content/Generated"
