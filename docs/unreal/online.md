# BCOnline: playing together
Hosting, joining, reconnecting, changing hosts, saving. **Written, not compiled.** First draft for contributor 2, who leads this area; the design is the browser version's (`docs/systems/multiplayer.md`).

## How it works
- The host's game is the server (a listen server; a dedicated server works too, without a host to replace). Solo is the same thing with the door shut.
- **Codes.** Five letters without I, L, O. A small UDP beacon on its own thread answers "who has KDRMP?" on the local network and at known addresses; Epic Online Services (EOS) answers over the internet. `KDRMP@203.0.113.5` works with a forwarded port and no account.
- **Who may come in:** `EBCJoinAccess`: Solo, Invited (code), Friends (shown to friends at Epic, with the code), Local (anyone at home; from elsewhere with the code). Checked by the host in `PreLogin`, with version, bans and wrong guesses.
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
| Host leaves | "The host left. Another player takes over", and for the first guest "You are the host now. The game runs on your computer." The map loads once |

### Two computers in one house
Ten steps for players: [two-macs.md](two-macs.md). While friends are in the game the screen stays on (`KeepAwake`), and macOS does not slow a host's window down (`LSAppNapIsDisabled`). A guest who took over without a goodbye goes back to the old host by itself only within four minutes; after that both are told that there are two games.

The question goes to everybody, to each network this computer is in (cable and Wi-Fi), and to where friends were found before. The host's notice names an address to type if all that fails. **macOS 15 and later** ask each person once whether the game may use the local network; without a yes neither questions nor answers leave the Mac, and the host's Mac has to say yes too. So the host's game calls out once when it opens, while somebody sits there. The text of that question is in `Build/Mac/Resources/Info.Template.plist`. The app is signed for nobody, so a new build may be asked again (Apple, TN3179).

## With friends in Grapevine
Read by code on 31 December 2026, for two and for six, from the first page to the end of the short bank job. Nothing compiled or played. Worst first.

**Open**
| | What two brothers meet | Where | Better |
|---|---|---|---|
| 1 | **From two houses nobody gets in without preparing**: a program for a private network on both Macs, or a port in the router, or ids from Epic; then the guest types code, @ and address. The code alone works only at home | "Two brothers in two houses" below; `BCSessionService.cpp` | Epic's ids once, then the code is enough. An owner has to do that part |
| 2 | **The host has to know that a new game is closed**: New game, Esc, Friends, then a line "Who can join (click to change)" that does not look like a button. (Corrected: nothing is loaded again. Every world is opened ready for guests, `TravelAsHost`; only with ids from Epic it opens once more) | `BCPagesFront.cpp`, "new"; `BCPagesGame.cpp`, "door" | Open with the code from the start, without a word about it |
| 3 | The page "Join a friend" asks for a name, a code and explains addresses, although at home one click on the list does it | `BCPagesFront.cpp`, `Build` of that page | The list first and large; code and name under "From another house" |
| 4 | Friends can shoot each other. **Decided by the owner: that stays** | `BCCombatWorldComponent.h`, `bFriendlyFire = true` | |
| 5 | Somebody who is wanted, hurt or in handcuffs when the job begins stays outside of it, without goal or marks. The way in is a page | `BCMissionsComponent.cpp`, the loop over `Crew`, and `UpdateCrews`: only new players are taken in | Take them in as soon as they are free, except whoever left the job by their own will |
| 6 | One of them reaches the goal: the step is done for both, also when the other is far behind | `BCMissionRunServer.cpp`, `IsArrived`; `TickEnter` waits 8 s for people within 25 m | Good for speed. Watch whether the second one feels left behind |
| 7 | After a death or an arrest one stands at City Drug or the little jail, not beside the friend | `BCPartyComponent.cpp`, `Respawn` | Beside the friend when that one is calm and has no stars |
| 8 | Six with one car: four seats, the others need a second one | `BCInteractionSubsystem.cpp`, "Another car" | Seen by nobody yet |

**Right by code**: goal, marks, stars, wallets, drawers and "Rob" come from the host and are the same for everybody. A wallet belongs to whoever walks over it, once. The money of a store is divided among all who took part. E at a car with the friend at the wheel takes the next seat and never pulls a player out. A friend can free somebody in handcuffs for five seconds, and help somebody up for twenty within 60 m. The host saves for all.

**Changed**: the wallet falls for whoever aims, not for whoever stands nearest. Both are in a job from the beginning wherever they are in town, and so is somebody who joins later. One "Try again" is enough for both, and silence counts as yes. Arrested or shot one after the other while losing the police is a failure and no longer an escape. No goal "Get out of jail first". The first click on "Who can join" opens the game for the home network.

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

### Two brothers in two houses
**The simplest way, for the two of you.** One of you signs up at tailscale.com, invites the other by e-mail, and both of you install the Tailscale app on your Macs and sign in; that is needed only once and takes about fifteen minutes. The personal plan costs nothing and is meant for up to six people who don't use it for business (found by a search of their website on 31 December 2026, so look at the price once more when you sign up). After that, the one who starts the game opens Esc, Friends, copies the line under "If the code does not work" and sends it, and the other one pastes it under "Join a friend".

Read in the code and in Epic's documentation on 31 December 2026; nothing tried on a real line yet. Three ways, all over the same page "Join a friend". The host always starts with **"People with the code"**. Best for a start: **A**.

| | A. Private network between the Macs | B. A port opened in the router | C. Epic Online Services |
|---|---|---|---|
| Works today | yes, nothing to change in our code | yes | written up to the ids, never run |
| Needs | a small program on both Macs (for example Tailscale or ZeroTier) and an account with its maker. Tailscale's personal plan is free for up to six people without a business, by a search of their website; the page itself could not be opened from here | access to the host's router, and an internet line with a public address. Lines without one cannot do it | an Epic account for each, and once some work on Epic's website |
| Who can knock | only the Macs of that network | the whole internet; the code and ten tries stand in between | players of this product; they need the code too |
| On the way | encrypted by the program | not encrypted | over Epic's peer-to-peer connection |
| Address of your home | the program shows the other Mac its private address | known to everybody you give it to | Epic warns that player addresses can be visible in peer-to-peer sessions |

**A, in five steps**
1. Both install the same program from its maker's website and sign in there. One invites the other into their network.
2. In the program, each Mac now has a private address, with Tailscale one that begins with 100. The host copies theirs.
3. The host starts the game with "People with the code". When macOS asks about incoming connections: Allow.
4. The host sends code, @ and address, such as `KDRMP@100.101.2.3`. The code is under Esc, Friends and game code. For addresses that begin with 100 a message in the game shows the whole line.
5. The other one chooses Join a friend, types exactly that and joins.

**B, in five steps**
1. The host opens the settings page of the router and looks for "Port forwarding".
2. New rule: **UDP**, port **7777**, to the host's Mac. Nothing else, and never "all ports" or "DMZ".
3. The host reads the internet address ("WAN") on the same page. If it begins with 10, 192.168, 172.16 to 172.31 or 100.64 to 100.127, nobody can reach it from outside: take A.
4. The host starts the game with "People with the code" and sends code@address, such as `KDRMP@203.0.113.5`, to the friend only.
5. After playing, the host deletes the rule. The address can change, so look it up again next time.

**C, once on the website** (dev.epicgames.com/portal). Epic calls these services free, and the guides we read ask for no payment.
1. Sign in with an Epic Games account and create the organization the page asks for.
2. Organization, Members: invite the other player's Epic account. **Needed**: until Epic has reviewed the brand, only members of the organization can sign in to the game.
3. Create a product. Then add a client policy of the type **Peer2Peer** and a client that uses it. Never "TrustedServer".
4. Epic Account Services: create the application of the product, with Basic Profile, Online Presence and Friends, and link the client of step 3. The brand settings may stay empty.
5. Copy the five values of the product into a text file on **both** Macs, `Library/Application Support/BonnieClyde/Internet.ini` in the home folder:
```
[Internet]
ProductId=
SandboxId=
DeploymentId=
ClientId=
ClientSecret=
```
A game for "People with the code" then goes over Epic: a browser asks each player to sign in the first time, and after that the code alone is enough. **The file never goes into git**: this repository is public. For the editor `unreal/BonnieClyde/Config/UserEngine.ini`, which git ignores, takes the same lines. The log names the file and how many ids it holds, never a value.

**What was missing until 31 December** (`BCSessionService.cpp`): the plugin `OnlineSubsystemEOS` was not switched on in the project (now, as optional); `bUseEAS` and `bUseEOSConnect` were not set; the key was called `EncryptionKey`, which packaged games remove, and is `ClientEncryptionKey` (engine reference of 5.9, not seen for 5.8); a packaged app had no place for the ids.
**Only real ids can show:** whether the network driver works although Epic is not the first service of the project (`DefaultPlatformService=Null`), and whether Epic's list accepts our own attributes. The driver is `NetDriverEOSBase`, as in the documentation of 5.8 and 5.9. A and B do not depend on any of it. Opening a solo game to the internet saves and loads the world once, because the driver is chosen when the world opens.

### Who gets in, and what others learn
- Without the code nobody gets in, except at home when the host has chosen "Everybody on this home network". That now really means home: before, with an open port, anybody on the internet could have walked in there. After ten wrong codes an address is refused.
- Epic's list shows a scrambled code (`HashCode`), so reading the list does not open the door. It also shows the name the host has typed and the version. An invitation through Epic does not carry the code; who joins for the first time has to be told it.
- Addresses: guests receive only home and private addresses of the others, which they need when the host leaves; internet addresses are no longer passed on. So over B the game cannot move to another host by itself. The log writes "the internet" instead of an address. The two ends of a direct connection always know each other's address.
- Names: only what somebody has typed, never the name of the computer.

### Over a real line: 60 to 120 ms, 2 of 100 packets lost, one on Wi-Fi
From the code, not measured. "Waits" means one way to the host and back.
| | At once | Waits | Mended on 31 December |
|---|---|---|---|
| Walking, cover, own car, doors, own gun | yes | only corrections | |
| Hitting somebody | own shot, flash and recoil | who is hit, judged by where they stood on the shooter's screen | the host looks back 0.35 s instead of 0.25, because a shot that is sent again was judged too late |
| Two shots shortly after each other, one packet lost | | | both arrive together, and the second was refused. Two are now allowed at once |
| Shooting at a moving car or its driver | | | cars are shown 0.05 s later than people, and the host did not count that: 1.2 m at 90 km/h |
| In a friend's car | the hand reaches for the door | the seat; the car is shown a little in the past | on an uneven line the car is shown up to 0.1 s later still, so that it does not jerk |
| Scenes, voices | start 0.15 s ahead, together for both | | |
| Trades, talking, taking sacks | the hand moves for sacks | the rest; a lost packet makes it longer. A second click does not buy twice | |

A longer look back has a price: somebody may be hit up to 0.35 s after reaching cover, on a very bad line only.
A cable is worth more than any setting; else 5 GHz Wi-Fi near the router and no large downloads meanwhile.
**Test on one computer:** `python3 Scripts/net_soak.py --players 2 --lag 120 --loss 2 --jitter 30`.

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
