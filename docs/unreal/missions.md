# BCMissions: missions, encounters, scenes, collectibles
Written, not compiled. The data (`missions.json`, `encounters.json`, `collectibles.json`) passes `python3 Content/Python/bc/missions.py`: every field is understood, every path ends. The C++ was read by clang against hand-made stand-ins for the engine; that finds typing mistakes, not wrong ideas about Unreal.

## Who does what
| File | Job |
|---|---|
| `BCMissionDef` | The content format as plain data, the same on every machine. Parser that reports unknown fields, `Check` that walks all branches |
| `BCMissionsComponent` | On the game state: offers, givers, next chapter, flags, fame, sympathy, rewards, clean-up, saving. `BCMissionsView.cpp` is what this machine shows |
| `BCMissionRun` | One mission or encounter being played. An always relevant actor. `...Server` course, votes, checkpoints, speech; `...Actors` people, cars, things; `...Stages` the tasks |
| `BCMissionPlayerComponent` | On each player controller: requests to the server |
| `BCMissionProp` | Scenery, things to take, prompts at a place |
| `BCMissionCinema` | Local: camera, lenses, focus, grades |
| `BCEncounterDirector` | When and where encounters begin, per group of players |
| `BCMissionTester` | Plays everything by itself |

## For other modules (`IBCMissionsInterface`)
`GetMissionView`, `IsMissionDone`, `StartMission`, `SetFlag`, `AddFame`, `AddSympathy`, `IsMissionActor`, `SetEncountersBlocked`. The interface asks the component as an `IBCUIProvider`; the save system as an `IBCSaveable` called `missions`. Events: `Config/Tags/missions.ini`.

## What the runner does by itself
- A task for somebody at the wheel whose place is a house, or the front of one, moves to the nearest road when that is further off than the circle (`CarGoal`, up to 130 m). `back`, `in` and bare points stay as written.
- One of the known faces who speaks during a task on the move comes along by themselves (`BringCompany`), and is fetched for a scene when left more than 60 m behind.
- Several pickups inside a house stand on tables, in front of its `seat` marks.
- More members than seats: another car is parked behind the one the task names (`ParkSpareCars`).
- `failIf` distance counts from the moment they have been together, at the latest after about 20 s and the way there. A teleport that lands outside the circle fails nobody.
- Looking at something works from 40 m; from up to 180 m when that is where the crew stands on foot when the task begins (a roof, a rise, a road). `radius` on `photograph` sets it by hand.
- A time limit is never shorter than the way: 17 m/s by road, 4.2 m/s on foot, plus 8 s (`AllowTime`, logged).
- No car within 150 m and the next task is a drive: the last car of the crew stands on the road beside them, else a Ford (`EnsureCar`). Not when the task says "any car", nor on the way to a `steal` or `enter any`: there the taking is the task.
- The car that has to be delivered is wrecked: failed, not stuck.
- Hot-wiring is about the car of the next `steal` or `enter`, or `opts.vehicle`: marker, somebody within 3.5 m, then the game. A picked lock opens the outer doors of its house, never the vault.
- A house the task leads into is open at any hour (`LeadsInside`), except while its lock is the task.
- Somebody to be fetched right after a teleport stays where they were and waits.
- `lose` with `failIf` detected: the other one knows nothing and must not.
- The same task failed three times: the crew may also vote "Go past this part". Choices on the way stay theirs.
- A giver or a person who is dead is followed by their stand-in (`IBCRippleInterface`): offer, name, looks, first words. A chapter of the story never waits for one. Encounters that need a `rip_` flag are chosen before all others.

## Playing together
- Who starts a story mission takes everybody along; a side mission takes friends within 60 m. The others get an invitation. Somebody new in the game joins the story, or work beside them, at once. Two missions can run. A mission brings its own weather only when everybody on the server is in it.
- Any member can meet a goal. `switch` and `setup.character` change the body only when one person plays alone; together the player with that character sees "This part is yours". Characters nobody plays stand in for scenes.
- A person in the data who is played by a member is that player: no copy is made. If they leave, the computer takes over.
- An arrest does not end a job. While everybody in it is in cuffs or in a cell it waits: no timers, no rules that fail it (`WaitOutArrest`). Afterwards it is at the same task, with the weapons it began with. Encounters do not wait.
- A chapter whose hour has not come is not announced again and again: one note says when, then it comes by itself. Nothing begins under the title page or in a cell. Quiet times: `first-hour.md`.
- Choices: everybody votes. The rest has 15 s after the first vote, 45 s at most. Ties go to whoever began the mission. Scenes and lines are skipped when more than half of the viewers want it.
- Everybody down, or alone and taken away: failed. Vote to try again from the checkpoint or give up.
- Hostile groups and waves grow by 22% per member above the first. Each member gets the reward x (1 + 0.6 (n - 1)) / n.
- Money, flags, opinions and things are booked when the mission is passed, so trying again pays nothing twice. In encounters each choice stands also when the crew walks away.
- Whoever loses the connection is in again when they return with the same character. An empty run waits 75 s.

## Time and dates
No mission, stage, checkpoint or retry touches the clock or the calendar; `freezeTime` is ignored. Days pass by playing, waiting and resting only.
- `setup.hour`: the mission can begin within three hours either side. Otherwise the briefing names the hour, and accepting means waiting there. With others on the server all of them are asked (30 s), one no is enough. The very first scene begins at any hour.
- A chapter that is due at the wrong hour begins when all say "now" (then the time passes), or comes back when its hour has come.
- `stage.hour`: more than an hour away, the crew votes "Wait" or "Go on now". With other players busy elsewhere it goes on at once at the present hour. A retry does not ask again.
- `requires.afterDay`: the journal shows the opening day: chapters always, other work a month ahead.
- `requires.beforeDay` does not end work with Raymond, W.D., Buck or Blanche before the chapter in which they are lost: `IsStillHere` in `BCMissionsComponent.cpp`. New gang missions need the same id prefix or a new row.
- Beds in hideouts (`BCEconomy`): until morning, for a week, until there is news (`GetNextStoryDay`). Everybody has to lie down; the shortest rest anybody chose counts. It works only once the chapters have `requires.afterDay`.

## Server and network
The server decides everything; members' requests are checked for membership, distance, state and number of the question, and limited to 12 a second. No multicasts: phase, stage, members, markers, prompts, counters, timer, line, question, scene and result are replicated properties, so a late joiner has all of it. Lines carry their start time: one that is nearly over is not repeated.
Estimate per player: about 1.5 KB when a run begins, then below 150 bytes a second; a scene costs about 60 bytes per shot once. People and cars are replicated by their own modules.
Members in a scene cannot move or be hurt, and the law does not see them. Somebody further than 180 m keeps playing and only hears it.
Nothing is made until a player is within 230 m and there is ground under it. Heights come from the map data, so goals far away are right too. Leftovers go when nobody is within 90 m and nobody looks; a car a player drives stays theirs.

## Scenes
The shot data gives place, offset, travel and vertical angle. The camera is 24.89 x 14 mm film behind the nearest of twelve primes. Faces are filmed through a lens 1.6 times longer from further back, unless a wall is in the way. Aperture f/2 close to f/8 far, f/2.8 at most at night; focus on the eyes, pulled slowly. Hand-held movement grows in chases. A shot lasts as long as its lines. `grade`: sepia, newsreel, noir.

## Added to the content format
- `at` may carry `snap:'road'`, `side`, `layer`, `level`, `indoor`, `dy`. Without `loc`, `x` or `spawn` it is the anchor of an encounter plus `dx, dz`. A point inside a building, but not marked as inside, is moved out through the nearest wall.
- `say` of interact, hold_up, photograph, buy and plant is spoken when it is done.
- `chase.distance` below 60: get this close. From 60: they may not get further away.
- `follow.min` below 5: a guide, who waits. Otherwise a tail that may notice you.
- A minigame lost twice lets the story go on and sets `<mission>_lost_<game>`.
- An `optional` stage can be skipped by vote and never fails by time.
- `onFail`, `failGoto`: a lost stage books `onFail` instead of `onDone` and goes on at the label, or with the next stage. The checkpoint moves there. Everybody down still fails. An optional stage that runs out or is voted off counts as lost.
- **Meaning instead of metres.** `ref` is written by the helpers of `_story_kit.js` (front, back, in, way) and lets the game find the place in the real building or on the real road when the old point is close by. `mark:'work:teller'` names a marker of the building, `door:'back'` a door. Setup: `holds:[place]` keeps a place for the mission (open from 7 to 20 h, no other staff, no other robbery). Stages: `doors:{'place/back':'open|shut|locked|unlocked'}`, `move:{who:place}`, `cuts:place` (telephone line), `across:key` (this car is pulled over the road), `till:'text'` (the whole take lies in the drawers, and what the first is called).
- **Bank missions need none of these** (`FBCMissionDef::Understand`): people who work stand at the teller's place, "in, five metres back" is the safe, `lockpick` after a point behind the bank is its back door, "Cut the ... wire" cuts the line, a car left on a road and used there again is pulled across it.
- People with the same name in one mission are one person, also under another key. Whoever appears in a room with players comes in by the door. Whoever explains a safe or a door walks over to it.
- A `choice` with `timeLimit` and `failGoto`: no answer in time goes there.
- Trying again resets doors, drawers and sacks, unless the robbery was finished before the checkpoint.
- "Any crew" lines (third item of a line), `crew` text, `requires.cast`, `setup.limp`: `BCMissionCrew`. The server decides once per line, so all hear the same.
- Finishing a set of collectibles pays 6 dollars per piece to everybody and sets `set_<name>`.

## What does not exist yet
Every mission is meant to be playable to the end without these; the words then promise more than the screen shows. Sorted by missions gained. Counted by reading names and tasks, so a number may be off by one or two.
| Missing | Kind | Missions | Until then |
|---|---|---|---|
| Papers and small objects of their own: `registered_mail` stands for many things, about 60 other items have only a general shape | model | 30 and more | letter, book, box, bag, bottle |
| Henry Methvin | person | 8 | a passer-by |
| Raymond Hamilton | person | 7 | a passer-by |
| Dog that runs, sits and barks | animal | 7 | spoken of, not seen |
| Hay wagon with a team | model | 5 | `wagon` without horses |
| Carrying somebody: the clips `carry` and `carry_walk` exist, no code uses them in a rescue | code | 4 (37 have a rescue) | the person walks along |
| Hens; cattle | animals | 4; 4 | one hen to pick up; nothing |
| Camera on three legs; film projector | models | 3; 3 | a crate; nothing |
| Boat to sit in | vehicle | 3 | along the bank on foot |
| Horse with rider (`ride_horse` exists) | animal | 3 | a guard on foot |
| Mule to lead and ride | animal | 2 | a rope, and a walk |
| Coffin; piano to play; candle that burns down | models | 2 each | nothing |
| Aeroplane | vehicle | 2 | nothing |
| Fist fight as a game (`opts.brawl`) | code | 1 | arm wrestling |

## Tuning
Project Settings, BC Missions (`UBCMissionSettings`): all numbers above, encounter waits (5 to 11 minutes), stealth, line length. Pace of runaways, races and tails: `BCMissionRunStages.cpp`.

## Tests
1. `python3 unreal/BonnieClyde/Content/Python/bc/missions.py`, anywhere.
2. Automation `BC.Missions.Data`: one test per mission, no world needed.
3. Everything, headless, with every answer of every choice; exit code 1 on a problem, report in `Saved/MissionTest.json` (`missing` counts people who did not appear):
   `UnrealEditor-Cmd BonnieClyde.uproject /Game/Generated/Missions/L_MissionTest -game -nullrhi -nosound -unattended -BCMissionTest`, shorter with `-BCMissionFilter=st_01`. It finishes stages by command: it proves that data, spawns, branches and rewards work, not that a task can be done by hand.
4. **The whole story by its real conditions** (`BCStoryTest.cpp`): `unreal/BonnieClyde/Scripts/test_story.sh`; side missions `test_story.sh side`; some of them `test_story.sh sm_robbery_`; in a running game `BC.Story.Test <story|side|part of an id>`. It takes the first of `BC_World`, `BC_Grapevine` and `L_Grapevine` that has been built. Missions open in their order, each on its day, and both roads to the endings are played. One line per stage: `yes`, `NO` with the reason, or `PLACE` when this map does not have the place, which is no fault. Each mission also fails once on purpose, and is saved and loaded once. A stage that does not work is finished by command and the story goes on; after a crash or a hang the test starts again behind that mission. All lines: `Saved/StoryTest.txt`.
   What it does not do: walk or drive the long ways, fight, play the lock and card games, empty drawers, buy at the till, shake off the law. `BC.Slice` has some of these.
5. By hand: `BC.Mission.List`, `BC.Mission.Start <id>`, `BC.Mission.Next <answer>`.
6. With 2 and 6 clients, `BC.Net 50 2` on both ends: vote with different answers; skip a scene with 3 of 6; join during a scene, a vote and a race; pull the plug on a member and return; everybody down, then retry; the leader leaves; drive the car of a finished mission away; save, load, continue at the checkpoint.

## Check when compiling
- `UCineCameraComponent::SetFilmback`, `SetLensSettings`, `SetFocusSettings`, `SetCurrentAperture`; `APlayerCameraManager::SetGameCameraCutThisFrame`.
- `EAutomationTestFlags` in `IMPLEMENT_COMPLEX_AUTOMATION_TEST` (an enum class in newer versions).
- Key type of `FJsonObject::Values`: read as `FString(*Pair.Key)`.
- `FStreamableManager::RequestAsyncLoad` with a delegate that carries a soft pointer.
- `IBCPlayerInterface::RequestCast` and `RequestSwitchCharacter` are called on the server and rely on server functions running at once there.
- `missions.py`: Geometry Script names in Python (`GeometryScript_Primitives`, `GeometryScript_NewAssetUtils`, `GeometryScript_AssetUtils`, `material_id`).

## Needs from others
- BCAI: looks for `clyde bonnie buck blanche wd_jones raymond henry_methvin hamer`; `CommandMove` must reach places on roofs, in cellars and tunnels, or give up.
- BCCharacter: clips `talk use pickup hands_up sit sleep dance cower crawl run die_back`.
- Art: a booth, sandbags, haystack, organ and lion cage worthy of close-ups. The script makes plain ones.

## Playing a finished mission again
Journal, "Play this again" (host only, `journal.replay`). `UBCOnlineServiceBase::StartReplay` saves the game and opens a copy of the save with a section `replay` in it, guests included. A world with that section is never written to disk. `UBCMissionsComponent::UpdateReplay` waits for the crew (45 s at most), forgets the flags that this mission itself sets, puts the calendar on its day and starts it. Nothing is paid or remembered. When it is over or given up, `EndReplay` opens the game itself again from the disk, and `TakeReplayMedals` adds the medals and the best time; the ending stays the one of the story.
If the host leaves in the middle, whoever takes over can finish the mission and is then told that the game itself is on the host's computer. Not compiled, not played. To test: alone; with a guest; giving up; leaving to the title page in the middle; money, date and flags before and after.

## Captain Teller, one line of story
Each mission stands alone, and each tells one thing that was not known before.
| Mission | New | How it is played |
|---|---|---|
| *Tully's Shopping List*, March 1932 | he takes envelopes every Tuesday; half of it goes to "H.W." | drive his round in his own car |
| *The Receipt Book*, October 1932 | forty dollars for each signature, "half to H.W." | cards, a safe, a flooded drain |
| *Two Cups of Flour*, November 1932 | "Half to H.W., Merchants Bank" | serve the line |
| *Whorls and Loops*, December 1932 | H.W. is Harlan Whitlock, and he denies knowing him | arrested in a towel |
| *The Man in the Storm Drain*, May 1933 | he is a debtor himself: five years of paying, and he owes more than at the start | barman for one glass, or a race of newspapers |
| *The Capture of Bonnie and Clyde*, September 1933 | even his fame is borrowed | his mistakes on the screen |
| *Inventory*, January 1934 | the debt makes him sell rifles | move while the hammers are loud |
| *Thirty Minutes to Daylight*, February 1934 | he cannot say no to Whitlock | sixty people and a fire |
| *The Dawn Run*, April 1934 | the end: it is Tuesday, he dips his lamps, and nobody comes out. Then a man comes for his envelope | the round of the first mission, backwards |

## Alike
`_alike.js` puts side missions that feel the same into groups. For one lived day after one is done, the others of its group say "Come back tomorrow." (`IsTooAlike`). Not in the small game, and forgotten when a game is loaded.

