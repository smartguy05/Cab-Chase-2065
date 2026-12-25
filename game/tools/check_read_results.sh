#!/bin/bash
# Checks read_results.sh with small made-up logs. It does not start Unreal.
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
log="$(mktemp)"
trap 'rm -f "$log"' EXIT
bad=0

found() { echo "[1][2]LogAutomationCommandLine: Display: Found $1 automation tests based on 'CabChase'"; }
result() { echo "[1][2]LogAutomationController: Display: Test Completed. Result={$1} Name={A} Path={CabChase.A}"; }
check() { # NAME WANTED_CODE WANTED_WORDS UNREAL_CODE, with the log on standard input
	local out code=0
	cat > "$log"
	out="$("$here/read_results.sh" "$log" "$4" 2>&1)" || code=$?
	if [ "$code" != "$2" ] || [[ "$out" != *"$3"* ]]; then
		echo "Wrong: $1. Exit code $code, and it said: $out"
		bad=1
	fi
}

{ found 2; result Success; result Success; } | check "all passed" 0 "Passed: 2. Failed: 0. Not finished: 0." 0
{ found 2; result Success; result Fail; } | check "one failed" 1 "Passed: 1. Failed: 1. Not finished: 0." 0
{ found 2; result Success; } | check "stopped halfway" 1 "Passed: 1. Failed: 0. Not finished: 1." 0
{ echo "No automation tests matched 'X'"; } | check "no tests" 1 "No tests ran" 0
{ found 1; result Success; } | check "Unreal crashed at the end" 1 "exit code 139" 139

[ "$bad" = 0 ] && echo "read_results.sh: 5 cases checked"
exit "$bad"
