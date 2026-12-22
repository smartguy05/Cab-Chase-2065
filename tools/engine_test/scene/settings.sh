# Shared by the scripts in this folder. Set these before running to change them.

SCENE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT="$SCENE/CabEngineTest.uproject"
UNREAL="${UNREAL:-$HOME/UnrealEngine-5.9}"
CAB_MEMORY="${CAB_MEMORY:-18G}"      # The most memory Unreal may use
CAB_CPU="${CAB_CPU:-1400%}"          # 100% is one processor thread
CAB_NEED_GB="${CAB_NEED_GB:-20}"     # Free memory needed before starting

if [ ! -d "$UNREAL/Engine" ]; then
	echo "Unreal was not found. Set UNREAL to its folder." >&2
	exit 2
fi

# Runs one Unreal program under limits, so that it cannot take over the computer.
limited() {
	local name="$1" free
	shift
	free=$(free -g | awk '/^Mem:/ { print $7 }')
	if [ "$free" -lt "$CAB_NEED_GB" ]; then
		echo "Only $free GB of memory is available, and $CAB_NEED_GB GB is needed." >&2
		return 3
	fi
	systemd-run --user --scope --quiet --collect --unit="ue-scene-$name" \
		-p MemoryMax="$CAB_MEMORY" -p MemorySwapMax=0 -p CPUWeight=20 -p CPUQuota="$CAB_CPU" "$@"
}

build_editor() {
	limited build "$UNREAL/Engine/Build/BatchFiles/Linux/Build.sh" CabEngineTestEditor Linux Development -project="$PROJECT"
}
