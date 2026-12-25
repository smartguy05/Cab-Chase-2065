#!/bin/bash
# Counts the results in the log of a test run. Fails unless at least one test ran, all of them
# finished and passed, and Unreal ended well.
#
# Usage: read_results.sh LOG [UNREAL_EXIT_CODE]
set -uo pipefail
log="$1" code="${2:-0}"

count() { grep -cE "$1" "$log" || true; }
found=$(sed -nE 's/.*Found ([0-9]+) automation tests? based on.*/\1/p' "$log" | awk '{ n += $1 } END { print n + 0 }')
finished=$(count 'Test Completed\. Result=\{')
passed=$(count 'Test Completed\. Result=\{Success\}')

grep -E 'Test Completed\. Result=\{' "$log" | grep -v 'Result={Success}' | sed -E 's/.*Result=\{([^}]*)\}.*Path=\{([^}]*)\}.*/\1: \2/'
grep -E 'LogAutomationController: Error:' "$log" | sed -E 's/.*LogAutomationController: Error: /  /'
echo "Passed: $passed. Failed: $((finished - passed)). Not finished: $((found - finished))."

if [ "$finished" -eq 0 ]; then
	echo "No tests ran. Check the filter and the log." >&2
	exit 1
fi
if [ "$passed" -ne "$finished" ] || [ "$found" -ne "$finished" ]; then
	exit 1
fi
if [ "$code" -ne 0 ]; then
	echo "The tests passed, but Unreal ended with exit code $code." >&2
	exit 1
fi
