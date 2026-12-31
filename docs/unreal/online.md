# BCOnline: playing together
Hosting, joining, reconnecting, changing hosts, saving. **Written, not compiled.** First draft for contributor 2, who leads this area; the design is the browser version's (`docs/systems/multiplayer.md`).

## How it works
- The host's game is the server (a listen server; a dedicated server works too, without a host to replace). Solo is the same thing with the door shut.
- **Codes.** Five letters without I, L, O. A small UDP beacon on its own thread answers "who has KDRMP?" on the local network and at known addresses; Epic Online Services (EOS) answers over the internet. `KDRMP@203.0.113.5` works with a forwarded port and no account.
- **Who may come in:** `EBCJoinAccess`: Solo, Invited (code), Friends (EOS presence, or code), Local (anyone on the network). Checked by the host in `PreLogin`, with version, bans and wrong guesses.
- **Names.** A name is sent only when the player typed one (`BCName`). Everybody else is called like the character, in every list, message and log, and the name changes with the character (`NameByCast`). `UBCLocalPlayer` keeps back what the engine would send instead: the name of the computer, which without an account is both the nickname and part of the player id. Never write `GetPlayerName()` of a state that `ABCOnlineGameMode` has not named yet.
- **Identity.** Each player has a secret key per game, kept in `Saved/Online/profile.json`. The host stores only its hash. A key opens the place, the character and the record; a name does not.
- **The line drops.** 2.5 s of silence: "bad connection". A break of ten seconds is survived in the same world. 14 s: the place is marked away and kept for 60 s, and coming back means loading the map; character and cast id stay reserved. The guest tries the old host for 5 s, then looks for a new one. BCCharacter keeps the body (`IBCPartyInterface::Reclaim`); after that body is gone the player is rebuilt from the record: place, clothes, weapons, ammunition, money, seat. Sacks stay where they were dropped, so money never doubles.
- **The host goes.** Every guest holds a copy of the world: compressed sections of text, checked each 10 s, only changed ones sent. What people know, plan and tell each other (`life legend minds ripples`) goes with every third copy, and guests behind the first two heirs get a copy once a minute. The guest who joined first takes over; the next one waits 8 s per rank for a sign of life. The heir adds what it saw until the end (positions, money, clock, cars), opens the world with the same code and a higher *generation* number, and says "I am loading, wait" from the beacon thread meanwhile. The others find that number and follow, each into their own place. A host who leaves by the menu sends a last full copy first.
- **Time a change of host takes:** detection (0 s after a goodbye, about 25 s after a crash: 14 of silence, 5 for the old host, 6 of patience) plus one loading of the map. The map is loaded again because the engine cannot turn a client's world into a server's. "Within seconds" therefore depends on the loading time of `BC_World`; measure it with `net_soak.py`.
- **Joining late:** all state is replicated properties, no multicasts here. The newcomer appears beside the calmest friend, on dry ground in the same room; if everybody is being shot at, is arrested or watches a scene, 15 to 40 m away at the edge of a street and out of sight. Never in a cell or on a roof.
- **Saves** belong to the host: `Saved/Online/Games/<id>.bcsave`, every minute, when leaving, and the previous one as `.old`. The minute's file is packed and written on another thread, and the modules are read about 1 ms at a time; clock, players, cars, sacks, `economy film missions minigames` are always read in the same moment. Written beside the old file first. Players' records are inside, by hashed key. A guest who took over, or gave up waiting, has the game too.

### What a guest sees
| Moment | On the screen |
|---|---|
| Page "Join a friend" | the list of games at home, asked for once a second as long as the page is open. No network, or not allowed by macOS: the reason and where to change it |
| Code typed, host still loading | "X is still opening the game. You join as soon as it is ready." No time limit while the host says so |
| Host busy (changing worlds, saving for the last time) | "The host is busy. Trying again by itself", every 2 s, 15 times |
| Different versions | at once, before connecting: whose copy is older and which way to copy it. Unreal 5.8 and 5.9 count as different |
| Let in | the page stands still while the map loads, then black with one line, until there is a body to stand in |
| Bad line 2.5 s, lost line 14 s | "The connection to the host is bad. Hold on.", then "The connection was lost. Trying to get back" |
| Host leaves | "The host left. Another player takes over", and for the first guest "You are the host now." The map loads once |

### Two computers in one house
The question goes to everybody, to each network this computer is in (cable and Wi-Fi), and to where friends were found before. The host's notice names an address to type if all that fails. **macOS 15 and later** ask each person once whether the game may use the local network; without a yes neither questions nor answers leave the Mac, and the host's Mac has to say yes too. So the host's game calls out once when it opens, while somebody sits there. The text of that question is in `Build/Mac/Resources/Info.Template.plist`. The app is signed for nobody, so a new build may be asked again (Apple, TN3179).

## Files
| File | Contents |
|---|---|
| `BCCore/Public/Interfaces/BCOnlineInterface.h` | `UBCOnlineServiceBase` (everything menus need), `IBCSaveable`, `FBCCrewMember` |
| `BCOnlineSubsystem` | This machine: states, joining, repairing, taking over, profile, `IBCUIProvider` |
| `BCOnlineGameMode` | The host: door, places, grace, autosave, tickets |
| `BCOnlineLink` | Private actor per guest: ticket, world copy in chunks, requests |
| `BCOnlineStateComponent` | On the game state: crew list, code |
| `BCWorldSave` | Save format, patches, reading and writing the world |
| `BCLanBeacon`, `BCSessionService` | Finding games: network and EOS |
| `BCSoak`, `Scripts/net_soak.py` | Robots |

## For other modules
**Saving:** implement `IBCSaveable` on a game state component or subsystem; nothing to register. World text goes to `WriteSave`, a player's to `WritePlayerSave`. Same state must give the same text. Law, Life, Missions, buildings, felled plants, sacks and cars are read through their existing interfaces, unless they also implement `IBCSaveable`.
**Crew:** `UBCOnlineServiceBase::Get(this)->GetCrew(...)` lists those away too. Events: `BC.Event.Online.Away`, `.Back`, `.Gone` (server).
**Menus:** `IBCUIProvider` actions of `BCUIInterface.h`. Extra: `online.host` with Amount -1 is a solo game and Id `new` always starts a new one; `online.ban`; `game.delete` with a save id; `online.join` without Id goes back to the dropped game.
The world behind the title screen has no plan and is never saved.

## Network model
| State | Where | Late join |
|---|---|---|
| Crew, code, access | game state component, on change | complete |
| Ticket, world copy | `ABCOnlineLink`, owner only, reliable, 800-byte chunks, 12 unconfirmed at most | sent anew for each connection |

**Trust:** clients may only ask for a cast id, say goodbye, confirm chunks and report talking. A guest can read the world copy it holds (stashes, plans); that is the price of host takeover among friends. A machine that claims to continue a game must know its secret.
**Split games:** if only the first heir's line breaks and it cannot reach the host even by beacon, it goes on alone in its own copy; the real game is not affected.

### Budget per guest, six players spread over the map
| | Bytes/s |
|---|---|
| Five other players, always relevant, 20 to 30 Hz | 9,000 |
| Up to 25 people within 160 m | 11,000 |
| 6 moving cars | 7,000 |
| Law, combat, doors, props | 4,000 |
| World copy (unchanged on `next`) | the first two heirs 1,400, the others 650 on average, 8,000 peak (estimate, late game). The first whole copy: 54 KB packed, 7 s |
| **Total** | **33,000; alarm at 40,000** |

Host upload: about 165 KB/s (1.3 Mbit/s) for five guests. `ConfiguredInternetSpeed` (200,000) leaves room for joining. These are estimates from field sizes; `BC.Online.Crew` on the host and `net_soak.py` show the truth.

### Iris
The core turns Iris on, so the old Replication Graph is **not** used: a project has one or the other. Distances, priorities and dormancy already sit in each actor (players always relevant at priority 4, cars 2.4, passers-by 1.5 within 160 m, parked cars and doors dormant), which Iris reads. To add in `DefaultEngine.ini` after checking the names in `Engine/Config/BaseEngine.ini`, because they changed between versions: spatial filter as default with 200 m cells, sphere prioritizer 20 m to 100 m.
If Iris itself is the problem, `net.Iris.UseIrisReplication=0` must also work: nothing here depends on it.

### Smoothing
`UBCNetTuningSubsystem` gives every simulated person exponential smoothing, 0.12 s for position and 0.08 s for turning; over 2.56 m it catches up faster, over 5 m it jumps. Cars smooth themselves (`docs/unreal/vehicles.md`).

### Known limits
- The network review asks for a random token instead of the player name when a waiting character is given back. The token is the key above; BCCharacter still looks by account id or name first, so the host keeps names unique and refuses a stranger who shows the id of somebody who is away.
- Closing the window as host is not a goodbye: guests notice it like a crash and continue from a copy that is at most ten seconds old.

## Settings
`Config/DefaultBCOnline.ini`, explained in `BCOnlineSettings.h`. **Requests to the core and character leads:**
1. `DefaultEngine.ini`: `GlobalDefaultGameMode=/Script/BCOnline.BCOnlineGameMode`. Until then the module sets it at start. A Blueprint game mode must derive from `ABCOnlineGameMode`.
2. `DefaultBCCharacter.ini`: `ReconnectSeconds=60`, equal to `GraceSeconds`. With 30 the body disappears after 30 s and the rest of the grace uses the record.
3. For voice, `DefaultEngine.ini`:
```
[Voice]
bEnabled=true
[OnlineSubsystem]
DefaultPlatformService=Null
bHasVoiceEnabled=true
```
**Friends get quieter with distance** with the engine's own voice component and fading, when `BC_ENGINE_VOICE` in `BCOnlineSubsystem.cpp` is 1. It is 0 now, so that nothing about voice can stop a build. Not tried with Iris.
Push to talk uses the engine's voice channel; mouths move for whoever talks. Better voice (positional, noise suppression) can replace `SetTalking` and `SetMuted` alone.

### Internet play with EOS
1. Create a product at dev.epicgames.com/portal, with a client of type Peer2Peer. Contributor 2 or Matthew has to do this.
2. Enable the plugin `OnlineSubsystemEOS` in the `.uproject` (the project now enables only `OnlineServicesEOS`, a different interface).
3. Settings. **Never commit the ids and secrets: this repository is public.** Put them in `unreal/BonnieClyde/Config/UserEngine.ini` and add that file to `.gitignore` first:
```
[OnlineSubsystemEOS]
bEnabled=true
[/Script/OnlineSubsystemEOS.EOSSettings]
DefaultArtifactName=BonnieClyde
+Artifacts=(ArtifactName="BonnieClyde",ClientId="",ClientSecret="",ProductId="",SandboxId="",DeploymentId="",EncryptionKey="")
```
The module then changes the net driver by itself for internet games and back for plain ones. Without these lines everything else works. Opening a solo game to the internet saves and loads the world once, because the driver is chosen when the world opens.

## Console
`BC.Online.Host <0-3> <save>`, `.Open <0-3>`, `.Join <code|address|code@address>`, `.Rejoin`, `.Leave`, `.Cast <id>`, `.Kick <id> <1=ban>`, `.Mute <id>`, `.Save`, `.Saves`, `.Crew`. Bad line: `BC.Net 50 2 10`.

## Check when compiling
Written from memory of the API; Epic's documentation site could not be reached from this machine.
- `UEngine::CancelPending(UWorld*)`, `SetClientTravel`, `FWorldContext::TravelURL`: must be public.
- `UNetConnection::LastReceiveTime`, `UNetDriver::GetElapsedTime`, `GetLocalAddr`, `AGameSession::GetNextPlayerID`, `APlayerState::SetPlayerId`.
- `UGameMapsSettings::SetGlobalDefaultGameMode` (module EngineSettings).
- `FCompression::CompressMemoryBound` and `CompressMemory` with `int32` sizes.
- EOS net driver class name: three known names are tried in `UseNetDriver`.
- `IOnlineSession::UpdateSession` with EOS changing custom attributes; search by custom attribute.
- Voice channel together with Iris.
- `FUdpSocketBuilder::WithBroadcast`, `ISocketSubsystem::GetLocalAdapterAddresses`. Whether a refused broadcast really makes `SendTo` fail on macOS: only then the help text appears.
- `FPacketSimulationSettings::PktIncomingLoss`, `FWorldContext::PendingNetGame`.
- Ten seconds without a word on one connection: the engine must accept the jump in packet numbers. `net_soak.py --only join,short` shows it. If not, `LostSeconds=8.0` brings the old way back.
- Behaviour: engine failures order travel to `?closed`; `StopReturnToTitle` cancels that before the next frame. If the title screen flashes up during a change of host, look there first.
- `net.*` and `p.*` names in `DefaultBCOnline.ini`: unknown ones are named in the log.

## Test plan
1. `python3 Scripts/net_soak.py --players 2 --only join`, then `--players 2`, then without anything for six. Fifteen scenarios, by itself, and a long evening with `--only join,long --long 240`; the result is in `Saved/Logs/net_soak_send_back.txt`. It fails on more than 3 unexplained jumps a minute, more than 40,000 B/s, a missing body, two hosts, lost money or character.
2. By hand: guest drives with the host as passenger, host pulls the plug. The guest hosts, both sit in the car again.
3. Guest with a sack and a wounded partner drops for 20 s, for 45 s and for 3 minutes.
4. Join by code and from the list on a second computer, with macOS asking about the local network on both; wrong code eleven times; seventh player.
5. Host loads another save with guests inside: all follow, new records for a new game.
6. Fill the disk or make the folder read-only: one message, the game goes on. Cut a save file in half: the `.old` one opens.
7. Six real players on home lines with EOS, one behind mobile data.
