# BCLife: residents, memory, places that change, papers
**Written, not compiled.** Every source file passes a syntax check against a hand-made imitation of the engine headers; that finds typing mistakes, not wrong engine calls.

Named people from `Content/Data/residents.json` live their day on the 4.4 km map. Far away each of them is a few numbers. Near a player each has **one** body, made by `BCAI`. They remember, talk, ask favours, hide players and betray them. Places look after what happened to them, and the papers and the radio report real events.

> The record of deeds, the word and the legend live here too: `docs/LEGEND.md`. Papers and radio print only what has reached them, a dead resident is followed by a successor (`docs/RIPPLES.md`), and the six `essential` ones are wounded instead of killed.

## Files (`Source/BCLife`)
| File | What |
|---|---|
| `BCLifeSubsystem` | the simulation, server only: start, events, players, finding spots in buildings |
| `BCLifeResidents.cpp` | the day, trips, bodies, lending people to missions, knocking |
| `BCLifeMemory.cpp` | facts, witnesses, feelings, gossip, betrayal, what other modules' events mean |
| `BCLifeTalk.cpp` | greetings, choices, favours, hiding, secrets, stashes |
| `BCLifePlaces.cpp` | robbed, shut, boarded, guarded, burnt, mourning, grateful |
| `BCLifeScenes` | 22 small street scenes |
| `BCLifePress.cpp` | text of newspapers and radio, made on each machine |
| `BCLifeSave.cpp` | the save text |
| `BCLifeStateComponent` | on the game state: what everybody may know, and `IBCLifeInterface` |
| `BCLifePlayerComponent` | on each player state, sent to that player only: conversation, acquaintances, secrets. Also `IBCUIProvider` |
| `BCPlaceDressing` | wreath, reward bill and lamp on the fronts. Local, not replicated |
| `BCLifeData` | `residents.json` and `news.json` as C++. `from` and `after` on people, rumours, secrets, favours and `later` lines are obeyed on the server, so nobody talks about history that has not happened; `aliases` work |
Models: `tools/blender.sh assets-src/life/build.py preview`. **This script has never run**: the Blender queue was full. Only the picture of the reward bill was made and looked at. Until the models exist, no wreath, bill or lamp is shown. Check of data and models: `Content/Python/bc/life.py`.

## For other modules (`BCCore/Public/Interfaces/BCLifeInterface.h`)
- **AI**: `TalkTo` answers for residents (already called by `UBCBrainComponent::OnTalkedTo`). `GetKeeper(place)`: a resident is on duty there, so put no clerk behind that counter.
- **Missions**: `BorrowResident(id, reason, where)` gives the living person, or makes the body where the mission wants it; `ReturnResident` with the same reason. `BC.Event.Mission.Passed` moves people into the life written under `after` and puts the mission's `news` in the papers. `PublishStory` prints anything else.
- **Economy**: `GetPriceFactor`, `IsPlaceOpen`. `BC.Event.Robbery.Done`, `.Safe`, `.Books` are understood. Gifts come as `ReportDeed`, nights as `NotifyLodging`. Favours use `CountItem` and `TakeItem` of `IBCEconomyInterface`.
- **Buildings**: `GetPlaceState` for boards, dark windows and soot. Boards mean closed.
- **Saving**: `ExportSave` and `ImportSave`, called by `BCOnline`.
- **Audio**: `GetRadioLines` on `BC.Event.Life.RadioItem`; `GetNews` on `BC.Event.Life.News`. Speech is the usual `BC.Event.AI.Speech`.
- **Interface**: finds everything through `IBCUIProvider`: a conversation is a choice (`GetUIChoice`, Id `life_talk`; an index that does not exist, such as -1, ends it), people and secrets are journal entries, stories are articles.
- **Anyone**: `ReportDeed` for something worth talking about that raises none of the events above. Tags: `Config/Tags/life.ini`.

## How it works
**The day.** The last matching row of the routine wins; each person is late by a fixed amount up to 15 minutes. Exceptions: hurt people stay in bed a day, friends of the dead go to the church on the second morning from 10 to 12, storms and dust send people indoors, a shut shop is swept by its owner, those who are burnt out sleep in the church, a host keeps watch in front while somebody hides.
**Where exactly.** A mark of the building that suits the activity (`write` a desk, `serve` the counter, `pray` a pew), one person to a mark, also reserved with `UBCBuildingService`. Otherwise in front of the wall. People without a named home get an ordinary house near the side of town their data names, the same on every machine.
**Bodies.** Made within 140 m of a player, removed beyond 175 m, nearest first, at most one every quarter second, never where a player is looking within 90 m. Before one is made the world is searched for a person with that id. Trips of more than 450 m are driven by those who have a car. On foot they follow the roads 28 m at a time. A walker is released from the command when a shot is heard within 60 m, because a commanded person does not react to danger.
**Memory.** An event is a *fact*: deed, doers, place, victim, weight. Those who could see it know it; a mask hides the name from all but good friends. Feelings follow from traits, relations and whose place it was. People who are together pass facts on, mostly the important and recent; loyal people keep names to themselves; the papers tell the rest. At most 20 facts a head.
**Betrayal.** Each game hour, a resident who saw a wanted player in the last 6 hours and dislikes them may telephone. The line must work: cutting it helps. The law comes one to two game hours later. Neighbours and friends of the informer know at once, and a friend of the player will say so when asked "What have you heard?". Money buys 60 hours of silence, a threat up to a day.
**Hiding** needs an opinion of 38 and heat. The player goes to a `hide` mark, cannot move and is hidden from view; heat falls by 0.4 every 5 seconds unless an officer is within 16 m, when a nervous host may give in. A prompt lets them out; a friend can use it too.
**Places** (game hours): after a robbery shut 5 (violent 10), boarded 14 if violent or repeated, guard 120 for each robbery, prices 9% higher for each in ten days. Three robberies in ten days: out of business for two weeks, except banks. A fire that burns 25 seconds at a building guts it for three weeks. A dead keeper: shut 60 hours, then a new keeper. Nobody is locked in: a place shuts when no player is within 25 m.
**Papers.** Printed at 6:00 from what is public: at once in the town's own papers, a day later in the others if it is important. The words come from `news.json` (`src/content/news`): the event, the `when` conditions and the tokens it needs decide which stories fit, and the same fact picks the same story on every machine. The first paper of a town falls back on plain texts in `BCLifePress.cpp`; further weeklies come out on Fridays; a paper with nothing to say prints a `quiet` story. Not produced yet, because no event tells of them: `train_robbery sighting reward gang_member_lost`. The radio has it 45 minutes after the event. A killing without a witness has no name until a witness reaches the police (`BC.Event.Law.Report`).

## Network
- Everything is decided on the server. Clients send: talk to this person, this choice with the number of the line it answers, end, come out. Each is checked for distance, state, money and for having been offered; at most eight a second.
- Late joiners get places, public facts, the dead and changed lives with the game state, their own dealings with their player state, and people as ordinary replicated pawns. Nothing exists only in a multicast. News from before joining can be read but is not announced.
- A client can read all secrets in its own data files. It gains nothing: money and effects need the server.
- Dealings belong to the cast id, so they survive reconnecting and switching.
- Bandwidth for each player: places and facts about 3 KB when joining, then under 20 B/s on average; a line of talk about 400 B. Bodies cost what `BCAI` people cost, at most 42 in the world.
- Server time (estimate, to be measured): 0.2 ms spread over steps of 0.25 s; at most one road search a frame and about 40 sight traces a second.
- Save: JSON, sorted, 5 to 20 KB late in the game.

## Tuning
Project Settings, Game, BC Life (`UBCLifeSettings`). `Looks` gives a resident their own look in the population asset.

## Console (host)
`BC.Life.Who <resident or place>`, `BC.Life.Goto <resident>`, `BC.Life.Like <resident or all> <points>`, `BC.Life.Tip <resident>`, `BC.Life.Place <id> <shut|board|guard|burn|restore> <hours>`, `BC.Life.Scene <id>`, `BC.Life.News <town>` (guests too).

## Check when compiling
- `FJsonObject::Values` keys: read as `FString(Pair.Key)`, in case 5.8 uses another string type.
- `TWeakObjectPtr::IsExplicitlyNull`, `TSet::Append(TArray)`, `FTransform::TransformPositionNoScale`.
- `APlayerController::GetPlayerViewPoint` on the server for remote players: the camera the client sends.
- `UPointLightComponent::SetIntensityUnits` and `SetSourceRadius`.
- `UBCWorldMapBase`, `UBCInteractionServiceBase` and `UBCBuildingService` are abstract subsystems: `GetSubsystem` on the base class must return the real one. If it does not, change `Get` in those headers.
- `SetActorHiddenInGame` hides a player from the law only if `GetLawBody` or the law's `CanSee` treats `IsHidden()` as out of sight.
- The game-state component is found by class path in `StartupModule`, like the other services.

## Test plan
1. Alone: `BC.TimeScale 600`, `BC.Life.Who dallas_cafe` through a day; Marco cooks, serves and goes home. Sleep 8 hours: nobody walks the missed way.
2. `BC.Life.Goto marco_bellini`: one body. Walk 200 m off and back: still one. Accept a mission that uses him: the same person.
3. Rob the cafe without a mask, then with one: he knows it was you, or does not. Shut, then a guard, higher prices, a bill at the door, a story at 6:00.
4. `BC.Life.Like all 60`, get one star, ask Marco to hide you; heat falls; come out. Repeat with an officer in the room.
5. `BC.Life.Tip ada_pruitt`, ask a friend for news before the hour is over, leave; police arrive at the empty house.
6. Kill a resident: gone for good, wreath, funeral on the second morning, a new keeper later. Save and load: the same.
7. Two and six clients, `Net PktLag=100 PktLoss=2`: two players talk to one person at the same time; a guest hides, drops out and returns; a seventh joins later and sees boards, wreaths and yesterday's paper; the host leaves while somebody hides.
8. Shoot in the air beside people who are walking somewhere: they stop and react.
