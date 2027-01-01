#!/bin/bash
# Opens the test map twice on this Mac, as two connected players. Click a window to control that player; Cmd+Q closes it.
# Build first: Scripts/build_mac.sh editor. Extra arguments go to both games.
cd "$(dirname "$0")/.." || exit 1
. Scripts/reporters.sh
engine="${UE_ROOT:-$(ls -d "/Users/Shared/Epic Games"/UE_5.[89] 2>/dev/null | head -1)}/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
project="$PWD/BonnieClyde.uproject"
common=(-game -windowed -ResX=1000 -ResY=640 -nosplash "$@")
port=7777

if lsof -nP -iUDP:$port >/dev/null 2>&1; then
	echo "A game is already hosting on this Mac. Close it first."
	exit 1
fi
# Only this Mac can join.
"$engine" "$project" "/Game/Generated/Sandbox/L_Sandbox?listen" -MULTIHOME=127.0.0.1 -WinX=20 -WinY=60 "${common[@]}" >/dev/null 2>&1 &
host=$!
echo "Opening the first player's window..."
until lsof -nP -iUDP:$port >/dev/null 2>&1; do
	kill -0 $host 2>/dev/null || { echo "The first game closed before it was ready."; exit 1; }
	sleep 1
done
echo "Opening the second player's window..."
"$engine" "$project" 127.0.0.1 -WinX=700 -WinY=300 "${common[@]}" >/dev/null 2>&1 &
guest=$!
wait
crc_after "$host"; crc_after "$guest"
