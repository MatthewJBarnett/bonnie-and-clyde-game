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

The script installs nothing, needs no account and uploads nothing. Results that help: the last lines of the terminal, `Saved/BCImport/result.txt`, and the first errors in `Saved/Logs`.
Two Macs share the work like this: one plays and tests, the other builds the whole map. Say in `docs/CONTRIBUTOR2.md` who does what.
