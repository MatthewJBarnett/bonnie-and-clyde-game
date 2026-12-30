#!/bin/sh
# Compiles the thinking half of the minds (BCMindCore, BCMindDeeds, BCMindSave) without Unreal, lives some months with it and with src/content/minds/_engine.mjs, and compares every line of every story.
# tools/minds-check.sh [days] [seeds...]      Needs clang++ and node. Run it after any change to either.
set -e
root=$(cd "$(dirname "$0")/.." && pwd); here=$root/tools/minds-check; tmp=${TMPDIR:-/tmp}/minds-check; mkdir -p "$tmp"; ai=$root/unreal/BonnieClyde/Source/BCAI
days=${1:-120}; [ $# -gt 0 ] && shift; seeds=${*:-1 2 3}
nice clang++ -std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wshadow -I"$here" -I"$ai/Public" -I"$ai/Private" "$here/main.cpp" "$ai/Private/BCMindCore.cpp" "$ai/Private/BCMindDeeds.cpp" "$ai/Private/BCMindSave.cpp" -o "$tmp/minds"
for seed in $seeds; do for style in none loud kind rough; do
	nice node "$here/dump.mjs" "$seed" "$days" "$style" "$tmp/in.txt" > "$tmp/js.txt"
	nice "$tmp/minds" "$tmp/in.txt" "$seed" "$days" > "$tmp/cpp.txt" 2> "$tmp/time.txt"
	if cmp -s "$tmp/js.txt" "$tmp/cpp.txt"; then echo "seed $seed $style: $(wc -l < "$tmp/js.txt") lines, the same. $(cat "$tmp/time.txt")"; else echo "seed $seed $style: DIFFERENT"; diff "$tmp/js.txt" "$tmp/cpp.txt" | head -5; exit 1; fi
done; nice "$tmp/minds" "$tmp/in.txt" "$seed" "$days" save 2>&1 > "$tmp/later.txt" | tail -1; if grep -q "^=====" "$tmp/later.txt"; then exit 1; fi; echo "   and 20 days after loading: $(wc -l < "$tmp/later.txt") lines"; done
