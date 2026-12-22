#!/bin/bash
# Makes the scene's meshes, textures and materials in Content/Generated. The same settings always
# make the same set. Anything already there is replaced.
set -euo pipefail
. "$(dirname "$0")/settings.sh"

build_editor
rm -rf "$SCENE/Content/Generated"
limited generate "$UNREAL/Engine/Binaries/Linux/UnrealEditor-Cmd" "$PROJECT" -run=CabGenerate \
	-unattended -nullrhi -nosplash -nosound -stdout "$@"
du -sh "$SCENE/Content/Generated"
