#!/bin/bash
# numeric scripts need no Blender: run.sh script.py args
cd "$(dirname "$0")"; exec nice -n 5 /opt/blender/bin/python "$@"
