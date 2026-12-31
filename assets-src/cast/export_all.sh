#!/usr/bin/env bash
# All ten, from the model to the files Unreal reads, tested. One line:
#   assets-src/cast/export_all.sh                    into unreal/BonnieClyde/SourceArt/cast (the real run)
#   assets-src/cast/export_all.sh /some/folder/cast  a trial somewhere else
# IDS=clyde,bonnie only these; TEX=.25 small pictures. Needs BLENDER_PY, see tools/blender.sh. One person at a time: two do not fit into 15 GB.
# Beside the folder: <folder>_lod (lighter versions), <folder>_test (a picture of each from the exported file, logs, result.json). Rewrites COST.md.
set -u; cd "$(dirname "$0")/../.."; D="${1:-$PWD/unreal/BonnieClyde/SourceArt/cast}"; mkdir -p "$D" "${D}_test"; D="$(cd "$D" && pwd)"; T="${D}_test"; export CAST_OUT="$D"; IDS="${IDS:-clyde,bonnie,buck,blanche,dillinger,floyd,nelson,kelly,ma_barker,st_clair}"; bad=0
for w in ${IDS//,/ }; do
  s=$SECONDS; rm -f "$T/$w.jpg"
  if tools/blender.sh assets-src/cast/cast.py "$w" final >"$T/$w.log" 2>&1; then echo $((SECONDS-s)) >"$T/$w.seconds"; else echo "$w: export failed, see $T/$w.log"; tail -3 "$T/$w.log"; bad=1; continue; fi
  LIGHT=day SIZE="${SIZE:-420x520}" SAMPLES="${SAMPLES:-10}" OUT="test_$w" tools/blender.sh assets-src/cast/check.py "$w" stand face,bust,full >"$T/$w.check.log" 2>&1 && cp "shots/blender/test_$w.jpg" "$T/$w.jpg" || { echo "$w: does not load again, see $T/$w.check.log"; bad=1; }
  echo "$w done in $((SECONDS-s)) s"
done
python3 assets-src/cast/contract.py "$D" "$IDS" >"$T/contract.log" || bad=1; cat "$T/contract.log"; python3 assets-src/cast/cost.py "$D" >/dev/null || bad=1; exit $bad
