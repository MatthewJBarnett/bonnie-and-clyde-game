# The app for the Mac
The game of `V1.md`: Grapevine, as an app. **Written, never run.**

## Making it
1. Import the art, run all steps of `build_all.py`, build `L_Grapevine` (`bc/slice.py`). Close the Unreal editor.
2. `Scripts/package_mac.sh`. The first time takes long, because all shaders are compiled. `AGAIN=1` cooks only what changed, `SKIP_BUILD=1` keeps the program, `STRICT=1` stops at the first asset that does not cook.
3. The last lines say where the app is and how large. If it fails: the first errors, and the log `Saved/Logs/package_mac.log`.

It is signed for nobody ("ad hoc"): no account, no upload.

## Opening it on another Mac with an Apple chip
1. Give away the whole folder `Saved/Package/.../Mac`, not only the app if data lies beside it: right click, Compress. The zip goes from Mac to Mac without a stranger's computer in between:
   - **In the same room: AirDrop.** Encrypted, needs no account when both choose "Everyone for 10 minutes".
   - **In the same house:** System Settings, General, Sharing, File Sharing on one Mac; the other opens it in the Finder under Network. Switch it off afterwards.
   - **In two houses:** the same File Sharing over the private network of the two Macs ([online.md](online.md), way A): Finder, Go, Connect to Server, `smb://` and the address that begins with 100. Never open a port of the router for File Sharing. Or a stick (formatted APFS or ExFAT; FAT32 holds no file over 4 GB).
   - Not by mail, cloud storage or a GitHub release: that is uploading.

   Unpack it into Applications.
2. Double click. macOS says: "Apple could not verify ... is free of malware that may harm your Mac or compromise your privacy." Click **Done**, not Move to Trash.
3. System Settings, Privacy & Security, scroll down, **Open Anyway** (it stands there for about an hour), confirm with **Open Anyway** and the password or the finger. Only the first time. Right click and Open no longer helps since macOS 15.
   An app that was copied from a drive or by File Sharing carries no mark of having been sent, so 2 and 3 should not come. By AirDrop they do. Without an account at Apple (99 dollars a year) no script can take them away. **"Is damaged"** means that the seal broke on the way: send it again as a zip.
4. When it asks about **devices on your local network**: Allow. When the firewall asks about **incoming connections**: Allow. Without these two nobody finds the other's game.

Both Macs need the same app: a game with other data is refused with a message.

## Where the app keeps its things
macOS gives the app a box of its own, `~/Library/Containers/<its name>/Data`; the last line of `package_mac.sh` prints it. In the Finder: Go, Go to Folder. Inside:
- logs, pictures of `BC.Look`, `BC.Perf` texts: below `Library`, in a folder `Saved`; the log names each file that is written
- **`-abslog` to a place outside of the box writes nothing**, without a word. `Scripts/app_box.sh` gives the right path; `soak.sh`, `pso_cache.sh` and `by_time.sh` use it. When macOS asks whether the terminal may see data of other apps: Allow. `night.sh`, `check_next.sh`, `tour.sh` and `measure_new.sh` run the game from the editor's program, which has no box: nothing changes for them.
- the notes of F8: `Grapevine notes` on the desktop. The app has a right for exactly this folder (`Build/Mac/Resources/Sandbox.Server.entitlements`; from the next app on, **not tried**). If macOS refuses all the same, they are in the box, in `Saved/Grapevine notes`. App 1 always puts them there.

**Saved games lie outside of the box, in one place for every copy of the game**: `~/Library/Application Support/BonnieClyde/Online` in the real home folder. App 1, app 2, later apps and `Play Grapevine.command` then see the same games, and `Internet.ini` lies beside them. The app has a right for this folder; `package_mac.sh` signs again when a right is missing. If macOS refuses all the same, the log says so and the games stay in the box. **Not tried.**
- Saves of **app 2** (31 December, without a box) are in that place already.
- Saves of **app 1** (in its box) are copied there when a newer app starts for the first time. Nothing is overwritten or removed, and a copy that stops half-way does not count. The same game in both places: the later state stays; when app 1 has gone on with a game that was brought before, that state comes as a second game, "(from the older app)", at the next start.
- Two copies at the same time: the second one takes `Online_2`, as before.

**Why the box stays**: outside of the App Store Apple does not ask for it, so an app without it would be allowed. But this game opens a port to other computers, and in the box a fault in it cannot reach anybody's files; and without it the next app could not fetch the saves of app 1. To do without: take `app-sandbox` out of the file of rights.

## What is loaded by name
The cooker follows references from the map. Everything else is loaded by name, breaks first in a packaged game, and is therefore listed in `Config/DefaultGame.ini`.

| Loaded by | Where | In the app through |
|---|---|---|
| All texts and tables, map data, brands, buildings | `Content/Data/*.json`, `Data/World/*` | staged as files |
| Typefaces and pictures of the pages | `Content/Data/UI/*.ttf`, `*.png`; `/Game/Generated/UI/T_UI_*` first | staged; cooked folder |
| `UBCModelAsset::MakePath`: cars, props, trains, minigames, law, weapons | `/Game/Generated/Art/<area>/DA_*` | cooked folder |
| Players | `/Game/Generated/Characters/DA_Body_*` | cooked folder |
| Townspeople, traffic, state trees | `/Game/Generated/AI` | cooked folder |
| Sounds | `/Game/Generated/Audio/DA_AudioBank` | cooked folder |
| Effects of guns and cars | `/Game/Generated/Combat`, `/Game/Generated/Vehicles` | cooked folders |
| Sky, clouds, weather, world colours | `/Game/Generated/Environment`, `/Game/Generated/Materials` | cooked folders |
| Prompts and small things, posters, mission props | `Interaction`, `Life`, `Missions`, `Props`, `Surfaces` | cooked folders |
| Signs of the shops | `/Game/Generated/World/Buildings/Materials`, `/Textures` | cooked folder |
| Boxes and the plain figure for what is missing | `/Engine/BasicShapes`, `/Engine/Tutorial/.../Character` | cooked folders |

Nothing reads `SourceArt` or runs Python while the game runs. Not in the app: the sandbox, West Dallas, Stringtown, the big map. `BC.Slice` and the tests need the editor.

A new folder under `/Game/Generated` whose assets are loaded by name needs a line in `DefaultGame.ini`.

## The small game
On `L_Grapevine` the game shows only what is there: `[TownGame]` in `Config/DefaultGame.ini` lists its places, jobs and encounters, `BCTestMap::IsTownGame` is the switch. The big map and the slices of the story do not read it. Added to the bank: two jobs at the hotel, and the encounters that need no other town. Hidden: the story, other places on the road map, markers there, the prison, telephones of missing houses, "My friends" (needs a service on the internet). It begins on Monday, 29 May 1933 (`FirstDay`): all ten characters are alive and free, and it lies between two chapters of the story. A job that opens later stays hidden until its day.

## Two computers in one house
1. Host: New or saved game, **Everybody on this home network**, Start a new game. A message shows the address. If macOS asks about the local network: Allow, on both Macs.
2. Guest: Join a friend. The game appears in the list within a few seconds, also if the host starts later; otherwise type the address, such as 192.168.1.20.
3. Nothing happens? Both the same app, both in the same network (not one in the guest network), both allowed "local network" and "incoming connections". The game uses UDP 7777 and 14555.

A saved game remembers its map ("Grapevine only" or "The whole country" in the list). It opens there, or says politely that this copy of the game does not have that map. A guest lands on the map of the host; without that map the host refuses with the reason.

## Test of the whole map in the app
Only when `BC_World` was packed. In a terminal, with the path of the app: `BonnieClyde.app/Contents/MacOS/BonnieClyde /Game/Generated/World/BC_World -bcplay -BCWorldTour -log`. It visits every town and bridge, writes `TOUR yes` and `TOUR NO` lines to the log, and closes. Not run yet.
