# Building with Unreal 5.9

**31 December 2026: the editor compiles with 5.9 and Xcode 27.3 without an error.** Not yet known: the game target, assets by Python, the maps, the app.
For whoever builds on a computer with 5.9 (first: Matthew's Mac). The code must keep compiling with 5.8.2, which contributor 2 uses. Written 31 December 2026 without the engine.

Marks: **C** = in Epic's pages. **R** = reported by other projects or in Epic's forum, read as search summaries only. **G** = our guess.

## What was compared
- Epic's 5.9 release notes, and the reference pages of 5.8 and 5.9 side by side: about 545 C++ types that our code names, and 183 Python classes that our scripts name.
- Result: no function, header path, module or Python name we use was found to be gone. The few changed signatures (below) still accept our calls.
- The comparison cannot see: engine source, behaviour behind unchanged names, about 160 names without a page (mostly enums, macros and maths types), Python enum values. Epic's list of console variables is the same text for both versions, so it proves nothing.

## Changed for 5.9
- The three `Source/*.Target.cs`: `IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8`, so that 5.9 keeps the includes that 5.8 gave us. `DefaultBuildSettings` stays `Latest`: an installed engine can refuse older settings, and other projects report that the newest one (V8) only leaves out `Tests` folders at the root of a module (R). We have none.
- No `#if` for the version was needed. If you add one: `#include "Misc/EngineVersionComparison.h"`, then `#if UE_VERSION_OLDER_THAN(5, 9, 0)`.

## Branch `next`, checked 31 December 2026, 10:00 UTC (read, not compiled with 5.9)
All that is new since `c65e93fa`, the state that compiled with 5.9, up to `next-compile-4` (`2b0b4ca7`) and the open work in `next`: about 580 types and 184 Python classes compared.
- Nothing found that would stop the compiler. Two warnings mended: `FMath::CountBits` of 64 bits is now `CountBits64` (`BCVehicleSeats.cpp`, `BCMindTalk.cpp`). `next-compile-2` and `next-compile-4` still have both; they only warn.
- `tools/unreal-lint.py` now reports known names that 5.9 renamed or dropped (kind `5.9`).
- Not to be checked from Epic's pages: `FWorldPartitionStreamingQuerySource` (`BCGroundRescue.cpp`) and the car component have none; console variables; warnings, which the pages do not show.

## If the build stops
| Symptom | Cause | Fix |
|---|---|---|
| Engine headers, `Engine/Source` or templates are missing | A launcher older than 0.132.0 installed only "Core Components" (R, Epic's release thread) | Epic Games Launcher, Library, 5.9, "Manage modules and plugins": turn on Engine Source, and Templates & Feature Packs. Only the owner can click this |
| `Platform Mac is not a valid platform`, or a complaint about the SDK or Xcode version | Epic recommends Xcode 26.1.1 for 5.9 and says 26.4 does not work (C). Xcode 27 is not mentioned. 27.3 works with our 5.8.2 | Read the allowed versions in `Engine/Config/Apple/Apple_SDK.json`. Ask the owner before installing a second Xcode or changing the engine's file |
| Errors or warnings inside engine headers only | Compiler newer than the engine expects (G) | Same as above; send the first error, do not edit our code for it |
| `Failed to finalize the .app with Xcode` (game target) | Known with 5.8 and Xcode 27 (R, and seen by us) | `build_mac.sh game` repeats the step outside the accelerator. If 5.9 words the message differently, change the `grep` there |
| `modifies the values of properties` or `build products in common with UnrealEditor` | A target setting differs from the installed engine | Set `IncludeOrderVersion` back to `Latest` and check that `DefaultBuildSettings` is `Latest` |
| `[Upgrade]` notes, or a window at the start that offers to upgrade the target files | The include order is older than the engine (R) | Harmless. If a window blocks an unattended start: include order to `Latest`, then repair missing includes one by one |
| `static_assert` or "immediate function" at `Printf`, `UE_LOG`, `checkf` | 5.9 refuses an `enum class` as a number (C); 64-bit values with `%d` fail too (R). Our 886 calls were searched, none found | `static_cast<int32>(Value)`, or `%lld` for 64 bits |
| `no matching function` at `EnumHasAnyFlags` and the like, or at `TEnumAsByte` | Both now take only enums, `TEnumAsByte` only plain ones (C). We use neither by name | Pass the enum itself |
| Incomplete type, undeclared name | An include that another header used to bring along | Include the header named on the type's reference page |
| A deprecation warning stops the build | `TIsArray`, `Templates/IsArray.h`, `HasReceivedEffectWithPredictedKey` are deprecated (C); we use none | Follow the message, keep the old call for 5.8 behind the version check |
| Plugin not found: `Iris`, `MassCrowd`, `MassAI` or another | Module pages exist in both versions for all but `Iris` (no page in either) | Look in `Engine/Plugins`. If a plugin is really gone, tell contributor 2 first: 5.8 still needs the line in the `.uproject` |

### Changed signatures we touch
All compile as written, by their documentation: `FJsonObjectConverter::JsonObjectToUStruct` and `JsonObjectStringToUStruct` have new optional arguments at the end; `ULandscapeLayerInfoObject::SetPhysicalMaterial` takes a plain pointer; the `FCompactPose` form of `BlendTwoPosesTogether` is gone, we use the `FAnimationPoseData` form.

### Parts that lean on engine internals
- **Cars**, `BCVehicleMovementComponent.cpp`, `CreateWheels`: rebuilds the wheels inside `VehicleSimulationPT->PVehicle`. The pages of `FSimpleWheelSim`, `FSimpleSuspensionSim` and `FSimpleWheeledVehicle` name the same functions in both versions. If it fails all the same, put the block from `FBodyInstance* Body` on behind the version check; cars then drive with the wheel numbers of the class defaults. For a first look only.
- **Motion matching**, `BCMotionMatching.cpp`: set `bMotionMatching = false` in `BCCharacter.Build.cs`. The older blending takes over.

## When it runs
| Symptom | Cause | Fix |
|---|---|---|
| "Made with a different version" when the project is double-clicked | `EngineAssociation` is `5.8` | Our scripts pass the project to the engine directly. Leave the line while contributor 2 has 5.8 |
| 5.8 cannot open an asset | 5.9 saved it; older engines cannot read it (R) | **Never commit generated `.uasset` or `.umap` files from 5.9.** Each computer makes its own |
| Two players cannot join each other | One app is from 5.8, one from 5.9 | Both use a copy of the same app |
| Sun shadows softer or blurred at Low and Medium | These levels now use Stochastic PCSS (C), so our `SMRT` lines for the sun may do nothing there | Find the variable in `Engine/Config/BaseScalability.ini`, `ShadowQuality@1`, and set the old method in our `DefaultScalability.ini` |
| Colours differ | Volumes now take the tone curve from the project settings (C) | Project Settings, Rendering, Default Settings, Tone Curve: Filmic |
| Reflections or bounce light differ | Lumen's separate ray tracing switches are gone, only `r.Lumen.HardwareRayTracing` counts (C). We set that one | Check `r.Lumen.HardwareRayTracing.LightingMode` in the console |
| A console variable is unknown | Known renames: `r.MegaLights.MinSampleWeight` and `r.MegaLights.LightAttenuationFalloff` are now `r.LightCulling.*` (C). We use neither | Look the name up in the console |
| Old ray traced shadows, ambient occlusion or translucency missing | Switched off unless `r.RayTracing.<Name>.Supported` is set (C). We use none | Nothing to do |

## Asset scripts
- Python is 3.13.17 (C). All scripts compile with 3.13 without warnings.
- `LevelEditorSubsystem.load_level` has a new argument whose default discards unsaved changes (C). `world.py`, `missions.py` and `metahuman.py` call it: if something made just before is missing, save before that call.
- Interchange, Substrate and the material nodes: no renamed class or property found among those we use. If one fails, print `dir()` of the object and use `hasattr`, so that 5.8 keeps working.
- MetaHuman: Epic lists a crash when the Anim Mixer and UAF plugins are both on (C). We use neither.
