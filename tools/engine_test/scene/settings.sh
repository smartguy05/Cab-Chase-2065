# Shared by the scripts in this folder. Set these before running to change them.

SCENE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT="$SCENE/CabEngineTest.uproject"
UNREAL="${UNREAL:-$HOME/UnrealEngine-5.9}"
CAB_MEMORY="${CAB_MEMORY:-18G}"      # The most memory Unreal may use
CAB_CPU="${CAB_CPU:-800%}"           # 100% is one processor thread
CAB_NEED_GB="${CAB_NEED_GB:-20}"     # Free memory needed before starting
# Whether Unreal keeps away from the builds of others. The developer paused this on 2026-12-29. on brings it back
CAB_AVOID_BUILDS="${CAB_AVOID_BUILDS:-off}"
CAB_VM_BUSY="${CAB_VM_BUSY:-250}"    # A virtual machine using this much processor counts as a build

if [ ! -d "$UNREAL/Engine" ]; then
	echo "Unreal was not found. Set UNREAL to its folder." >&2
	exit 2
fi

# How much processor the virtual machines use, in the same percent as top. A build inside one shows here.
vm_use() {
	local pids before after
	pids=$(pgrep '^(qemu-system|VBoxHeadless|VirtualBoxVM|vmware-vmx)' | paste -sd ' ' -)
	[ -n "$pids" ] || { echo 0; return; }
	ticks() { for p in $pids; do sed 's/.*) //' "/proc/$p/stat" 2>/dev/null; done | awk '{ t += $12 + $13 } END { print t + 0 }'; }
	before=$(ticks); sleep 4; after=$(ticks)
	echo $(((after - before) * 100 / 4 / $(getconf CLK_TCK)))
}

# Names the builds of others that are running, or prints nothing. Our own run in a scope called
# ue-scene-NAME, so they do not count. On 2026-12-22 the computer crashed once and lost its graphics
# card once while Unreal shared it with such work. A virtual machine that is only on does no harm.
others_building() {
	local pid name use
	[ "$CAB_AVOID_BUILDS" = on ] || return 0
	{
		while read -r pid name; do
			grep -qs 'ue-scene-' "/proc/$pid/cgroup" || echo "$name"
		done < <(ps -eo pid=,comm= | grep -E ' (cargo|rustc|rust-lld|cc1|cc1plus|clang.*|ld\.lld|lld|ninja|MSBuild|UnrealBuildTool)$')
		use=$(vm_use)
		[ "$use" -lt "$CAB_VM_BUSY" ] || echo "virtual-machine-at-$use%"
	} | sort -u | paste -sd ' ' -
}

# Runs one Unreal program under limits, so that it cannot take over the computer. Others go first when
# the processor is busy. With CAB_AVOID_BUILDS on, it also does not start
# beside somebody else's build. If one starts later, tests and games are stopped with exit code 5.
# Our own builds go on, because they are not tests.
limited() {
	local name="$1" free busy watcher='' code=0 mark
	shift
	for _ in 1 2 3 4 5; do # The last one may take a moment to go
		systemctl --user list-units --type=scope --no-legend 'ue-scene-*' | grep -q . || break
		sleep 1
	done
	if systemctl --user list-units --type=scope --no-legend 'ue-scene-*' | grep -q .; then
		echo "Not starting, because another Unreal program of this project is running." >&2
		return 4
	fi
	busy="$(others_building)"
	if [ -n "$busy" ]; then
		echo "Not starting Unreal, because of a build: $busy" >&2
		return 4
	fi
	free=$(free -g | awk '/^Mem:/ { print $7 }')
	if [ "$free" -lt "$CAB_NEED_GB" ]; then
		echo "Only $free GB of memory is available, and $CAB_NEED_GB GB is needed." >&2
		return 3
	fi
	mark="$(mktemp)"
	case "$CAB_AVOID_BUILDS-$name" in
	off-* | *-build | *-package | *-generate) ;;
	*)
		(
			while sleep 3; do
				busy="$(others_building)"
				[ -z "$busy" ] && continue
				echo "$busy" > "$mark"
				systemctl --user kill --signal=SIGTERM "ue-scene-$name.scope"
				sleep 10
				systemctl --user kill --signal=SIGKILL "ue-scene-$name.scope"
				break
			done
		) > /dev/null 2>&1 &
		watcher=$!
		;;
	esac
	systemd-run --user --scope --quiet --collect --unit="ue-scene-$name" \
		-p MemoryMax="$CAB_MEMORY" -p MemorySwapMax=0 -p CPUWeight=20 -p CPUQuota="$CAB_CPU" "$@" || code=$?
	[ -z "$watcher" ] || kill "$watcher" 2>/dev/null || true
	if [ -s "$mark" ]; then
		echo "Stopped, because a build started: $(cat "$mark"). Do not use this recording." >&2
		code=5
	fi
	rm -f "$mark"
	return "$code"
}

build_editor() {
	limited build "$UNREAL/Engine/Build/BatchFiles/Linux/Build.sh" CabEngineTestEditor Linux Development -project="$PROJECT"
}
