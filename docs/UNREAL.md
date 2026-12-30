# The Unreal Engine version (this is the game)
Decided by Matthew on 30 December 2026: the game is made in **Unreal Engine 5.8**. Priorities, in order: **1. graphics realism, 2. seamless multiplayer for up to six people.**
The browser version is frozen on branch `web-prototype`. Its code in `src/systems` stays only as a reference for designs. `src/data` and `src/content` remain the source of the map,
missions and residents, exported by `node tools/export-data.mjs`. `docs/WORLD.md`, `docs/HEISTS.md`, `docs/systems/cast.md` and the content rules all still apply.

> **Swarm agents:** the jobs *economy and interaction, missions and cutscenes, residents and places, interface, environment and lighting, sound, townspeople* are being built by TEAM B. If your job is one of these and your instructions do not say you are in TEAM B, change nothing and finish at once with "covered by team B".

## Learned from real builds on 5.8.2 (keep to these)
- Run `python3 tools/unreal-lint.py [module]` before you report: it checks most of this list.
- Blueprint-visible properties cannot be `int8` or `uint16`: use `int32`, `uint8`, or leave the property out of Blueprint.
- Qualify names from `BCInput` and other small namespaces (`BCInput::Move`): short names clash with engine ones.
- Include `GameplayTagContainer.h` wherever `FGameplayTag` appears. Never rely on another header.
- `Controller->GetPawn()` gives a `TObjectPtr`: in `a ? b : Controller->GetPawn()` wrap it, `ToRawPtr(Controller->GetPawn())`.
- Any file that uses `MARK_PROPERTY_DIRTY_FROM_NAME` includes `Net/Core/PushModel/PushModel.h`, and its module lists `NetCore`.
- No `/*` inside a comment (`UI/*.png`). A local or parameter may not have the name of a class member: shadowing is an error.
- Path-following results need `Navigation/PathFollowingComponent.h`. `FKey` needs `InputCore`, `FUniqueNetIdWrapper` needs `CoreOnline` in Build.cs.
- `FPostProcessSettings::FilmGrainScale` is an `FVector2f`. A `for` over an iterator that always breaks is an error: use `if (TActorIterator<T> It(World); It)`.
- `DefaultScalability.ini` may only hold variables that the engine marks as scalability variables; set others in `UBCGameUserSettings`.
- Importing people: the front of a model arrives as +Y, so `MeshYaw=-90`. Save the whole generated folder, or skeletons are gone after a restart. `get_used_textures` lists engine blanks too and needs a renderer (`-AllowCommandletRendering`). `PreSkinnedPosition` reaches pixels only through a `VertexInterpolator`; the noise input is called `World Position`; an ORM default must be a linear texture.
- An enum `EBCThing` and a struct `FBCThing` get the same Python name: give one a `ScriptName`.
- Only call an interface function that already exists in the interface header.
- Do not touch private members of engine nodes; go through a setter or the property system.
- The `.cpp` files of a module are joined and compiled as one. Two helpers with one name at the top of two files clash, and so does a local with the name of a constant at the top of another file.
- Text formats are checked while compiling: `%s` wants `*String`, `%d` a 32-bit number, `%lld` a 64-bit one; a missing or extra argument is an error.
- No sums of two different enums: cast one to `int32`.
- No `TMap` or `TSet` over the network, no container inside a container in a `UPROPERTY`.
- A header that names a class which is not written yet stops every module. Write the class, even if small, before you mention it.

## Who leads the build
**Contributor 2 leads the Unreal build: compiling, fixing, integration, engine settings and what to build next.** Where they and the cloud swarm disagree, they decide.
- The swarm (Matthew's cloud session) keeps writing first drafts of code, art and story, and pushes them to `main`. It cannot compile.
- Contributor 2 compiles, and may fix **any** file to make it build, whoever wrote it. Push fixes to `main` early and often in small commits, so the swarm does not write on top of broken code.
- The newest unfinished swarm work is on branch `swarm-wip`, refreshed about every 10 minutes. Not reviewed; use it to look ahead.
- Requests to the swarm go in `docs/REQUESTS.md`: what to write, change or stop. It is read at least hourly.

Suggested first goal: the project opens and compiles with `BCCore` alone (remove other modules from the `.uproject` until each one builds), then add modules one by one: character, world, vehicles, online.

## What can be tested where
First build, 30 December 2026: the project shell and the first `BCCore` compile and run on 5.8.2 on the build computer. Drafts written since then are not compiled; error reports arrive in `docs/CONTRIBUTOR2.md`.
The cloud machine has no Unreal and no graphics card. Code written there is **not compiled** until someone builds it on a computer with Unreal. So:
- Write conservative C++ against APIs you are certain exist in 5.8. If you are unsure of a signature, choose the older, stable API. Never invent engine functions.
- List every engine API you were not sure about in `docs/unreal/<module>.md` under "Check when compiling".
- Say "written, not compiled" in reports. Never claim something works in Unreal without a build.

## Set up a computer
**Main build computer: contributor 2's**, which already has Unreal installed (Matthew, 30 December 2026). macOS 27.2.1, Apple M5 Max (18 CPU cores, 40 GPU cores), 64 GB memory, Unreal Engine 5.8.2 (launcher build), Xcode 27.3.
If their engine version is not 5.8, they decide whether to install 5.8 or move the project. Matthew also has an M5 Max MacBook Pro, which joins later as a second machine. **So both leads play on an M5 Max: that is the machine to build and tune for.** Weaker Macs, such as a base M5, get their own lighter settings and come second.
1. Epic Games Launcher: install Unreal Engine 5.8. On a Mac also install the Xcode version Epic lists for 5.8 and open it once; on Windows, Visual Studio with "Game development with C++". Git with Git LFS, Node.js, about 200 GB free.
2. `git lfs install`, clone the repository, then run the build script in `unreal/BonnieClyde/Scripts/` or open `unreal/BonnieClyde/BonnieClyde.uproject` and let it build.
3. In the editor run `Content/Python/build_all.py` (Tools, Execute Python Script). It imports the models and builds materials, Blueprints, input and the map.
4. For Claude to build and fix compile errors itself, connect that computer to the session through the Claude desktop app: Settings, Claude Code, Remote Control, and add the project folder.

### Mac rules
Epic's documentation lists Nanite and virtual shadow maps as beta, and hardware ray tracing and MegaLights as experimental, on Apple Silicon. So every feature needs a working fallback chosen by device profile, not by hand: hardware Lumen then software Lumen, MegaLights then ordinary shadowed lights, strand hair then cards. Metal SM6 only. No DirectX-only or Windows-only code outside platform guards. File names are case-exact. Main target: 60 fps with TSR on an M5 Max at Ultra, and a 30 fps cinematic level with everything on. A base M5 should reach 60 fps at its own lighter level.

A packaged dedicated server needs an engine built from source; a game hosted by one of the players does not.

## Everything is text
`.uasset` and `.umap` files can only be made by the editor. Agents deliver C++, `.ini`, Python editor scripts in `Content/Python/bc/<module>.py` (each exposes `build()`, safe to run again; `build_all.py` runs them in order), data and source art. Generated assets go under `/Game/Generated/<Module>/`; nobody edits those by hand. Hand-made work goes elsewhere.
Blueprint subclasses are created by scripts only to hold asset references and tuning.

## Modules (`unreal/BonnieClyde/Source/<module>`)
Every module may depend on `BCCore`. Depending on another gameplay module needs an interface in `BCCore/Public/Interfaces/`; talk through `UBCEventSubsystem` and interfaces, not casts. The core lead (integration agent) owns `BCCore`; ask for changes in your report, except that each module adds its own interface header `BCCore/Public/Interfaces/BC<Module>Interface.h` and its own tag file `Config/Tags/<module>.ini`.
| Module | Contents |
|---|---|
| BCCharacter | Player and AI character, camera, movement, switching, cover, swimming, down and revive, cast play styles, animation, look |
| BCVehicles | Chaos vehicles, seats, damage, fuel, trains |
| BCCombat | Gameplay Abilities, weapons, damage, explosions, destruction |
| BCWorldGen | Landscape, roads, rivers, towns, buildings, interiors, foliage from data, World Partition |
| BCAI | Pedestrians (Mass), State Trees, traffic, gang, animals |
| BCLaw | Witnesses, heat, police, manhunt | 
| BCEconomy | Money, robbery, shops, items, safehouses |
| BCMissions | Mission runner for the exported missions, encounters, cutscenes |
| BCLife | Named residents, routines, memory, places that change |
| BCInteraction | Prompts, doors, pickups, carrying |
| BCOnline | Hosting, joining, sessions, saving, reconnecting |
| BCUI | HUD, map, menus | 
| BCAudio | MetaSounds, music, voices, radio |
| BCEnvironment | Sun, sky, weather, seasons, dust storms, post processing |
| BCMinigames | Minigames |
| BCEditor | Importers and generators that need C++ |

## Multiplayer rules (binding)
1. The server owns the truth. Clients send intentions (`Server` RPCs, validated) and predict only their own movement, driving and firing. Everything visible has a replicated state that a late joiner receives in full: no gameplay state that exists only in a multicast.
2. One to six players, a listen server or dedicated. Solo is a listen server with no guests, so there is one code path. Players may be anywhere on the map: World Partition streaming sources and AI budgets count every player.
3. **Seamless** means: join by invite or code at any time, no lobby reload, no rubber-banding at 100 ms and 2% loss, smooth cars with two people inside, 30 s grace to reconnect to the same character, the host leaving hands the game to another player if at all possible, otherwise it ends cleanly with a save.
4. Movement uses `UCharacterMovementComponent` with saved moves for sprint, cover and climbing. Shooting uses Gameplay Abilities with prediction and server rewind within 250 ms. Cars are simulated by the driver's machine with server checks and smoothed for others.
5. Replication is budgeted: push model properties, dormancy for parked cars and doors, relevancy by distance, no Tick replication of cosmetic values. State your bandwidth estimate per player.
6. Test plan per module: with 2 and 6 clients, `Net PktLag=100 PktLoss=2`, join in progress, disconnect.

## Realism rules (binding)
Lumen with hardware ray tracing, Nanite on every opaque static mesh, Virtual Shadow Maps, MegaLights, Substrate materials, TSR, volumetric clouds and fog, strand hair, physically measured light units and exposure. Metric scale. Targets: the Mac rules above, and 60 fps at 1440p with TSR on an RTX 4070 at High.
Judge against photographs of the period, never against other games. Every surface has history: dirt, wear, repair, sun-fade.
Assets are ours, made in Blender (`docs/BLENDER.md`), plus the approved exceptions in `docs/ASSETS.md` (MakeHuman base body for people; ElevenLabs for speech and audio that needs higher quality). Recordings in `assets-src/audio/recordings` replace synthesised versions of the same name; never overwrite them. Do not use Fab, Megascans or MetaHuman content unless Matthew or contributor 2 approves it.

## Coordinates
Data: metres, +x east, +z south. Unreal: centimetres, X north, Y east, Z up, so `X = -z * 100`, `Y = x * 100`. The exporter writes these as `ux`, `uy`.
