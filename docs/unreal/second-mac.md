# A second Mac that builds the game
For a Mac with an Apple chip, for example an M5 Max. Not tried on a Mac yet.
1. From the App Store: **Xcode**. Open it once and let it finish.
2. From the Epic Games Launcher: **Unreal Engine 5.8** (Library, plus sign). iOS, Android and Windows parts can be left out.
3. **120 GB free.** The art alone is about 11 GB, the finished assets are larger.
4. In a terminal:
```
git clone https://github.com/MatthewJBarnett/bonnie-and-clyde-game
cd bonnie-and-clyde-game
unreal/BonnieClyde/Scripts/second_mac.sh check
unreal/BonnieClyde/Scripts/second_mac.sh
```
`check` says in a few lines what is missing. The second command fetches the art, compiles, makes the assets and ends with Grapevine as an app; the first time takes hours. `second_mac.sh world` adds the whole map. The same command goes on where it stopped.

The script installs nothing, needs no account and uploads nothing. Results that help: the last lines of the terminal, `Saved/BCImport/result.txt`, and the first errors in `Saved/Logs`.
Two Macs share the work like this: one plays and tests, the other builds the whole map. Say in `docs/CONTRIBUTOR2.md` who does what.
