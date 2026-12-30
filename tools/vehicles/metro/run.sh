#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p .work
export TMPDIR="$PWD/.work" HOME="$PWD/.work" XDG_CACHE_HOME="$PWD/.work" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=4
ulimit -v 6100000
taskset -c 0-5 /snap/blender/current/blender -b -t 5 --factory-startup -noaudio -P ../run_build.py -- build.py "$@"
