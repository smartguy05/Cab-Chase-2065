"""Runs a vehicle's build.py inside Blender, then closes Blender at once.
blender -b --factory-startup -P tools/vehicles/run_build.py -- BUILD_SCRIPT OUTPUT_FOLDER

Inside a sandbox such as Codex's, Blender cannot reach the sound system and never closes by itself.
Closing it here also gives a proper exit code: 0 if the script worked, 1 if it failed."""
import os, runpy, sys, traceback

code = 0
try:
    script, *rest = sys.argv[sys.argv.index('--') + 1:]
    sys.argv = [script, '--', *rest]
    runpy.run_path(script, run_name='__main__')
except SystemExit as e: code = e.code if isinstance(e.code, int) else int(e.code is not None)
except BaseException: traceback.print_exc(); code = 1
sys.stdout.flush(); sys.stderr.flush()
os._exit(code)
