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
2. `Saved/BCImport/grapevine_ready` appears. `Play Grapevine.command` waits for it and starts the game; the rest is imported meanwhile.
3. Everything else.

**Estimate, not measured: about 30 minutes until Grapevine can be played**, after the art has been fetched and the code compiled. The terminal says once a minute how far it is: "Before you can play, step 4 of 13. People: 21 of 45, about 6 minutes left".

Assets are written without a picture for the content browser (`UBCEditorLibrary::SaveQuietly`; that picture took about 0.3 s for every small material), about fifty at a time, and a person's mesh is changed and saved once instead of up to three times. A crash costs at most the last group.

### Without typing: `Update and Play.command`
Double-click it in the top folder: it fetches the newest `main`, builds what is new and starts Grapevine. `Play Grapevine.command` only plays. A plain `git pull` refuses when files here differ; this does not: it copies such files to `unreal/BonnieClyde/Saved/Put aside/<time>`, keeps the version before as `refs/before-update/<time>`, and leaves alone what Git does not know and all of `Content/Generated`. It does not make the whole map or the apps; `second_mac.sh` does.
A Mac whose copy is older than this file gets it once by pasting: `cd ~/bonnie-and-clyde-game && git fetch --depth 1 origin main && git checkout FETCH_HEAD -- "Update and Play.command"`.
When the newest version does not compile, the errors are on the clipboard for Claude, and the game cannot be started until that is mended.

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
