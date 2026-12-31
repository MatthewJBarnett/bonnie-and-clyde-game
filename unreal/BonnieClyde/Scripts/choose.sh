#!/bin/bash
# Three settings one against the other, noon on Main Street, 2560 x 1440: docs/unreal/performance.md, section 26. About a minute and a half each. Hands off, charger in.
#   Scripts/choose.sh now       as it is
#   Scripts/choose.sh rays      rays, stored light, fog and sun shadows a little coarser
#   Scripts/choose.sh daylight  no hardware rays and no MegaLights
#   Scripts/choose.sh pixels    the world put out in 1.9 million pixels instead of 2.3
#   Scripts/choose.sh           all four, one after the other, and a table
#   PLACE=sunset Scripts/choose.sh rays      another place: noon sunset bank night
set -uo pipefail
cd "$(dirname "$0")/.."
settings() {
	case "$1" in
	now) echo "bc.FrameKeeper 0" ;;
	rays) echo "bc.FrameKeeper 0, r.RayTracing.Culling.Radius 8000, r.RayTracing.Culling.Angle 3, r.LumenScene.DirectLighting.UpdateFactor 64, r.LumenScene.Radiosity.UpdateFactor 128, r.Shadow.Virtual.SMRT.RayCountDirectional 4, r.VolumetricFog.GridPixelSize 16" ;;
	daylight) echo "bc.FrameKeeper 0, r.Lumen.HardwareRayTracing 0, r.MegaLights.Allowed 0, r.MegaLights.Allow 0" ;;
	pixels) echo "bc.FrameKeeper 0, bc.World.MostPixels 1.9" ;;
	*) return 1 ;;
	esac
}
OUT=Saved/Profiling/BCPerf; PLACE="${PLACE:-noon}"; BAD=0
[ $# -gt 0 ] || set -- now rays daylight pixels
for name in "$@"; do settings "$name" >/dev/null || { echo "No such setting: $name. There are: now rays daylight pixels" >&2; exit 2; }; done
for name in "$@"; do
	rm -f "$OUT/send_back.txt"
	if SET="$(settings "$name")" Scripts/perf_passes.sh "$PLACE" quick >/dev/null; then cp "$OUT/send_back.txt" "$OUT/choose_${PLACE}_$name.txt"; else echo "$name: the measurement did not reach its end" >&2; BAD=1; fi
done
for name in now rays daylight pixels; do
	if [ -f "$OUT/choose_${PLACE}_$name.txt" ]; then echo "== $name"; grep -E "^== |^threads:|^SLOWEST|WAITED" "$OUT/choose_${PLACE}_$name.txt"; fi
done
echo "Send $PWD/$OUT/choose_${PLACE}_*.txt"
exit $BAD
