# A second Mac that builds the game
For a Mac with an Apple chip, for example an M5 Max. Not tried on a Mac yet.
1. From the App Store: **Xcode**. Open it once and let it finish.
   Apple's shader compiler is a download of its own, free: `xcodebuild -downloadComponent MetalToolchain`. `check` says whether it is missing. Xcode 27.3 with Unreal 5.8.2 is the pair that has been seen to work.
2. From the Epic Games Launcher: **Unreal Engine 5.9 or 5.8** (Library, plus sign). iOS, Android and Windows parts can be left out.
3. **120 GB free.** The art alone is about 14 GB, the finished assets are larger.
4. In a terminal:
```
git clone --depth 1 --single-branch https://github.com/MatthewJBarnett/bonnie-and-clyde-game
cd bonnie-and-clyde-game
unreal/BonnieClyde/Scripts/second_mac.sh check
unreal/BonnieClyde/Scripts/second_mac.sh
```
`--single-branch` matters: without it Git downloads the whole art twice.

`check` says in a few lines what is missing. The second command does everything: art, compile, assets, Grapevine as a first app, the whole map, the whole game as an app. The first time takes many hours; the same command goes on where it stopped. Progress: `Saved/Logs/by_time.txt`.

### The first import: play early
Measured on an M5 Max with 5.9, first time, with the scripts as they were on 31 December: materials 91 s, all models 2,757 s, the town 312 s, people 215 times 3.9 s and then 215 times 11.6 s (56 minutes), Bonnie and Clyde last of all.
Now, in this order (`FIRST` and `REST` in `Content/Python/build_all.py`):
1. **What Grapevine needs:** materials, sky, about 520 of 2,040 models (worked out from the plan of the town), the ten players, one body of each kind and the people of Grapevine, cars, weapons, sounds, the voices of the first missions, the town.
2. Everything else.

**Nobody plays before all of it is there** (changed on 31 December: the first demo was started beside the import, and most of it seemed broken; see "What half a copy looks like"). `Play Grapevine.command` starts the game only when `Scripts/complete.sh` finds nothing missing: every step ended, none failed, the assets of `Content/Data/complete.txt` exist, the program is newer than the code, and nothing is being built. Otherwise it says what is missing and about how long that takes, builds it, and then starts. The first page of the game checks the single assets of the same list and lets nobody into half a game. **Whoever renames an asset of that list changes the list too, or nobody can play.** `tools/all-checks.sh complete` compares the list with the import scripts. For developers: `INCOMPLETE=1 "./Play Grapevine.command"`, or `-BCIncomplete` for the game alone, starts what is there.

Assets are written without a picture for the content browser (`UBCEditorLibrary::SaveQuietly`; that picture took about 0.3 s for every small material), about fifty at a time, and a person's mesh is changed and saved once instead of up to three times. A crash costs at most the last group of six people; whoever was finished before is never made again. Tried with stand-ins for Unreal: stopped at the 20th of 34 people, the next start makes 16 (18 were on the disk), the third none; one changed file, one person.

**Where the 11.6 seconds a person went** in the old second round. Measured is one number: the editor's own saving, with a picture for the content browser, took 0.29 s for one small material. The rest is read from the scripts: some eight materials and pictures of a person, 2 to 3 s; the mesh changed and saved up to three times, and built anew by the engine each time, 3 to 5; the engine's own thinning, twice, 2 to 4; clearing memory, under 1. Reading the file was the first round, 3.9 s. Shaders are no part of it: people share a few master materials.
**Now** there is one round, one change of the mesh, no pictures, and the artists' own lighter versions where they exist. The log says it in numbers after each run, so nobody has to guess again: `characters: 45 people in ... s, ... s each: Unreal reads the file ... s, clothes, materials and lighter versions ... s, writing files ... s, ...`.
**The bar of Unreal** now counts people as well: "People: 21 of 45, about 6 minutes for the rest of them. Now: dot_kimball". The minutes go by the size of the files and the last twelve people, because the ten come first and are four times as large.
**Back to the slow ways**, if one of the short ones is ever at fault, in front of `second_mac.sh`: `BC_BATCH=1` writes each asset at once, `BC_ORDER=whole` makes everything before one can play, `ASSETS=again` makes everything anew.
**Not done:** several Unreal editors at the same time, each for a part of the people. It might take a third of the time with 64 GB of memory, but all people hang on one skeleton file, and two programs would write it. Rather hand the finished people over, below.

### The first time without typing, step by step
For a Mac that has an old copy of `main` and Unreal. By the files, tried only with a stand-in for Unreal on Linux, never on a Mac.
1. Open **Get the game.zip**, then double-click **Get the game.command**. macOS stops it once: click **Done**, not Move to Trash.
2. System Settings, Privacy & Security, scroll down, **Open Anyway**, and confirm with the password or the finger.
3. If macOS asks whether **Terminal** may open files in Downloads, Desktop or Documents: **Allow**.
4. If the game or Unreal is open, the window asks to close it. That comes in the first minute, so stay until it says "Your Mac now builds the game".
5. Then go away for **about an hour, 1 1/2 when the last import was never finished**: an estimate, see the table below. The Mac is plugged in, its lid is open. Unreal opens and closes by itself.
6. The game opens by itself and prepares the town for some more minutes. If macOS asks about the **local network** or **incoming connections**: Allow.

**Before the branch `play` exists** the window says that the new version isn't ready yet, and changes nothing. **Saves and settings of the old game stay.** Its settings go on, changed keys and seen hints are forgotten once. Its saved games stand under "Load game", not under "Continue", and "New game" comes first; nobody has tried whether an old one still plays well. An import of the old version that still runs is stopped. A second window says that the first one does it already. What Git and the tools say goes to `Saved/Logs/update_tools.txt`.

**What stops it, and what does not:** a closed lid only pauses. Without internet it tries again for ten minutes at the beginning and for about half an hour while it fetches pictures and models. After that, or after a restart, a double click on **Update and Play** goes on. It needs 30 GB of free disk. What was imported before stays; only what has changed is made again. If the first update fails, the old game is not started, because that is the one that did not work.

**The shorter way is the app** ([packaging.md](packaging.md)), because it needs no Unreal, no import and no waiting. But it has to come from the other Mac: by AirDrop or a stick when both are in one place, otherwise over the private network. It needs Open Anyway as well.

**Only what Grapevine needs** (`BC_PART=town`, the list FIRST in `build_all.py`): about 310 of 1,781 pieces, furniture and things for rails, 65 of 203 files of cars (no wrecks, no far versions), 47 of 214 people, 1,320 of 3,239 recordings, one of three towns. What an older import has left stays and is used, and everybody it has made gets the body for falling. `second_mac.sh` without `FOR=grapevine`, or with `PART=all`, makes the rest; it never comes by itself.

**Where the time goes** on an M5 Max that has the import of `main`. **Bold is measured on the other Mac with 5.8.2, the rest is an estimate:**
| | Minutes |
|---|---|
| New files, 1.8 GB (100 megabits a second) | 3 |
| Compiling the editor | **3 to 5** |
| Looking at what has changed | 1 to 2 |
| Materials, sky | **2** |
| About 85 new trees, things and one car (**1.35 s** each) | 2 to 3 |
| The ten players, new | **10** |
| New movements, bodies for falling | 2 to 3 |
| Cars | **5** |
| Weapons, posters, missions, menus | 3 to 5 |
| 1,320 recordings, new sounds | 3 to 6 |
| Crowds | **1 to 5** |
| The town | **4 to 5** |
| **Until the game opens** | **40 to 55** |
| Its first start (shaders) | not measured, perhaps 5 to 10 |

If the people were never finished: 37 more for 10 minutes. If the models were not either: up to 15 minutes for them.
**Two editors at once** would save little and is not done: they share the lists of what is finished, and one import alone has needed 80 GB before it was cut into parts.
**A finished import from the other Mac** (`Content/Generated`) opens in 5.9, but the program still has to be compiled and the shaders made, so the app is worth more: **12 GB** for Grapevine, a few minutes by AirDrop or a drive, then **2 1/2 minutes** in which macOS checks it once. Over the internet at 20 megabits a second it takes 80 minutes.

### Without typing: `Update and Play.command`
Double-click it in the top folder: it fetches the version released for playing (the branch `play`, not `main`), builds what is new and starts Grapevine when all of it is there. `Play Grapevine.command` plays without looking for anything new. A plain `git pull` refuses when files here differ; this does not: it copies such files to `unreal/BonnieClyde/Saved/Put aside/<time>`, keeps the version before as `refs/before-update/<time>`, and leaves alone what Git does not know and all of `Content/Generated`. It does not make the whole map or the apps; `second_mac.sh` does.
A Mac whose copy is older than this file gets it once by pasting: `cd ~/bonnie-and-clyde-game && git fetch --depth 1 origin play && git checkout FETCH_HEAD -- "Update and Play.command"`.
When a version does not compile on this Mac all the same (5.8 and 5.9 differ), everything goes back to the version that ran before, which is started at once; the errors are on the clipboard for Claude. That version is not tried again, only the next one. What went before is kept as `refs/play/before` and in `Saved/Before update`.

**The game from before.** If it was complete, the update keeps a copy in `Saved/Old game` (copy-on-write, it takes room only for what the new version changes). It is started when the new version does not compile, cannot be made completely or crashes within five minutes. While something is being built, no game runs. If the game on this Mac was only half there, no copy is kept.

**What the window can say, and what one does then:**
| It says | To do |
|---|---|
| still building from last time; Unreal still imports | nothing, it waits. A window that was closed stopped nothing |
| still making the large map and the app | wait, or press Return; the update goes on with it afterwards |
| the game or Unreal is open | close it, or press Return when there is no such window |
| Unreal has not written anything for ten minutes | press Return; it is not closed without that |
| could not reach GitHub; art did not arrive | check the internet, double-click again. It has tried again by itself before it says this |
| only .. GB left | make room |
| this Mac still needs: .. | a click in Xcode or in the Epic Games Launcher, described there |
| does not compile; not complete | Command + V in the chat with Claude |
| no version has been released yet | the lead has to make the branch `play` |

**From the state of the first owner's Mac** (5.9, import of `main` begun or ended, some files newer): an estimate, not measured on a Mac. New art 2 to 10 minutes, compiling 5 to 20, everything of the import 25 to 45, together **about 1 to 1 1/2 hours** for everything; only the town is faster, see above. If the step for people never ended there, up to 55 minutes more. A break does no harm: closing the window stops nothing, a closed lid only pauses, and after a restart of the Mac a second double click goes on; a half-finished compile keeps its files, an import loses at most the last group. Models that are imported and people that are dressed stay.
`Update and Play.command` is not on a Mac that was set up from `main`. **`tools/first-update/Get the game.zip`** brings it: send it, the owner opens it and double-clicks `Get the game.command` once. It finds the game's folder in the home folder, or with Spotlight elsewhere, fetches that one file from `play`, never from `main`, and starts it. So the branch `play` has to be there **before** the zip is opened. Sent bare, without the zip, the file would lose the right to be started. After a change of `Get the game.command` make the zip anew, with that right kept.
macOS stops a file from the internet once. From Apple's help and guides for macOS 15 to 27, which speak of apps; **not tried with a file like this one on macOS 27:**
1. Double-click. A window says that Apple could not verify the file. Click **Done**, not Move to Trash.
2. Apple menu, **System Settings**, **Privacy & Security**, scroll down to Security. Beside the name of the file click **Open Anyway** (it stays there for about an hour).
3. **Open Anyway** once more, and the password of the Mac or the finger.

### What half a copy looks like
Read in the code that was played on 31 December, step by step, when it has not run:
| Step | In the game |
|---|---|
| materials, import_art | no material parameters, plain or missing things |
| characters | the engine's own grey figure instead of the ten |
| vehicles | no smoke, fire, skid marks or bullet holes on cars |
| combat | guns without models; **no blood, smoke, holes** |
| interaction | cubes instead of things to pick up |
| ai | **townspeople are plain cylinders** without clothes or movement; they can be hit, but do not fall like bodies. Cars of the traffic are boxes |
| life, brands, missions | no posters, signs and mission things, plain shapes instead |
| audio | **silence** |
| ui | nothing: the pictures are then read from `Content/Data/UI` |
| stage, sandbox, world | nothing in Grapevine |

| What the first player met | From the missing half? |
|---|---|
| shots without effect | partly: no blood, sound or falling body. The damage itself does not need the assets |
| laggy | partly: import, compiling and shaders beside the game, perhaps two games |
| no HUD, no ammunition, no keys | **no.** It is drawn without any asset |
| people step aside, one passes through the car | **no.** Figures far away have no collision in any case, and somebody who is down or riding is not solid for cars |
| stuck in the cell, talk without end | **no.** Both are code only |

### For the lead: moving `play`
`play` is what people get. It points to a commit of `main` that has been **compiled on a Mac**, and from the day `Scripts/check_next.sh` works also one that has passed it. Best on both engines, 5.8 and 5.9, as long as both are in use.
1. On the build computer, with exactly that commit checked out and nothing changed: `git status --short` prints nothing outside of `Content/Generated`.
2. `unreal/BonnieClyde/Scripts/build_mac.sh editor` ends with `BUILT`. If scripts or art changed: `FOR=grapevine unreal/BonnieClyde/Scripts/second_mac.sh`.
3. Later also `unreal/BonnieClyde/Scripts/check_next.sh`: exit code 0.
4. `git push origin HEAD:refs/heads/play`. The first time this makes the branch.
5. Back to an earlier version when something is wrong: `git push --force-with-lease origin <commit>:refs/heads/play`. The Macs follow back as well. Saved games of the newer version may then not open.

Never commit on `play` itself. Until the branch exists, `Update and Play.command` says that nothing has been released, and starts a version that was released before, if there is one.

### Which art belongs to which code
`docs/unreal/art.json` names one commit for each branch `art-*`. `second_mac.sh` fetches exactly these, so nobody has new code with old art or the other way round. Whoever pushes art that the code needs: `tools/art-list.sh take cast people`, in the same commit as the code. `tools/art-list.sh` alone says what is newer on GitHub. If something does not arrive, `second_mac.sh` stops before it compiles, and `Update and Play.command` starts the version that ran before. Whoever makes art on this computer: `SKIP_ART=1`.
**Rows over rows:** a branch named in `"over"` lies over the older ones, in that order, the last one wins. Its files replace those of the same name; the rows of its `catalog_<name>.json` replace the rows of the same name in whichever catalog they stand (`Scripts/art_rows.py`), and a file in pieces replaces all old pieces. When something below is fetched anew, what lies over it is laid again. To add one: `tools/art-list.sh over next-horses`. So a new car, horse or person needs only its own files, not the whole old branch.

### The day `next` becomes `main`
Rehearsed on 31 December, 07:55 UTC, with `c39c569e` (main) and `bc6c246c` (next) in a copy: four conflicts, nothing lost, nothing to export anew.
1. `tools/all-checks.sh` on `next`: 0 failed. Art that follows: `tools/art-list.sh take <names>`.
2. In the folder of `next`: `git merge origin/main`. Then `git checkout --ours -- "Play Grapevine.command" assets-src/audio/recordings/elevenlabs.json unreal/BonnieClyde/Source/BCLaw/Public/BCLawTypes.h`: `next` contains all that `main` has there, the waves of the police and the 1,471 recordings too. In `docs/unreal/NIGHT.md` both sides stay. Before the merge look with `git diff --name-only $(git merge-base next origin/main) origin/main` whether `main` has changed anything else since.
3. `node tools/export-data.mjs`, `tools/all-checks.sh` once more, commit. A Mac compiles **this** commit.
4. `git push origin next:main`, then `play` as above.

**What each Mac needs then.** Estimates for an M5 Max, measured nowhere:
| | Unreal 5.9, everything built from `main` | Unreal 5.8, the same |
|---|---|---|
| fetch the new art, without the ten and the people | 2 to 10, by the line | the same |
| compile the editor | 5 to 20 | 5 to 20 |
| until Grapevine can be played | 15 to 25 | 15 to 25 |
| the rest of the import, also before one can play | 10 to 20 | the same |
| in addition when `art-cast` is new | 2 to 5, before one can play | the same |
| in addition when `art-people` is new (204 people) | 25 to 55, a quarter of it before one can play | the same |
| in addition when the logs of the old import are gone | up to 40: everybody is dressed again | more likely here, if the assets were made in several rounds |

Each keeps its own assets. The two cannot join each other's game before both have the same Unreal, or the same app.

### A night on the build computer
`unreal/BonnieClyde/Scripts/night.sh`, started from the ordinary checkout when `by_time.sh` has ended and Unreal is closed. It works in a folder of its own beside it, `bonnie-night`, and changes nothing here: it only reads. The parts, each with a time limit and one line: `get` (the branch `next-compile-1`; `BRANCH=` for another), `compile`, `game`, `assets` (borrowed from this checkout by copy-on-write, no space, no time), `import` (what is new), `check` (`check_next.sh`), `look` (twelve views in Grapevine), `measure` (`measure_new.sh`). When it does not compile, it stops there with every error once.
Started again it goes on where it stopped; `night.sh look measure` does single parts again. It needs the screen for the last five parts. `friends` is `Scripts/measure_friends.sh`: Dallas at noon and at dusk, and what a friend costs the host, 24 minutes at most. The last one, `tour`, is `Scripts/tour.sh`: fifteen places of the whole map at noon and at sunset and the main roads once at 80 km/h, at most 25 minutes, only when the ordinary checkout has built the whole map. It also runs alone, on `main` too: that needs only `Scripts/tour.sh` and `Source/BCCore/Private/BCPerfTour.cpp` from `next`, and a new compile of the editor program. Result: `bonnie-night/send_back`, texts and at most 40 pictures of 300 KB, to be committed as `docs/unreal/shots/night_<date>/`; look at the pictures first, the repository is public. What was in the way lies in `bonnie-night/aside`. The whole folder may be thrown away by hand at any time.

### New people: import once, hand over
The 25 to 55 minutes for new people are worth handing over **only from Mac to Mac**, and only after they have been measured once with the new import (the line `import` of `night.sh`, and "characters" in `Saved/BCImport/result.txt`): the finished people are several gigabytes (an estimate), too much for GitHub.
- **What:** the three together, never single persons, because all hang on one skeleton: `Content/Generated/Characters`, `Content/Generated/AI`, `Saved/bc_characters.json`. The last one says what is done, by the content of the files, so the other Mac imports nobody again.
- **Which way:** from Unreal **5.8 to 5.9**. Assets saved by 5.9 do not open in 5.8. Both need the same commit of the code and the art of its `art.json`.
- **How:** Unreal closed on both. Giver, in `unreal/BonnieClyde`: `tar -cf ~/Desktop/people.tar Content/Generated/Characters Content/Generated/AI Saved/bc_characters.json`. By AirDrop or a stick, see [packaging.md](packaging.md). Receiver: rename the three old ones, unpack in the same folder with `tar -xf ~/Downloads/people.tar`, then `Update and Play.command`.
- **What stays:** every Mac compiles pictures and shaders for itself at the first start. Nothing more of the work can be done on a computer without Unreal: preparing the files takes a tenth of a second a person, the lighter versions are made beforehand already. Not tried yet.

### Two brothers, one version
Both need the same build. The first page of the game shows it at the bottom, "Version of 31 December, 8:05 (8E4EA3)": time (Greenwich) and first letters of the commit that was compiled. The same text on both Macs means the same version. If not, joining is refused with a sentence: "Your friend has a newer version of the game. Both of you: close the game and double-click Update and Play." The text comes from `Content/Data/build.txt`, which `build_mac.sh` writes and Git ignores.

**Unreal 5.8 and 5.9 of the same commit do not play together, and rightly.** Our game refuses first, with the reason. Without that the engine itself would: its network version is made from the engine version, the name and the version of the project (Epic's reference, `FNetworkVersion`), and what both send need not have the same layout. So either both install the same Unreal, or both play the same **app**, which brings its engine along: then it does not matter what is installed. With 5.8 and 5.9 side by side the scripts take 5.8; `UE_ROOT="/Users/Shared/Epic Games/UE_5.9"` before the command takes the other. Assets once saved by 5.9 do not open in 5.8.

The app is made by one Mac (`Scripts/package_mac.sh`) and goes to the other as a folder: [packaging.md](packaging.md).

### After a `git pull`
`second_mac.sh` again. A step whose scripts, data and art are the same is left out (`Content/Python/build_inputs.py`, `Saved/BCImport/steps.json`). Files are known by what is in them, not by their date, so neither a checkout nor new art in a branch brings back what has not changed. A Mac that built everything with the older scripts keeps it too: the editor's log and git's own log say what was built from what. Everything once more: `ASSETS=again unreal/BonnieClyde/Scripts/second_mac.sh`.

**From `main` of 31 December to `next`**, on a Mac that has everything (minutes are estimates for an M5 Max):
| Again | Why | Minutes |
|---|---|---|
| code | changed | 5 to 20 |
| all master materials | new shaders; more is compiled at the first start of the game | 2 to 5 |
| models | none again; once a look through all for changed pictures | 1 to 3 |
| people | nobody is imported or dressed again; new movements only | 1 to 2 |
| cars' materials, crowds, things of the missions, menus | changed | 3 to 5 |
| sounds, voices | the voices are new (about 1,700 files) | 3 to 8 |
| Grapevine, West Dallas, Stringtown | changed, one new | 5 to 10 |
| signs, test map | changed | 1 to 2 |

Together about 20 to 35 minutes and the compiling. Sky, weapons, posters stay as they are. The whole map (`world.sh`) is a matter of its own and is raised again, because the scripts of the houses have changed.

The script installs nothing, needs no account and uploads nothing. Results that help: the last lines of the terminal, `Saved/BCImport/result.txt`, and the first errors in `Saved/Logs`.
Two Macs share the work like this: one plays and tests, the other builds the whole map. Say in `docs/CONTRIBUTOR2.md` who does what.
