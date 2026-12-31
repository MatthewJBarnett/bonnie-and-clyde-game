#!/bin/bash
# Three settings one against the other, noon on Main Street, 2560 x 1440: docs/unreal/performance.md, section 26. About a minute and a half each. Hands off, charger in.
#   Scripts/choose.sh now       as it is
#   Scripts/choose.sh rays      rays, stored light, fog and sun shadows a little coarser
#   Scripts/choose.sh daylight  no hardware rays and no MegaLights
#   Scripts/choose.sh pixels    the world put out in 1.9 million pixels instead of 2.3
#   Scripts/choose.sh queue     the processor no longer waits for the chip to say what is hidden (one picture more in between)
#   Scripts/choose.sh open      nobody asks the chip what is hidden
#   Scripts/choose.sh cheap     clouds with fewer steps, softer shadows of clouds, far bounced light renewed more slowly
#   Scripts/choose.sh both      queue and cheap
#   Scripts/choose.sh sixty     both, no mirror in window panes, 56 percent drawn
#   Scripts/choose.sh drawn     only the 56 percent, everything else as it is. The next four are this and one thing more each:
#   Scripts/choose.sh probes    bounced light worked out at a quarter of the places
#   Scripts/choose.sh shade     clouds throw no shadow on the ground (only to learn what that costs)
#   Scripts/choose.sh stored    the stored light of the surroundings renewed half as fast
#   Scripts/choose.sh edges     triangles half as large again as a pixel
#   Scripts/choose.sh           now, rays, daylight, pixels, one after the other, and a table
#   LOOK=1 Scripts/choose.sh both            a picture of Main Street at noon as well, docs/unreal/shots/look/choose_both (a minute more)
#   PLACE=sunset Scripts/choose.sh rays      another place: noon sunset bank night
set -uo pipefail
cd "$(dirname "$0")/.."
settings() {
	case "$1" in
	now) echo "bc.FrameKeeper 0" ;;
	rays) echo "bc.FrameKeeper 0, r.RayTracing.Culling.Radius 8000, r.RayTracing.Culling.Angle 3, r.LumenScene.DirectLighting.UpdateFactor 64, r.LumenScene.Radiosity.UpdateFactor 128, r.Shadow.Virtual.SMRT.RayCountDirectional 4, r.VolumetricFog.GridPixelSize 16" ;;
	daylight) echo "bc.FrameKeeper 0, r.Lumen.HardwareRayTracing 0, r.MegaLights.Allowed 0, r.MegaLights.Allow 0" ;;
	pixels) echo "bc.FrameKeeper 0, bc.World.MostPixels 1.9" ;;
	queue) echo "bc.FrameKeeper 0, r.NumBufferedOcclusionQueries 2" ;;
	open) echo "bc.FrameKeeper 0, r.AllowOcclusionQueries 0" ;;
	cheap) echo "bc.FrameKeeper 0, r.VolumetricCloud.ViewRaySampleMaxCount 96, r.VolumetricCloud.ShadowMap.MaxResolution 512, r.VolumetricCloud.SkyAO.MaxResolution 512, r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget 100" ;;
	both) echo "$(settings queue), $(settings cheap)" ;;
	sixty) echo "$(settings both), r.Lumen.TranslucencyReflections.FrontLayer.Allow 0, r.ScreenPercentage 56" ;;
	drawn) echo "bc.FrameKeeper 0, r.ScreenPercentage 56" ;;
	probes) echo "$(settings drawn), r.Lumen.ScreenProbeGather.DownsampleFactor 32" ;;
	shade) echo "$(settings drawn), r.VolumetricCloud.ShadowMap 0" ;;
	stored) echo "$(settings drawn), r.LumenScene.DirectLighting.UpdateFactor 96, r.LumenScene.Radiosity.UpdateFactor 192" ;;
	edges) echo "$(settings drawn), r.Nanite.MaxPixelsPerEdge 1.5" ;;
	*) return 1 ;;
	esac
}
# Main Street at noon with these settings, by bc/look.py.
look() {
	SET="$(settings "$1")" python3 - "$1" <<'P'
import os, subprocess, sys
sys.path.insert(0, 'Content/Python/bc')
sys.dont_write_bytecode = True
import look
start = subprocess.Popen
subprocess.Popen = lambda command, **more: start([word.replace('-ExecCmds=', '-ExecCmds=' + os.environ['SET'] + ',') for word in command], **more)
look.run(name='choose_' + sys.argv[1], where='slice', only=['street_noon'])
P
}
OUT=Saved/Profiling/BCPerf; PLACE="${PLACE:-noon}"; BAD=0; ALL="now rays daylight pixels queue open cheap both sixty drawn probes shade stored edges"
[ $# -gt 0 ] || set -- now rays daylight pixels
for name in "$@"; do settings "$name" >/dev/null || { echo "No such setting: $name. There are: $ALL" >&2; exit 2; }; done
for name in "$@"; do
	rm -f "$OUT/send_back.txt"
	if SET="$(settings "$name")" Scripts/perf_passes.sh "$PLACE" quick >/dev/null; then cp "$OUT/send_back.txt" "$OUT/choose_${PLACE}_$name.txt"; else echo "$name: the measurement did not reach its end" >&2; BAD=1; fi
	[ -z "${LOOK:-}" ] || look "$name" || BAD=1
done
for name in $ALL; do
	if [ -f "$OUT/choose_${PLACE}_$name.txt" ]; then echo "== $name"; grep -E "^== |^threads:|^SLOWEST|WAITED" "$OUT/choose_${PLACE}_$name.txt"; fi
done
echo "Send $PWD/$OUT/choose_${PLACE}_*.txt"
exit $BAD
