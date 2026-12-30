#!/usr/bin/env bash
# Runs a Blender Python script: tools/blender.sh assets-src/<area>/<script>.py [args]
# Uses BLENDER_PY (a Python that can "import bpy"), else /opt/blender, else the Blender app (BLENDER_APP or the usual Mac place).
#   python3.13 -m venv /opt/blender && /opt/blender/bin/pip install bpy==5.3.1 pillow
# On a strong computer set BC_GPU=METAL (or OPTIX, CUDA, HIP) and BC_THREADS=0 (all cores). At most BC_JOBS (2) run at a time where flock exists.
set -e; cd "$(dirname "$0")/.."; mkdir -p .tmp; export PYTHONPATH="$PWD/assets-src/lib"
PY="${BLENDER_PY:-/opt/blender/bin/python}"; APP="${BLENDER_APP:-/Applications/Blender.app/Contents/MacOS/Blender}"
# On a shared machine: wait while less than BC_MEM_GB (3) of memory is free, so that nobody's work is killed.
room(){ [ -r /proc/meminfo ] || return 0; [ "$(awk '/MemAvailable/{print int($2/1048576)}' /proc/meminfo)" -ge "${BC_MEM_GB:-3}" ]; }
while ! room; do sleep 5; done
run(){ if [ -x "$PY" ]; then "$PY" "$@"; elif [ -x "$APP" ]; then "$APP" -b --factory-startup --python-use-system-env --python-exit-code 1 --python assets-src/lib/run_in_app.py -- "$@"
  else echo "No Blender found: set BLENDER_PY or BLENDER_APP" >&2; exit 1; fi; }
if ! command -v flock >/dev/null; then run "$@"; exit $?; fi
while true; do for ((i=0;i<${BC_JOBS:-2};i++)); do exec 9>".tmp/blender$i.lock"; if flock -n 9; then run "$@"; exit $?; fi; done; sleep 1; done
