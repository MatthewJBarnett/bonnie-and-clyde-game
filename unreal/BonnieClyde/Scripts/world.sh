#!/bin/bash
# Builds the real map, one stage at a time. Run the same line again to go on where it stopped. docs/unreal/build-the-world.md
#   Scripts/world.sh                 grapevine: a square kilometre with everything on it, first and in minutes
#   Scripts/world.sh art             imports new models and surfaces first (materials, import_art, stage)
#   Scripts/world.sh land            the whole ground, roads, rail, bridges, tunnels, water, plants
#   Scripts/world.sh town joplin     one town on it (dallas west_dallas joplin gibsland boise_city grapevine kilgore stringtown)
#   Scripts/world.sh all             every town and the countryside, sky; then the distant models of the towns
#   Scripts/world.sh far             only the distant models
#   Scripts/world.sh everything      grapevine, land and all, one after the other
#   Scripts/world.sh fresh           throws the built maps away (not the models and materials)
# ONLY=roads,water repeats steps. GROUND=meshes, WATER=sheets choose the simple way at once. KEEP=1 leaves the editor open. UE_ROOT if Unreal is elsewhere.
set -uo pipefail
cd "$(dirname "$0")/.."
PROJECT="$PWD/BonnieClyde.uproject"
STAGE="${1:-grapevine}"; TOWN="${2:-}"
WORK="$PWD/Saved/BCImport"; export BC_WORLD_LOG="$PWD/Saved/Logs/bc_world.log"
mkdir -p "$WORK" Saved/Logs

UE=""
for place in "${UE_ROOT:-}" "/Users/Shared/Epic Games/UE_5.8" "/Volumes"/*"/Epic Games/UE_5.8" "$HOME/UnrealEngine" "/opt/UnrealEngine"; do
	if [ -z "$UE" ] && [ -n "$place" ] && [ -d "$place/Engine/Binaries" ]; then UE="$place"; fi
done
[ -n "$UE" ] || { echo "Unreal Engine 5.8 was not found. Set UE_ROOT to its folder." >&2; exit 1; }
EDITOR="$UE/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"; COMMAND="$UE/Engine/Binaries/Mac/UnrealEditor-Cmd"
if [ "$(uname)" != Darwin ]; then EDITOR="$UE/Engine/Binaries/Linux/UnrealEditor"; COMMAND="$UE/Engine/Binaries/Linux/UnrealEditor-Cmd"; fi
[ -x "$COMMAND" ] || COMMAND="$EDITOR"

for file in height.bcz network.json trees.bin weight_Rock.bcz; do
	[ -s "Content/Data/World/$file" ] || { echo "Content/Data/World/$file is missing. See docs/unreal/build-the-world.md, \"The data\"." >&2; exit 1; }
done

stage() { # name, town: starts the editor until the stage says that it is through
	local tries=0 last=""
	rm -f "$WORK/world_result.txt"
	echo "== $1 ${2:-}. Progress: tail -f $WORK/world_report.txt"
	while [ ! -f "$WORK/world_result.txt" ]; do
		tries=$((tries + 1))
		# Every crash uses up one way of one step, so this ends; the limit is for an editor that does not start at all.
		if [ "$tries" -gt 12 ]; then echo "The editor stopped 12 times. Send $WORK/world_report.txt and the end of $BC_WORLD_LOG" >&2; return 1; fi
		[ "$tries" -gt 1 ] && echo "The editor stopped. Going on with the next step or another way (start $tries)"
		last="$(cat "$WORK/world.json" 2>/dev/null)"
		STAGE="$1" TOWN="${2:-}" "$EDITOR" "$PROJECT" -nosplash -unattended -abslog="$BC_WORLD_LOG" -ExecCmds="py build_world.py" >/dev/null 2>&1
		if [ ! -f "$WORK/world_result.txt" ]; then
			cp "$BC_WORLD_LOG" "$PWD/Saved/Logs/bc_world_stopped_$tries.log" 2>/dev/null
			if [ "$last" = "$(cat "$WORK/world.json" 2>/dev/null)" ]; then echo "The editor closed before the build began. See $BC_WORLD_LOG" >&2; return 1; fi
		fi
	done
	cat "$WORK/world_result.txt"
	if [ "$1" = art ]; then cat "$WORK/result.txt"; else tail -n 40 "$WORK/world_report.txt"; fi
}

far() { # one level of distant models for the towns; the map works without them
	echo "== distant models of the towns"
	"$COMMAND" "$PROJECT" /Game/Generated/World/BC_World -run=WorldPartitionBuilderCommandlet -Builder=WorldPartitionHLODsBuilder -SCCProvider=None -AllowCommandletRendering -unattended -nosplash -abslog="$PWD/Saved/Logs/bc_world_far.log" >/dev/null 2>&1 \
		&& echo "done" || echo "The distant models were not made; towns appear at 800 m. See Saved/Logs/bc_world_far.log. In the editor: Build, Build World Partition HLODs"
}

case "$STAGE" in
	art|grapevine|land) stage "$STAGE" ;;
	town) stage town "${TOWN:-joplin}" ;;
	all) stage all && far ;;
	far) far ;;
	everything) stage grapevine; stage land && stage all && far ;;
	fresh)
		rm -rf Content/Generated/World/BC_World.umap Content/Generated/World/BC_Grapevine.umap Content/Generated/World/HLOD_Towns.uasset
		for kind in __ExternalActors__ __ExternalObjects__; do rm -rf "Content/$kind/Generated/World/BC_World" "Content/$kind/Generated/World/BC_Grapevine"; done
		rm -f "$WORK/world.json"; echo "The maps are gone. Scripts/world.sh builds them again" ;;
	*) sed -n '2,12p' "$0"; exit 2 ;;
esac
