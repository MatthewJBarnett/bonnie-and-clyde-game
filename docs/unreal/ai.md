# BCAI: people, crowds, gang, traffic
Written, not compiled. All C++ passes a type check with clang against a hand-made imitation of the engine headers, as single files and as one unity file: that finds our own mistakes, not wrong guesses about the engine. The pavement graph was tried in Python on the real `network.json` and `lots.json`: one connected net, all 1488 doors reachable, 64 to 97% of planned walks possible. Animals (`Animal*`) are not covered here.

## Design
| File | What it does |
|---|---|
| `BCLaneGraph` | Roads, turns, pavements, doors and kerb parking, built on every machine from `Content/Data/World/network.json` and `lots.json`; else from an always loaded Zone Graph; else from `world.json` |
| `BCCrowdSubsystem`, `BCCrowdFragments` | Up to 4200 residents as Mass entities, drawn as GPU-animated instanced skinned meshes |
| `BCPeopleSubsystem` | Makes, finds and tidies full characters; gathers the players; budgets |
| `BCNPCCharacter`, `BCNPCController`, `BCNPCAnimInstance` | One full person |
| `BCBrainComponent` (+ `BCBrainCombat.cpp`) | Facts, decision tables, all behaviours, tactics |
| `BCStateTreeNodes`, `BCAIAssetBuilder` | State Trees made from the same tables |
| `BCPerceptionSubsystem` | Sight with a budget and memory, sounds, witnesses, faces, turns to shoot, cover queue |
| `BCStaffSubsystem` | Clerks, tellers, guards and customers in open buildings near players |
| `BCGangSubsystem` | Companions, orders, loyalty, saving |
| `BCTrafficSubsystem`, `BCTrafficVisual` | Ambient cars, parked cars, computer drivers of real vehicles |
| `BCMindCore`, `BCMindDeeds`, `BCMindSave` | People who want something: goals, plans, deeds, hearsay, days. No engine in it. **`docs/MINDS.md`** |
| `BCMindSubsystem`, `BCMindBody`, `BCMindTalk`, `BCMindData`, `BCMindDev` | The same people in the world: what they can learn, their bodies, their talk, their files, `BC.Mind` |
| `BCPopulationBubble` | One actor per player: traffic near them, and their requests |
| `BCAIWorldComponent` | On the game state: shared state, and the front door `IBCAIService` |

**The crowd is a function of time.** A resident has a seed, a home and up to ten doors within reach. Time is cut into walks of 190 to 400 s. Whether they go out depends on how busy their town is, where they go on the hour and their habits (worker, shopper, homebody, night owl, loafer). Everybody works out the same street from server time, so it costs no bandwidth and late joiners see it at once. The server shares only: how busy each town is, once a minute; the last 24 scares; who is a full character or away. A scare makes everyone in range look, then run on or back along their own way to a door. Friends (one in four) walk in pairs.

**Becoming real.** Within 17 m of a player (further when they move fast, and along the line of an aimed gun) the server replaces the figure by a character with the same body, clothes, height and place. It goes on following the plan, so it can go back beyond 26 m without a jump. Clients keep the figure until the character has arrived.

**Deciding.** The brain refreshes 18 facts (`EBCFact`) and the first true row of the role's table wins. `ST_Civilian`, `ST_Clerk`, `ST_Guard`, `ST_Police`, `ST_Gunman`, `ST_Companion` hold the same rows as states and may be changed by hand; without them the table runs in code.

**Fighting.** Think, take cover (low, or a corner to step out from), hold and peek, advance, flank (one in three when three or more fight one target), fall back, hunt, give up. At most four, plus one for every five attackers, may shoot at one player at a time. Nerve = bravery + health + friends - fear - suppression. Shots, wounds and health are `BCCombat`'s (`AttackTarget`).

**At gunpoint** a person fights, runs, cowers or raises their hands, by role, arms, bravery, sympathy, the number of guns and the cast mod `crowdControl`. Then: rob, take hostage, make lie still, send away.

**Traffic.** Cars follow lanes with a distance-keeping model, slow for turns, take junctions first come first served, brake for people and trains, pull over for sirens, sound the horn when stuck, use hand signals and stop short of closed roads. Breakdowns are off (`BreakdownPerMinute` 0). Where cars are parked the lane lies nearer to the middle (`LaneOffset`), so that traffic passes them with 40 cm of air; nobody turns into a dead end; new cars appear only where no player can see them within 260 m. A picture and the real car it becomes share number, colour, dirt, driver and pace (`BCTraffic`). A car becomes a real vehicle with a real driver when a player comes within 9.5 m on foot, could hit it within 1.5 s, or aims at it; beyond 90 m it turns back. Parked cars do the same.

## Interface
`BCCore/Public/Interfaces/BCAIInterface.h`; events in `Config/Tags/ai.ini`.
- `IBCAIService::Get(this)`: stimuli, witnesses, `SpawnNPC`, crowd on a ray or in a radius, gang orders and loyalty, road points and routes, `CloseRoad`, `SpawnDrivenVehicle`, `DriveTo`, `GetTraffic` (for sound). `SpawnNPC` and transforms: standing on the ground.
- `IBCAIPerson` on every person: state, `CommandMove`, `CommandBehavior`, `ReleaseCommand`, `SetEnemy`, `Say`, `GetActions`, `DoAction`. While a command holds, the person does not shoot.
- `ABCPopulationBubble::GetLocal(this)->OrderGang(...)` and `ActOnPerson(...)`: a local player's requests, for the HUD.
- `UBCAIWorldComponent::Companions`: the gang panel, on every machine.
- Loyalty 0 to 100, starts at 60: reviving +8, being shot by the crew, dead bystanders -6, dead comrades -8, left bleeding -6 every 10 s, `BC.Event.Economy.Split` (Amount = cents each) up to +12. Below 22 they grumble, below 8 they leave in a quiet moment, below 2 they betray.
- Residents (`BCLife`) keep their own counters: `GetKeeper` is asked before a clerk is placed, `TalkTo` before ordinary small talk.

## Network model
- Server decides everything about people. Clients get: identity once, behaviour, aim pose, seat, captor, last line with its time, movement at up to 20 Hz within 160 m. All are state; a late joiner sees hands up, hostages, people in cars and bodies as they are.
- Traffic: id, lane, next lane, distance, speed and time, 16 bytes a car. Sent only when the receiver's own calculation is off by 45 cm near, 110 cm at 60 to 150 m, 260 cm beyond. Corrections are blended over about a third of a second.
- Estimate per player: crowd under 0.3 KB/s, traffic 1 to 3, full people 10 to 18 in a busy street.
- Requests: six a second, checked for distance and state on the server.
- A different street graph on a client is logged as an error with both checksums. The crowd then differs, characters do not.

## Budget for six separate players
66 characters from the crowd (14 each), 38 staff, 110 in all (64 for one player alone, 14 more for each friend); 24 moving cars round a player, 130 in all; `bc.AI.Share` lowers cars and passers-by while the computer is too slow; 48 sight traces and 2 cover searches a frame; 1 ms a frame for planning walks; characters beyond 45 m move at 30 Hz, beyond 90 m at 10 Hz. All in `UBCAISettings` (`[/Script/BCAI.BCAISettings]` in `DefaultGame.ini`).

## Tuning
Crowd size `CityPeoplePerKm TownPeoplePerKm CountryPeoplePerKm MaxPeople`; hours in `GetActivityWanted` and `DoorAppeal`; traffic `CarsPerPlayer ParkedSpacing BreakdownPerMinute`, shares per model in `bc/ai.py`; guns in `BCAITypes.cpp`; lines in the data bucket `dialogue_barks` `{role,event,lines}`.

## How many people are in the street (31 December 2026, written, not compiled)
**Why Main Street was empty.** Grapevine is not in the list of towns (`locations.json` has five), so the crowd took it for open country: 1.5 people for a kilometre, 13 residents in all, two in sight at noon. Of the 114 people with names only three are in Grapevine at noon, all inside the store. Nobody ever stayed anywhere: they walked from door to door. The drawing distance (220 m) and the limits were not the reason, and `BC.Look` switches no people off; but it puts the clock forward, and the crowd went on for three to six minutes by the hour before, as after every sleep in the game.

**Now.** Grapevine, Stringtown and Kilgore are towns (found in `lots.json`). `tools/street-spots.py` writes 4,054 places to stay from the real houses and street furniture (`World/street_spots.json`; run it again when those change): benches, chairs, walls, shop doors, corners for two; the game adds the near side of parked cars. Each belongs to one resident, who goes there four times out of five and stays a minute or two. Small towns have a day of their own, Saturday times 1.4, Sunday less. When the clock is put forward the street is planned anew at once.

| Main Street, in sight from the place of `street_noon` (computed, mean and range) | Before | Now | Most within 17 m |
|---|---|---|---|
| Weekday 9:00 | 2 | 12 (6 to 18) | 6 |
| Weekday 12:30 | 2 | 23 (14 to 34) | 10 |
| Weekday 18:50 | 2 | 7 (3 to 13) | 2 |
| Weekday 21:30, 2:00 | 1, 0 | 2, 1 | 2 |
| Saturday 12:30 | 2 | 30 (19 to 41) | 11 |
| Cars past the bank in a minute, day (Saturday) | 4 | 4 to 5 (5 to 6) | |
| Out on 100 m of street at 12:30: Dallas / Joplin / Boise City | 6 / 3 / 2 | 8 / 5 / 3 | |

**Cost** (estimate): the people of the crowd 0.01 ms each and nothing while they stay; three to five more full characters at noon than before, at most 14 as always: 1 to 1.5 ms. Two more clips in each crowd bank (`ai.py` must run again; until then they stand at the bench). Numbers: `PeoplePerKm`, `TownPeoplePerKm`, the table `Hours` in `GetActivityWanted`. There is no wagon among the vehicles, so only cars pass.
**Look at first:** do people sit on the bench and not in it, do backs meet the wall, does anybody stand on an awning; more witnesses at the bank than before.

## What others must provide
- **Core**: `DefaultEngine.ini`: `[/Script/NavigationSystem.NavigationSystemV1] bGenerateNavigationOnlyAroundNavigationInvokers=True`, `[/Script/NavigationSystem.RecastNavMesh] RuntimeGeneration=Dynamic`.
- **World**: a `NavMeshBoundsVolume` over the whole map in `BC_World`. Without navigation people walk straight lines and slide along walls. Ground must block `ECC_WorldStatic`.
- **Townspeople art**: `DA_Body_<look>` for the ids in `bc/ai.py`, outfits as skinned pieces, **hats as skinned pieces `outfit_<name>_hat`** (rigid hats are not shown on townspeople); clips at least `idle walk run talk sit cower hands_up aim_pistol aim_rifle down`, better also `look write phone drive death`. Without clips they stand still in their rest pose.
- **Materials**: cloth of townspeople may read custom primitive data 16 to 19 (full characters) and per-instance custom data 1 to 4 (crowd) as two colours and two free numbers; slot 0 is dirt in both. Usage "instanced skinned meshes" on.
- **Audio**: `GetTraffic` for engines, horns and the steam of broken cars; `BC.Event.AI.Speech` for voices.

## How people move and look (BCNPCAnimInstance, BCNPCLife)
Written, not compiled. Everything is worked out on each machine for the eye; nothing is sent, nobody decides anything because of it.
- **Steps:** a still clip always runs, the walk or run is mixed in by share, and step length times cadence equals the speed over the ground, with the height and hips of the person. Four ways each (ahead, right, back, left); without those clips ahead only.
- **Feet:** on standing, stopping and turning each foot stays where it is until it takes a step of its own. Uneven ground: two traces per person, eight times a second.
- **Near (22 m, drawn):** lean, bent backs by age, looks at speakers, players and neighbours, a start at shots, explosions, horns and runners who come too close, other ways to wait. **Face (12 m):** lids, darts of the eyes, brows, mouth by the letters and `GetVoiceLevel`.
- **Crowd:** everybody walks at the speed of one of four walks (`BCCrowdWalks` = `WALK_RATES` in `ai.py`).
- Stand-in simulation, slide of the standing foot, before / after: start 15 / 3 cm, stop 19 / 1 cm, turning 120 degrees on the spot 24 / 0 cm, walking at 40 cm/s 53 / 5 cm per metre, running at 390 cm/s 17 / 10 cm per metre. Walking at 80 cm/s and faster was good for a man of average size (3 cm per metre) and is about 4 now; for tall ones 5.4 / 3.7.
- `bc/ai.py` must run again: new clips, ages, and the rates of the crowd's walk. Until then the crowd slides about as much as before, everything else works.
- Horns reach every machine: `BC.Event.VehicleFX.Horn` for players' cars, `GetTraffic` for ambient ones.

## What people do with their hands (BCNPCActs, 31 December 2026, written, not compiled)
Picture: `shots/art/street_acts.jpg` (rendered in Blender with our people and the real clips, not in the game).
- **`IBCAIPerson::ShowAct(word)`** (server, replicated once per change) shows a trade or pastime while somebody is calm and on the spot. Words are those of `do` in `residents.json` and ours; the table is `BCNPCActs.cpp`. A word without a clip shows nothing. It never changes what they decide, except that something done sitting makes them look for a chair.
- **Who calls it:** `BCLife` when a resident has arrived (`do` of the day), the minds of BCAI on their errands (`count write work`), arrested people (`cuffed`). `ReleaseCommand` ends it. Missions may call it: `unlock` for the filling station, `sweep`, `tyre`, `hang`.
- **By themselves:** on a chair by age, sex, hour and season they doze, fan themselves (May to September), read, sew. Men lean at a wall for one to two minutes. Heat: sweat off the brow. Men touch the hat to a player who comes near. Nothing of that while a command is active or for 40 s after a bang (sitting ones).
- **Talk in twos and threes:** who speaks follows from the server clock and the group, 3.8 s a turn; the others look at the speaker, nod, shrug, laugh. Not when a player stands with them.
- **Things in the hands** (`SourceArt/people/act_*.glb`): one static mesh for each acting person within 42 m, placed from the palms in every frame, loaded with the clothes. Gone when the act ends or they fall.
- **Fear** (31 December, not compiled; `ChooseFear` in `BCNPCLife.cpp`). How it was and what it is now:

  | Moment | Before | Now |
  |---|---|---|
  | Hands up | `hands_up` in a quarter of a second, everybody at once and alike | they understand after 0.06 to 0.7 s, start (`fear_start`), then high, half high (`fear_low`) or behind the head (`fear_head`), each at their own pace |
  | A gun comes closer than 2.4 m | nothing | a step or two back if there is room; looks at the door |
  | Down | `cower` for all | nearly half lie down (`fear_down`, `fear_floor`) where 1.25 m before them are free; getting up takes a second |
  | Has seen a shooting | looked left and right like a visitor | many stand with a hand before the mouth (`fear_shock`) |
  | Recognises you and calls nobody a friend | turned round and stared for 3 s | eyes on the ground, one look, a hand at the collar (`fear_hide`), no turn |
  | Taken as a shield | hands up | `held`, both hands on the arm |

  **Out of the chair** (`TickRise` in `BCBrainComponent.cpp`): 1.3 s, 55 cm ahead, feet on their place: `sit_up` without hurry, `sit_rise` with the hands coming up, `sit_drop` down before it. With a gun within 3.5 m a third stays seated with the hands up (`sit_fear`), farther away two thirds; all of them where a table or the row in front leaves less than 87 cm. In a barber's chair that follows from its footrest.
  **Behind the counter**: `fear_counter` (hands on it) comes by itself where 75 cm above the floor something stands and at 130 cm nothing; behind bars the hands go up. Words for `ShowAct` with behaviour Work: `counter_alarm` (3.2 s, the time a player has to see it), `counter_drawer`, `counter_bag`, `counter_notes`. Made for a rear edge 40 to 50 cm before the body and a top of 93 cm.
  Picture: `shots/art/fear_and_counter.jpg` (Blender, not the game). Still open: no bag and no notes in the hands; nobody helps somebody else down.
  Test: aim at five customers at once: no two arms together; walk up to one in the open; shoot outside of a store and look at the faces across the street.
- **Low cars**: townspeople sit up to 9 cm deeper and without a hat in the eight cars of `BCCarRoofs.h`, as passers-by at the wheel too.
- **Rails for horses**: `street_spots.json` has 30 rows `hitch` and `horse_pet` at the rails of four towns. Left out until `bHorses` is true in the settings of BCAI; then people act only while an actor with the tag `Horse` stands before them.
- **Clips**: `assets-src/people/acts.py`; sheet: `assets-src/people/sheet.py`. After a change: `characters.py`, art import of area `people`, then `ai.py`.
- **By the place** (`FitToPlace`): `wash` becomes `hang` every other time under the open sky with room for a line of 3 m (the line is part of the act; the yards have no marks for theirs); `wrench` becomes `tyre` at a car, always when it has a flat; dominoes only where a table stands before the knees. The first to come to work between 5 and 11 turns the key. Tub and line stay until nobody sees them.
- **Cost and check of the clips:** `animation-cost.md`.
- **Not done:** two people carrying one crate; lips move without sound in silent talks; `cuffed_walk` is `cuffed` on the arms over the walk.
- **Look at first:** does the broom reach the floor, does the paper face the reader, does the rope pass under the feet, do seated people meet the chair; `stat anim` and `stat game` in Main Street at noon.

## Check when compiling
- `UInstancedSkinnedMeshComponent` `AddInstance UpdateInstance SetCustomData SetTransformProvider SetCullDistances`; Python `AnimBank`, `AnimBankData`, `AnimBankItem`, `AnimBankSequence` made without a factory. If this fails on Metal, stand-ins are drawn.
- Mass: headers `Mass/EntityElementTypes.h`, `Mass/EntityHandle.h`, module `MassCore`; `FMassEntityQuery(Manager.AsShared())`; `CreateExecutionContext`; running a query outside a processor.
- State Trees: `UStateTreeEditorData::AddRootState`, `AddTransition` with an event tag, `FStateTreeCompiler::Compile(UStateTree&)`, `UStateTree::IsReadyToRun`, `UStateTreeComponent` added to a controller at run time; module name `PropertyBindingUtils`.
- `USmartObjectSubsystem::FindSmartObject(Request, FConstStructView)`, `GetSlotTransform(Result)`, `MarkSlotAsClaimed`.
- Zone Graph: `FZoneGraphStorage` arrays, `FZoneGraphTagMask::Contains`, only used when `network.json` is missing.
- `FAnimInstanceProxy::Evaluate` as the only source of a pose; `FAnimExtractContext(double, bool)`.
- `ACharacter::IsCrouched()`, `CacheInitialMeshOffset`, `SetNetCullDistanceSquared`.
- `UStaticMeshEditorSubsystem.merge_static_mesh_actors` keeping custom primitive data slots of the car paint.

## Test plan
- Movement: walk beside a townsperson who starts, stops and turns; the shoes stay on the ground. Stand on a kerb with one. Speak to one of three who stand together: heads turn. Fire once in the street, then five times: all start, less each time. Look at a face for ten seconds: it blinks, the eyes move. `stat anim` with 30 people near, before and after.
1. One player, Elm Street at 08:00, 13:00, 21:00 and 03:00: busy, busy, lively near bars, nearly empty. `stat unit`.
2. Two clients, `Net PktLag=100 PktLoss=2`: photograph the same corner on both; the same people in the same places, also after a client joins late.
3. Walk towards a passer-by and away again: no blink, no change of clothes. Repeat while the other client watches from 200 m.
4. Fire a shot: both see the same people run the same way; the street stays thin for some minutes.
5. Aim at a clerk, a banker, a guard; rob, take a hostage into a police fight; disconnect the captor: the hostage runs free.
6. Three gunmen against one player in a street with cars: cover, one flanks, no more than four shooting; hurt ones fall back or give up.
7. Stand in front of a car; block a junction; carjack; follow a car for 1 km at 100 ms. Close a road with a police block.
8. Take W.D. along: orders, get in and out, revive both ways, leave him bleeding, save and load.
9. Six clients in six places: server frame below 16 ms, `net.` profile below 25 KB/s from this module each.

**Bodies of the crowd.** `bc/ai.py` adds `DA_Body_<look>_2`, `_3` and so on as further dresses of a look, so the seed picks the body. Residents in `SourceArt/characters/catalog.json` get a look under their own id without a share of the crowd; `ABCNPCCharacter::Setup` prefers it to the look of their preset. Fronts of models are +Y, so `mesh_yaw` is -90.

## Who answers when spoken to
Read in the code on 31 December, not played. Every person with a body offers "Talk" on E within 2.1 m and always answers (`UBCBrainComponent::OnTalkedTo`, `BCBarks::Answer`): the lines of their own, else a greeting, else what their kind says, else a plain word. Recorded lines of the street that have rested come first.
| Who | What E does |
|---|---|
| residents (114, all have a greeting) | their own talk with choices, `UBCLifeSubsystem::Talk` |
| passers-by | the first time a greeting or where they are going, the second time a talk with choices |
| clerks, guards, marshal, police, companions | one sentence. At a counter the goods can come first |
| people with work to give | "Talk about a job" first, then Talk |
| the gang's helpers and crooks of a mission | were silent, because their kind has no greeting. Mended |
| a passer-by beside you in a full street | was only a picture without a body, once the share of bodies was used up. Mended: whoever stands within 4.2 m gets one |

No "Talk", on purpose: people who fight, run, hide or telephone; who have their hands up (they have other choices); who are held, down or dead; who sit in a car; people more than about 10 to 17 m away, who have no body yet; friends who play.
