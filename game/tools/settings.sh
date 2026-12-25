# Shared by the scripts in this folder. The guard that protects the computer comes from the engine test.
# It is used from there and not copied, so there is only one.

GAME="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
. "$GAME/../tools/engine_test/scene/settings.sh"
PROJECT="$GAME/CabChase.uproject"    # Instead of the engine test's

build_editor() {
	limited build "$UNREAL/Engine/Build/BatchFiles/Linux/Build.sh" CabChaseEditor Linux Development -project="$PROJECT" "$@"
}
