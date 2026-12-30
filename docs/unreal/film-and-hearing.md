# Film and hearing
Written, not compiled. Checked with `tools/unreal-lint.py` and typed against stand-in engine headers. Nobody has played it. The dose and subtitle rules were run outside the engine as a small model.

# A. Film
> *She took eight pictures at the quarry, and nobody will know before tomorrow at five whether she had the lens cap on. The boy at Main Street Drugs will know at three.*

- **Taking**: a camera and a roll (`camera_film`). The first press makes `film_exposed_<roll>`, a thing in the pocket with room for eight. The finder does not tell how a picture came out. Plates of missions are as before.
- **Moving**: the economy moves it like any item: hand over, stash, search, lose. "Use" in the pocket opens what can be done with it.
- **What is on it** is worked out by the server at the shutter: who was in view, whose face can be made out, who had a gun, the nearest car and its plate if readable, place and time.

| Developed by | Ready | Costs | Who sees it |
|---|---|---|---|
| Any drugstore | in by ten, out by five | 45c, more prints 4c | the clerk |
| The Dispatch, Opal Reeves | 3 hours | $1.50 | people whose trade it is to look |
| Doc Finch, Platte | 4 hours | 75c; free and unseen from opinion 15 | he |
| Dr. Voss, X-ray room | 3 hours | nothing, from opinion 30 | nobody |
| General stores in Gibsland and Boise City | 60 hours, by post | 40c | whoever opens it on the way |
| Yourself | a minute | outfit $1.65, chemicals 25c a roll | nobody |

- **Yourself**: a room without a window, a cellar, or any room at night. Change the lamp (white light ruins it), developer (rock the tray, watch it come up: too short is thin, too long is fog), vinegar, hypo until the bubbles stop. How strong the developer is differs each time. No clock.
- **The clerk** looks two hours before it is ready. He knows whom his town knows; armed strangers interest him less. Traits, opinion and a working telephone decide: he keeps quiet, **telephones** (a deputy fetches the envelope an hour later; whoever asks for it hears a nervous line and has moments; ask again or show a gun), **keeps one** ("Seven came out": ask him where the other is, or the paper has it twelve hours later), or **talks**.
- **Prints**: look, pin up in a hideout, show to somebody who is on it (a present, or blackmail if the company or the house is bad; the brave ring the sheriff), sell or post to the paper with names on the back (fame, and every face known), post home, burn, put down.
- **The law**: film from pockets, from the stash (not under a false floor) and off the walls goes in a sack to the station. A print is read after 1.5 hours, a roll after 12. **Steal the sack before that and they know nothing.** Then `IBCWordInterface::Learn` files a photograph at that office, names only where the office knows the face, and it travels by mail. The story is printed when the picture has reached that paper.
- **Lost**: lying about in a town for 14 hours, it may be handed in.
- **Others take pictures too**: at three daylight robberies in ten a passer-by with sight of a bare face takes one, and says so. Two dollars, or by force, or the paper has it after 20 hours.
- **Joplin**: the pictures of `st_15_the_cigar` go on a real roll. With the flag `st_joplin` it lies with the Joplin police. The mission prints its own paper; nothing in the missions changed.

**Pictures.** At the shutter the photographer's machine keeps the frame that the game itself has drawn: its own light, exposure and post process, no interface, the angle of the finder, the photographer hidden.
- Behind the closed shutter, for five frames: depth of field of a 105 mm lens at f/8 (f/6.3 by flash) at the distance on the ring, and the powder itself with the exposure film would have had. Reading the screen costs one longer frame; nothing while framing.
- The middle of the screen, 3 by 2, reduced to at most **1920 x 1280** (a screen with 1080 lines gives 1620 x 1080), on film that hardly sees red. Compressed negative in `Saved/Film`, about half a megabyte, at most 400; the oldest go, other saved games first.
- **The print** (`BCDarkroom`) is made in the background whenever somebody looks: silver tones, grain, soft and darker corners, light running over, dust, hairs, a scratch, paper border; fog, light leak and streaks from bad developing. Always the same for the same picture.
- **Seen** as large as the screen when the envelope is opened, one after the other; from the pocket; as an enlargement of 24 x 17 cm on the hideout wall. **F** writes the print to `Saved/Photographs`.
- **Friends** see a small one, 192 x 128 in 16 greys: always 12,288 raw bytes, nothing to unpack. The server takes it once, only from whoever took the picture, only for a frame it knows itself, and gives it out only after developing. 10 KB/s while it travels. Pictures by passers-by exist as facts only.

# B. Hearing
Peak decibels one metre from the muzzle: revolver 155, .45 156, shotgun and Thompson 157, rifle 161, sawed-off and BAR 162, dynamite about 183. Minus distance, minus 22 behind a wall, plus up to 11 in a small room or tunnel, **plus 12 in the same closed car**, plus 4 before the muzzle. Below 148 nothing stays. No permanent damage, no gauge.

| | Deaf at first | Clear after |
|---|---|---|
| One revolver shot in the open | 0.16 | 3 s |
| The same in a room | 0.46 | 16 s |
| A rifle inside a car | 0.76 | 35 s |
| Dynamite at 6 m in a room, hands over the ears | 0 | at once |
| The worst there is | 1 | 55 s |

- **Protection**: hold **K** (hands, 20 dB, gun away), cotton from the drugstore (9 dB, but everything is a little dull; use it again to take it out), crouching with empty hands beside a blast (12 dB, also for gamepads). People who cower cover their heads.
- **For players**: world, radio and friends' voices sink and lose their high tones, the ears ring in waves. **Subtitles break in the same measure** ("...the ba... d..."), signs for sounds stay away. Scenes are always whole.
- **For everybody else**: cannot be talked to ("WHAT?"), does not obey a shout in a robbery, misses steps, horns and shots round the corner, is no ear witness, and waits before telephoning. Nobody can be told that you were civil. The shot that deafens somebody is still heard by them.
- **Settings**: "Ringing ears" 0 to 100 (Sound), "Deafness after shots" 0 to 100 (Ease; 0 gives clear sound and whole subtitles, people in the game still hear badly).

# How it is built
| Where | What |
|---|---|
| `BCFilmInterface.h`, `BCHearingInterface.h` (BCCore) | for other modules; the numbers in item names; `BCHearing::Broken` |
| `BCFilmComponent`, `BCFilmWorld.cpp`, `BCFilmPlayerComponent`, `BCDarkroom`, `BCFilmPrint`, `BCDevelopGame` (BCMinigames) | rolls, counters, law, papers; choice, shutter, sheet; the print; print on a wall; the trays |
| `BCHearingComponent` (BCCharacter) | bangs, ears, key |
| `src/content/film` (`node src/content/film/_check.mjs`) | labs, natures, lines, news |

- **Network**: server decides all. Guests get developed rolls (about 100 bytes a picture, once), open orders without what the clerk thinks, and one number per deafened player for each bang. Late joiners get the same.
- **Saved**: film (`IBCSaveable` "film", at most 24 rolls, estimated 2 to 12 KB). Ears are not: they are well within a minute. A passer-by with a camera goes home on loading, his picture does not.
- **Cost**: hearing traces only near a bang; film works every two seconds on short lists.
- **Known gaps**: a changed client could send a false small picture of its own exposure; whoever changes computers has only the small ones; a guest learns that somebody is deaf only by trying to talk.

# Check when compiling
- `UGameViewportClient::OnScreenshotCaptured` with `FScreenshotRequest::RequestScreenshot` (as in `BCLook`): full size of the window, without Slate? Nothing left bound, or photo mode writes no files.
- Depth of field and manual exposure from a `UPostProcessComponent` on the controller: does the camera's own setting win? By flash the exposure is `-log2(lux / 2.5)`: check at 2, 4 and 8 m. Are five frames enough for the light to settle?
- `ShutterView` 29.5 assumes that the field of view counts across the screen. The print must show what the bright frame showed.
- `FImageUtils::CompressImage`, `DecompressImage` away from the game thread; `UTexture2D::CreateTransient`; keyboard focus on the sheet and back to the page; `FCoreStyle::GetDefaultFontStyle`.
- `FJsonObjectConverter` with nested arrays, `FName` with numbers and `NotReplicated` fields; `UPROPERTY(NotReplicated)` with Iris.
- `FName(FName, int32)`, `NAME_EXTERNAL_TO_INTERNAL`. `bTickEvenWhenPaused` on a component.
- `K` must reach `IsInputKeyDown` while no page is open. Clips `cover_ears` and `ears_ring` do not exist yet; without them nothing is seen.

# Test path
`BC.Film` lists every roll, order and piece of evidence, `BC.Film hurry` makes all of it due now, `BC.Ears` tells how deaf you are, `BC.Ears 170` makes a bang.
1. Buy a camera and a roll at a drugstore. Pause page, photography: five pictures, one of a friend with a gun beside the car. **Seen:** no marks, "3 left on the roll". The pocket holds a roll of film.
2. Hand it in before ten, come at noon, come at five. **Seen:** two lines, then an envelope: negatives and prints. The prints open one after the other, as large as the screen: the real scene as framed, sharp where the ring was set, nobody's shoulder in it. F keeps a file. A friend who looks at one sees the small picture and the same caption.
3. Get known in Dallas, hand in another roll with your face on it, `BC.Film hurry` until the clerk has telephoned. Ask for it. **Seen:** the nervous line, a county car, and the pictures if you ask again at once.
4. The same until he has kept one. **Seen:** "Seven came out", then "Ask where the other picture is".
5. Outfit, chemicals and a roll at night in the hideout: once well, once with the white lamp, once much too long. **Seen:** good prints, soot, fog.
6. Pin a print to the wall, save, load, let a guest join. **Seen:** it hangs there for both, with the picture on it. Take it down.
7. Be arrested with a roll in the pocket. Steal the sack within twelve hours: `BC.Film` shows nothing learned. Again, without stealing it: the desk of that office has a photograph, the paper a story after the mail.
8. Fire a revolver outside, in a room, and beside a friend in a closed car. **Heard:** seconds, a quarter of a minute, much worse for both. A line said meanwhile has gaps. K before a stick of dynamite: nothing.
9. Fire beside a clerk's head, then shout and try to talk. **Seen:** no obedience, "WHAT?". After a minute he hears again. Walk up behind a deafened officer.
10. Two and six clients, `Net PktLag=100 PktLoss=2`: one deafened, one joins during it, both settings at 0, voice muffled for the deafened one only. Repeat 2 and 5 as a guest.
