#!/usr/bin/env bash
# Runs a Blender Python script: tools/blender.sh assets-src/<area>/<script>.py [args]
# Set up once: python3.13 -m venv /opt/blender && /opt/blender/bin/pip install bpy==5.3.1 pillow
# (or set BLENDER_PY to any Python that can "import bpy"). At most 2 run at a time.
set -e; cd "$(dirname "$0")/.."; PY="${BLENDER_PY:-/opt/blender/bin/python}"; mkdir -p .tmp
export PYTHONPATH="$PWD/assets-src/lib"
while true; do for i in 0 1; do exec 9>".tmp/blender$i.lock"; if flock -n 9; then "$PY" "$@"; exit $?; fi; done; sleep 1; done
