#!/bin/bash
# Builds the editor version of the game, which the tests need. Extra options go to Unreal's builder.
# Exit codes: 3 for too little memory, 4 if something else is building. Try again later.
set -euo pipefail
. "$(dirname "$0")/settings.sh"
build_editor "$@"
