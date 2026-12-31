# BCMinigames: safes, locks, wires, cards, dice, arms, races, targets, fish, pictures, saxophone, poems
First draft for contributor 2, who leads this area. **Written, not compiled as it stands.** An earlier state was compiled once on 5.8.2; its reported errors are fixed. The present sources pass a syntax, type and shadowing check against hand-written stand-ins for the engine headers. The card rules, the side pots and the card player were run and tested outside the engine.

## The idea
Every game is one replicated actor (`ABCMinigameSession`) at one place in the shared world. No level, no menu, no pause: people walk past, watch, join, or shoot. Sounds are computed, so a safe or a horn answers the hand in the same frame.

| Game | How it is played |
|---|---|
| Safe | Turn slowly and listen. Real gates drop, false ones only catch. Set each wheel. From difficulty 3 a mistake costs the wheel before it |
| Lock | One pin binds at a time. Find it, lift it until it gives, set it. Too far bends the pick; it can snap |
| Hot-wiring | Touch wires together and learn from sparks, lamps and horn which is battery and which is coil; then the right choke |
| Poker | Five card draw, fixed raises, at most three a round, side pots. Two to six people, players and computer players mixed |
| Dice | Street craps: the shooter against everybody who covers |
| Arm wrestling | Pressure against breath; heaves are seen coming and can be braced |
| Race | Gates in the open world, by car or on foot, laps, three rivals; `blind` holds the road unseen |
| Shooting gallery | Real weapons at bottles, tin ducks, balloons or plates; own loadout comes back untouched |
| Fishing | Cast, strike when the float dives, lean against the run, reel. Fish depend on the place |
| Photography | Frame, focus with a split-image rangefinder, flash powder at night, six plates; for pleasure with your own camera and film (`film-and-hearing.md`) |
| Developing | Ruby lamp, three trays, stop at the right moment |
| Saxophone | Bend the pitch along the melody and leave the rests empty. Four tunes of ours; friends sit in |
| Poem | Choose words for sense and rhyme with what was written before, or learn a given text. Nine themes, our own words |

## Interface
`BCCore/Public/Interfaces/BCMinigamesInterface.h`, `IBCMinigameService::Get(this)`:
- `StartMinigame(Request, Done)` returns the session, or null when it cannot be played there; then `Done` is never called. Otherwise `Done` comes exactly once unless the world ends: `bFinished` (false: broken off), `bSuccess`, `Score` 0 to 1, `Money`, `Count`, `Text`, and a line per player.
- `ReadOptions(game, opts, Request)` understands the `minigame` stages of `missions.json`. A `race` stage fills `Points`, `Laps`, `Rivals`, `bOnFoot` itself.
- `RequestMinigame` is for the player's own machine: fishing, photo, sax, poem and dice need no table.
- `RegisterSpot` adds a place. Outdoor ones are in the data. **Card tables indoors** are the `poker` marks of the buildings: this module adds the option to the prompt of BCInteraction.
- Events: `Config/Tags/minigames.ini`. `BC.Event.Minigame.Catch` is how the economy learns of a fish.

Money is moved here and already paid when `Done` arrives. Stakes go back when a session is cancelled. Walking out of a running race, arm match or throw loses the stake. A mission player with less than the stake plays the rest on credit. A regular who has lost four stakes to players goes home until the next day.

## Files
`BCMinigameService` starts games and gives each controller its `BCMinigamePlayerComponent` (input, requests, private data, overlay). `BCMinigameSession` has seats, stakes, chairs, results and pieces in the world. One pair of files per game. `BCCards` is the card logic. `BCMinigameSynth` makes the sounds, `BCMinigamePainter` draws. Songs, poems, fish and places: `Content/Data/minigames.json`, kept by hand; the exporter does not touch it.
Models: `assets-src/minigames/props.py` (cards, chips, die, tackle, targets), plus `table_saloon` and `chair_bentwood` of the furniture. A missing model is replaced by a plain block. The models export, and the drawn deck was looked at; **the shapes have not been rendered or judged yet** (the Blender queue was full): run `tools/blender.sh assets-src/minigames/props.py --preview`. `Content/Python/bc/minigames.py` reports what is missing.

## Network
- The server decides everything. Requests go through the player's own controller, at most 15 decisions and 40 hand positions a second; more are dropped. Values are clamped, turns and distances checked.
- **Friends beside a game** (`CanHelp`, `Help`, `GetHelpPrompt`, `OnHelped`): one helpful thing, with a pause in between (`Shared.HelpAt`). Safe and lock 15 s of surer fingers and less noise; poem names the worst word; poker gives a sign about the strongest hand at the table, wrong one time in four, never the cards. The notice is shown to whoever stands within 4.5 m.
- **Late join**: the whole visible state is in `Shared` and `State`. Chairs and cards are rebuilt from it.
- **Secrets**: hands of cards, combinations, wires and word values never leave the server, except a player's own cards. For safes and locks the server sends only what the fingers feel within ten steps of the present position. That keeps the feel immediate at any ping, and a cheat learns no more than a patient player.
- **Lag**: strikes and braces are judged at the moment the button went down, at most 0.35 s back. Balloons and ducks follow from a seed and the clock. The shooter's machine names the target; the server wants a real shot (`BC.Event.Combat.Shot`), a matching view and a target that was there. Without that event no target ever falls.
- The melody is scored by the player's own clock, which must run forward and stay within 0.7 s of the server's. Lost packets do not count against the player.
- Players leave when hurt, too far away or disconnected; the hand is folded.
- **Lost line, change of host**: `UBCMinigameServiceComponent` is `IBCSaveable` and writes what a player could take from the table (`GetKeep`, the same rules as `OnLeft`) into that player's record, with a ticket that is paid once. The body gets up and can walk again (`GetHeldPawn`).
- **Estimate**, per player near a game: idle table under 0.2 kB/s; safe, lock, fishing or horn about 1 to 2 kB/s each way; race about 1 kB/s. Races are always relevant, all others within 60 m. Nothing exists when nobody plays.

## Cast
`vaultSpeed`: wider feel and more time. `hotwireSpeed`: quicker hands, wider choke, one wire known. `appraise` and charm: more tells at cards. Charm: pitch tolerance, poems. Stamina and `meleeDamage`: arm wrestling, fishing line. `noise`: locks and fishing.

## Tuning
`Config/DefaultBCMinigames.ini` and `BCMinigameSettings.h`. From simulations, 150 matches each: arm wrestling is won by a careful player about 97, 95, 80, 23 times in 100 at difficulty 1, 2, 3, 5, and by one who only pushes 94, 83, 51, 2. A fish takes 15 to 27 s; reeling without care snaps anything stronger than a catfish. The card player takes about 140 microseconds per decision with 100 samples. Everything else is judgement and needs play.
A car without keys starts by itself after 6.5 s (`HotWireSeconds` in BCVehicles). With this module 14 s would leave the wires worth doing.

## Check when compiling
- `USynthComponent`: `Init`, `OnGenerateAudio`, `SynthCommand`, `AttenuationOverrides`.
- `FSlateRoundedBoxBrush` with float radius; `FSlateDrawElement::MakeLines` with `FVector2f`; `Measure` converted to `FVector2D`; `UWorld::GetGameViewport`.
- `PlayDynamicForceFeedback` with six arguments; `GetInputAnalogKeyState(MouseX)` as mouse movement of the frame.
- `SetNetUpdateFrequency`, `SetMinNetUpdateFrequency`, `SetNetCullDistanceSquared` in a constructor.
- `FMath::PointDistToSegment`, `PointDistToLine`; `UPointLightComponent::SetIntensityUnits`.
- `EAutomationTestFlags::EditorContext | EngineFilter`.

## Needed from others
- **BCCombat** raises `BC.Event.Combat.Shot` on the server and `OnCombatAction(Fire)` on the shooter's machine. **BCCharacter**: a seat whose `Vehicle` is a session actor; clips `safecrack lockpick hotwire arm_wrestle fishing photograph saxophone write`, all optional.
- **BCUI** or BCEconomy: a place to start the games that need no table. **BCWorldGen**: `BCWaterSubsystem`; without it the player's word is taken that there is water.
- The casino table already carries a modelled game (`table_poker`); under live cards it should be an empty table. `pool` and `piano` marks have no game here.
- BCOnline: a player whose line drops in a gallery gets their own guns back with the body; a record written in the middle of the game still holds the lent one.

## Test plan
1. `Automation RunTests BC.Minigames`.
2. Alone: every game once with keyboard and mouse and once with a gamepad; leave each half way and check controls, weapons, money and camera.
3. Two and six clients, `Net PktLag=100 PktLoss=2`: a full poker table; one joins between hands, one pulls the plug while all in: the money in the world must add up.
4. A client that joins during a hand, a throw, a song and a balloon round sees the same as the others.
5. Safe at 200 ms: ticks stay in step with the hand.
6. Hot-wire while a friend shoots; get hit at the table; the host leaves during a race.
