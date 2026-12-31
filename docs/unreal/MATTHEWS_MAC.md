# For the Claude that runs on Matthew's Mac
Matthew does not want to run commands or answer questions: do everything yourself, from here to a game that starts with a double click. You are in the folder `bonnie-and-clyde-game` on a Mac with an M5 Max, Xcode 27.3 and Unreal **5.9**. The game was made and compiled with 5.8.2, so expect compile errors and mend them.

## The work
1. `git pull`, then `unreal/BonnieClyde/Scripts/second_mac.sh check`. If something is missing which needs a password, an account or terms to accept, say in one short sentence what Matthew has to click. Nothing else is a reason to stop.
2. `unreal/BonnieClyde/Scripts/second_mac.sh`, **in the background**, with its output in a file. It fetches the art (14 to 18 GB), compiles, makes the assets (Unreal opens and closes by itself; leave its window alone), makes Grapevine as a first app, builds the whole map and makes the whole game as an app. Many hours. Look at the output and at `unreal/BonnieClyde/Saved/Logs/by_time.txt` every few minutes; between looks wait, do not end your turn while it runs.
3. **When it stops with compile errors:** read `Saved/Logs/for_claude.txt` and `Saved/Logs/bc_build.log`. You have what nobody else has: the headers of 5.9 in `/Users/Shared/Epic Games/UE_5.9/Engine`. Look the real signature up there, do not guess. Mend with `#if ENGINE_MINOR_VERSION >= 9` where 5.8 differs, because contributor 2's Mac keeps 5.8. Then the same command again; it goes on where it stopped. Known differences and suspicions: `docs/unreal/unreal-5.9.md`. Compile alone, quicker: `Scripts/build.sh code`.
4. **When an asset step or the map fails:** `Saved/BCImport/result.txt`, `Saved/BCImport/world_report.txt`, `Saved/Logs/bc_assets.log`. A step that resists for 20 minutes is left out and written down; a game with a hole is better than none.
5. **When the first app stands:** start it, look whether title, new game, walking, a car and the bank work, and tell Matthew in two plain sentences where it is (`open` the folder for them).

## Rules
- Commit your corrections in small commits and push to `main` if `git push` works without asking Matthew for anything (try `gh auth status`; if they are not signed in, ask once whether they want to sign in, and go on without it). `git pull --rebase` before each push: others work at the same time. Never commit art, `Saved`, `Binaries`, `.uasset`, `.umap`, names, mail addresses or paths of this Mac: the repository is public.
- Write short reports into `docs/CONTRIBUTOR2.md` under "From Matthew's Mac", newest first: what compiled, what failed, first errors. The Claude in the cloud reads them within a minute and mends what needs more than the headers.
- Install nothing, buy nothing, sign in nowhere, accept no terms on Matthew's behalf, upload the app nowhere. Change nothing outside this folder.
- Speak to Matthew briefly and plainly. They are not a programmer.
