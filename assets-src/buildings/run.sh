#!/usr/bin/env bash
# run.sh <script.py> [args]: queue for Blender, quiet output
cd "$(dirname "$0")/../.." && tools/blender.sh assets-src/buildings/"$@" 2>&1 | grep -v "^Fra\|render  \|^ Time\|^$\|^Saved"
