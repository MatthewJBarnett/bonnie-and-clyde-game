# BCEnvironment: sun, sky, weather, light
Written, not compiled. Covers `Source/BCEnvironment`, `Interfaces/BCEnvironmentInterface.h`, `Config/DefaultBCEnvironment.ini`, `Config/Tags/environment.ini`, `Content/Python/bc/environment*.py`, `SourceArt/environment`, `assets-src/environment`.

## Design
- **Real sky.** `BCAlmanac` gives sun, moon, phase and stars for Dallas (32.78 N, 96.80 W, Central Standard Time, no summer time) on the game's calendar. Checked against PyEphem over 600 dates from 1932 to 1934: sun within 0.02 degrees above the horizon, moon 0.3, stars 0.01, sunrise 3 minutes. 268 named stars stand in their places at the equinox of 1933; 4600 faint ones are right in number and crowd along the Milky Way.
- **Real light.** Sun 133,100 lux outside the air, full moon 0.27, everything that glows in cd/m2, exposure in EV100. The atmosphere colours the sun, so no colour curve is painted by hand.
- **Weather as arithmetic.** `BCClimate` is a pure function of (seed, game hours, place). Fronts are born by day from tables per month and move across the map: black blizzards out of the north over the high plains, thunderstorm lines out of the west on spring and summer afternoons, broad rain, snow from the north in winter, morning fog mostly by the bayou, heat in July and August. Four climates (Dallas, Joplin, Gibsland, Boise City) blend by distance.
- **Seen from afar, then driven into.** A front has an edge, a width, a depth and a speed (about 15 m/s at the normal clock: a Ford V8 can outrun it). From outside, `M_Front` marches rays through the wall. As the camera goes in, the height fog and volumetric fog take over with the same extinction. At the heart of a black blizzard one sees 40 m and noon has the light of dusk.

| Class | Job |
|---|---|
| `UBCEnvironmentComponent` | On the game state, added in `StartupModule`. The only replicated part. Implements the interface |
| `ABCEnvironmentRig` | Lights, sky, clouds, fog, picture, fronts, rain, bolts. One per machine, not replicated. In the map for the editor (try its Preview values); spawned if the map has none |
| `BCAlmanac`, `BCClimate` | Pure functions, tested outside the engine |
| `BCLamps`, `UBCLampComponent`, `UBCLampSubsystem` | Lamps of the time with measured light, hours, flicker and power cuts |
| `UBCEnvironmentSettings` | Quality per preset and picture tuning |

## Interface
`IBCEnvironmentInterface::Get(this)`; null until the game state is there. The clock stays on `ABCGameState`.

| Who | Use |
|---|---|
| Vehicles | `SampleWeather(Location)`: `Wetness` and `IceGrip`. A module that does not handle wetness itself uses `Grip` alone |
| AI, law | `Visibility` times sight range, `GetSightInLight(GetOutdoorLux(Location))` for darkness, `Hearing` times noise range. `Dust` above 0.5 calls for a cloth over the mouth |
| Audio | Events below; `Rain Storm Wind Dust Snowfall` for beds; `IsSheltered` (one trace) to muffle rain |
| Missions | `SetWeather(Kind, Seconds, Place, bInstant)`, `ClearWeather`, `SkipToHour`, `StrikeLightning` |
| Interface, radio | `GetForecast`, `GetFronts`, `GetTornado`, `GetSunTimes` |
| Saving, new host | Nothing to call: `IBCSaveable` ("environment"), after the clock. `WriteRecord` and `ReadRecord` for other uses |

Events (`UBCEventSubsystem`): `BC.Event.Weather.Changed`, `.Warning`, `.Lightning`, `.Thunder`; comments in the tag file. `Thunder` already waits for the speed of sound: play it at once. The server passes the mean weather of all players to `IBCAIService::SetWeather` and `IBCCombatWorldInterface::SetWeather` every 2 s.

**Materials.** The rig writes `MPC_BC_World` (the core's masters) and its own `MPC_Environment`: scalars `Seconds CloudBase Wetness Puddles Rain Snowfall SnowCover SettledDust DustInAir CloudCover Storm Night`; vectors `Wind` (x, y, m/s), `Sun` and `Moon` (direction, lux), `Shelter` (centre x, y, camera height, size, in metres). `MF_Weather` adds soil, water, puddles with rings, and snow, and keeps everything under a roof dry through `RT_Shelter`. The core's masters do water themselves and read `RT_Shelter`; `MF_Weather` is for materials that are not made from them. Never both: it would darken twice.

## Network
Replicated, push model, on the game state: `Seed`, `Forced` (weather of a mission), `Strikes` (at most 4 scripted flashes) and three grids of 12 x 12 bytes: wetness, snow, settled dust (cells of 420 m, 51 steps, at most every 2 s). No RPCs, so a client can change nothing.
- **Cost per player**: about 450 bytes on joining, 0 B/s in settled weather, up to 150 B/s while a front crosses.
- **Late join**: seed, forced weather and grids are state; fronts, sky, cloud drift and natural lightning follow from the seed and server time. A flash older than the join is not replayed.
- **Agreement**: machines differ by the error of the estimated server time, about 50 ms, which is 1 m of a front. Grip is read by the driver's machine; the server reads the same function for its checks.
- **Clock**: planned fronts follow the game clock and stop with it (time scale 0). Forced weather follows server seconds and does not.
- **Dedicated server**: no rig, no lamps.
- **Hosting moves**: the weather travels as a save section, about 2 KB, changed only when the ground or a mission's weather changes.

## Pictures to aim for
`docs/unreal/reference/`, made by `assets-src/environment/reference.py` in Cycles with the same units; luminances at marked points are in `values.json`. The street is a stand-in: compare light, not models.

| Frame | Sun | EV100 | What must match |
|---|---|---|---|
| `noon.jpg` | 62 degrees | 14.3 | Hard, short, blue-tinted shadows; shade 4 to 5 stops above black; deep shop fronts |
| `golden.jpg` | 7 degrees | 11.5 | Low red light along one side, cool sky light on the other, long shadows |
| `night.jpg` | none | 3.6 | Pools of warm light with real darkness between; wet asphalt mirrors lamps as vertical streaks |
| `dust.jpg` | 38 degrees | 13.4 | A towering brown face, 600 m away, with lit heads and deep brown creases; clear air and hard sun in front of it. The real ones were darker at the foot than this even medium: the shader does that |

`dust_wall_shader.jpg` shows the wall as our own shader draws it, copied to numpy (`preview_wall.py`): what the engine should give at 32 steps before TSR smooths it.

To compare in Unreal: same sun height through `PreviewHour`, `ShowFlag.EyeAdaptation 0` with fixed EV, Pixel Inspector on a grey card.

## Light on the ground
| Situation | Lux | EV100 of a grey card |
|---|---|---|
| Noon, clear | 100,000 | 15.3 |
| Overcast noon | 15,000 to 25,000 | 13 |
| Thunderstorm at noon | 4,000 | 10.6 |
| Sunset | 700 | 8 |
| Civil dusk (sun at -6) | 3.4 | 0.4 |
| Heart of a black blizzard at noon | 500 | 7.6 |
| Full moon | 0.2 | -3.6 |
| No moon | 0.001 | -11 |

The meter is limited so that night stays night: under a moon about EV -2.4, without one -5.2, with `NightHelp` as the only cheat. Bias falls by up to one stop after dark.

## Lamps (measured values)
Lumens from lamp makers' lists of 1930 to 1934 and later measurements, rounded. Use `UBCLampComponent`, or `BCLamps::Apply` on your own light. A shade or dirty globe lets out 50 to 80 %: set `Dim`.

| Id | Lumens | Kelvin | Where |
|---|---|---|---|
| `candle` | 12 | 1850 | church, poor homes |
| `lantern` | 90 | 1900 | kerosene, flat wick: farms, roadblocks, rail |
| `lamp_mantle` | 700 | 2750 | better farmhouses |
| `lamp_gasoline` | 2800 | 3000 | tents, revival, fishing |
| `carbide` | 60 | 2400 | miners' caps |
| `fireplace` `campfire` `oil_barrel_fire` | 600, 1500, 2500 | 1750 to 1800 | flicker is built in |
| `gas_flare` | 90,000 | 1950 | Kilgore field: seen from the whole map |
| `bulb_25 bulb_40 bulb_60 bulb_100 bulb_150` | 235, 420, 700, 1400, 2300 | 2500 to 2800 | most homes 40 and 60, shops 150 |
| `globe_300` `flood_500` | 4300, 9000 | 2850, 2950 | bank lobby, garage, yard |
| `street_1000 street_2500 street_4000 street_6000` | 1000 to 6000 | 2650 to 2850 | side street, small town, city, Elm Street |
| `marquee_bulb` | 75 | 2400 | theatre edge, 25 cm apart |
| `neon_red neon_blue neon_green` | 300, 150, 220 a metre | colour | tube 15 mm, about 5000 cd/m2 for red. White and other colors need coated tubes, which came about 1933; we use none |
| `headlamp` `spot_lamp` | 400, 420 | 2800 | inside a reflector, for spot lights: the beam reaches 20,000 candela |
| `tail_lamp` `signal_red` | 10, 25 | red glass | |
| `searchlight` `locomotive` | 20,000, 3500 | 3000, 2900 | prison towers, engines |

**Light levels to build for** (lux on the ground or a table): main street 5 to 10, small town street 1 to 3, alley 0.1; shop 80 to 150, office 60 to 100, bank lobby 100, home with electricity 20 to 50, saloon 10 to 20, farmhouse with one lantern 2 to 8, church at night 15, jail corridor 10.

**Rules**
1. Every light has a visible source. No fill lights and no ambient boost: bounced light is Lumen's work. If a room is too dark, add a lamp that would be there or a paler wall.
2. Walls of the time are smoke-stained cream or green, reflectance 0.35 to 0.55; ceilings 0.6 to 0.7; dark wood 0.08. Pure white kills the mood and doubles the bounce.
3. Bulbs glow with their own luminance: 25 to 60 W frosted 20,000 to 80,000 cd/m2, opal globe 2000 to 5000, parchment shade 300 to 1000, lit blind seen from outside 40 to 120.
4. One room, one shadow story: at most two or three lamps that matter. A street shows darkness between its pools.
5. Under MegaLights all lamps cast shadows. Without it keep shadows for the 6 nearest: set `MaxDrawDistance` and cast shadows only from lamps above 400 lumens.
6. Emissive meshes light nothing by themselves at small sizes: pair neon and windows with a rect or point light.
7. Rooms by day live from their windows. Put no light behind windows; keep walls 20 cm thick or more, or Lumen leaks.

## Quality per preset
`Config/DefaultBCEnvironment.ini` holds the numbers with reasons. Lumen, shadow and MegaLights basics stay in `DefaultScalability.ini` and `UBCGameUserSettings`.

| | Low | Medium | High | Ultra | Cinematic |
|---|---|---|---|---|---|
| Global light | Lumen software | Lumen software | Lumen hardware | hardware, hit lighting | as Ultra |
| Lamps | shadowed by distance | shadowed by distance | MegaLights, 4 rays | MegaLights, 4 | MegaLights, 8 |
| Sun shadow | VSM | VSM | VSM, bias -0.5 | VSM, bias -1.5 | VSM |
| Cloud shadow on the ground | no, sun dimmed | yes | yes | yes | yes |
| Steps through a dust wall | 14 | 20 | 32 | 48 | 80 |
| Volumetric fog to | 50 m | 70 m | 100 m | 140 m | 200 m |

**For the core lead**: Unreal 5.8 has a cheaper final gather for its Medium level ("Lumen Lite", `r.Lumen.FinalGatherMethod 0`, reported as twice as fast as High). `GlobalIlluminationQuality@1` in `DefaultScalability.ini` forces the older screen probes instead. Measure both on the Mac.
MegaLights leaves the sun to virtual shadow maps; `r.MegaLights.DirectionalLights` is off by default in 5.8 and should stay so.

## Tuning
- Console on the host: `BC.Weather DustStorm 300`, `BC.Weather Storm 0 now`, `BC.Weather auto`, `BC.Weather strike`, `BC.Time 18.5`.
- How often: tables at the top of `BCClimate.cpp`, then `python3 assets-src/environment/check_climate.py`. Boise City gets about a hundred dusty spells in two years, Dallas two.
- What lies on the ground: `StepGround`. How thick the air is: `Extinction`; visual range in metres is 3.9 divided by it.
- Look of wall, clouds, water: `bc/environment_shaders.py`, then `assets-src/environment/check_shaders.py`, then `build()`.
- Picture: `FilmLook 0` turns the period grade off, for judging materials.

## Check when compiling
Written from memory; the documentation site could not be opened, only searched.
- `UVolumetricCloudComponent`: `ShadowReflectionViewSampleCountScaleValue`, `bUsePerSampleAtmosphericLightTransmittance`.
- `UExponentialHeightFogComponent`: `SetVolumetricFogScatteringDistribution`.
- `UDirectionalLightComponent`: `bPerPixelAtmosphereTransmittance`, `CloudShadowOnSurfaceStrength`, `CloudShadowOnAtmosphereStrength`.
- `UStaticMesh::BuildFromMeshDescriptions` with `bFastBuild` in a packaged game; `UStaticMesh::NeverStream`, `bSupportRayTracing`.
- `UPrimitiveComponent::bVisibleInRayTracing`, `bHiddenInSceneCapture`; `AActor::bIsSpatiallyLoaded` set in the constructor.
- `UTickableWorldSubsystem::DoesSupportWorldType` as a const override; `FPostProcessSettings` names, above all `LumenSkylightLeaking`.
- Python: the source texture property of `VolumeTexture` (three spellings are tried); pins `Conservative Density`, `UVs`, `ViewportUV`, `Color`; `additional_outputs` of Custom nodes; `BlendableLocation` names; the collection parameter must have found its id (a black sky or no wind means it has not: open the material and compile).
- Volume material under Substrate: extinction goes into the Subsurface Color pin and relies on the automatic conversion. If clouds are missing, use a Substrate Volumetric-Fog-Cloud node.
- Resources inside shader structs (`FFront.N`): fine in DXC; watch the Metal compiler.
- Fog density: extinction per metre = 0.0693 x `FogDensity`. Check: at `DustStorm` a pole 40 m away is almost gone.

## Test plan
1. `python assets-src/environment/check_almanac.py`, `check_climate.py`, `check_shaders.py` (no Unreal needed).
2. Editor: move `PreviewHour` through the day, compare the four reference frames, then `PreviewWeather`.
3. Two clients, `Net PktLag=100 PktLoss=2`: `BC.Weather DustStorm 300`; both stand at the same post and call out when the wall reaches it: within half a second. Same for one lightning bolt over a landmark.
4. Join in progress inside a storm: wall, wet ground, snow, cloud cover right in the first second, no replay of old flashes.
5. Six clients spread over the map: different weather each; `stat net` stays under 200 B/s for this component.
6. `BC.TimeScale 3600` for a year: no stuck fronts, seasons turn, no hitch above 20 ms except on jumps.
7. Setting "Bright flashes" below 100: one soft swell instead of flicker.
8. Disconnect and return, then save and load, during forced weather: it goes on for the time that was left.
9. Drive into the wall at 100 km/h: no pop where fog takes over, no rain or soil indoors, lamps come on.
10. Profile at sunset in Dallas in the rain: High within 16.6 ms on an RTX 4070 at 1440p. Suspects in order: shadow depths, clouds, front volume.

## Others must provide
- **Materials (core)**: snow in the masters. Read `SnowCover` from `MPC_Environment`; `SURFACE` in `environment_shaders.py` shows a way.
- **World**: call `populate(ctx)` of `bc/environment.py`; the actor carries the tag `BCGenerated:environment`.
- **Buildings**: real wall thickness, roofs that block rays from above.
- **Audio**: rain, wind, dust roar, thunder near and far (nearer than 1.5 km cracks, farther rolls), twister.
