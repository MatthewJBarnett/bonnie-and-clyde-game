# Voices for the main story
Asked for by Matthew on 31 December 2026, 00:10 UTC: record the main story first, with the ElevenLabs credits contributor 2 already has. **No money, no upgrade, no more credits.** Recorded by contributor 2's cloud agent, who made the radio voices.

**The list:** `assets-src/audio/recordings/story_lines.json`, made by `node assets-src/audio/story-lines.mjs`: 40 missions in the order of the story, 1475 different lines, 95169 characters. Each line has its file name, speaker, text and what is going on. The name comes from the exact text, so never change a word; a changed line needs a new recording. Run the script again to see what is `done`.

**Order.** Look at the credits first and write the number down. Then one mission after the other from `st_01_hot_chocolate`, each one whole, so that nobody murmurs in the middle of a scene. If the credits do not reach the end: missions 1 to 6, then `st_33` to `st_37`, then on from 7. One take a line; a second only when the first is wrong. **Stop when 10% of the credits that are there now are left**, unless contributor 2 has set another limit.

**The text is final (31 December, 01:10 UTC).** Run `story-lines.mjs` once before you begin. Recording waits only for contributor 2's word on the credits.

**Begin with `st_01_hot_chocolate`**, its first lines are the voice-over that opens the game. The speaker `Bonnie Parker` is `bonnie` telling, close to the microphone, dry, not performing; `Clyde Barrow`, `Henry` and `Cumie` in the same way are the persons of those names. Nobody in this story knows the future, so nobody may sound as if they did.

**Rules.** Original or library voices only; never clone or imitate a real person, and that includes the real Bonnie, Clyde and Hamer: nobody searches for how they sounded. Library voices whose terms allow commercial use. List voice and generation ids in `elevenlabs.json`. No microphone crackle and no music: the game adds room, distance, telephone and radio itself.

**Sound.** 48 kHz, 16 bit, mono, silence cut to about 0.05 s in front and 0.15 s behind, all at one loudness, about -20 LUFS, peaks below -2 dB. Shouting may be louder, whispering softer, by no more than 5 dB.

**How they speak.** Texas and the South around 1930, plain and quick, half a smile, never a stage accent, never a cartoon gangster. They talk to somebody close, not to an audience.
| Speaker | Lines | Voice |
|---|---|---|
| `bonnie` | 476 | 20 to 23, light, warm, dry wit, quick; writes poems and hears how words fall; under it a tiredness that grows with every chapter |
| `clyde` | 474 | 21 to 25, light baritone, soft-spoken, a little hoarse, charming when he wants something; anger makes him quieter, not louder |
| `buck` | 64 | about 30, broad, easy laugh, big brother |
| `blanche` | 62 | 22, high, careful, a preacher's daughter; frightened and brave at once |
| `emma` (Bonnie's mother) | 57 | 45, tired, loving, does not say all she knows |
| `raymond` | 47 | 20, nasal, boastful |
| `wd_jones` | 46 | 16 to 17, eager, voice not quite settled |
| `cumie` (Clyde's mother) | 31 | 58, small, firm, church and washboard |
| `hamer` | 27 | about 50, low, slow, few words, never raises his voice |
| `henry_methvin` | 26 | 21, Louisiana, mumbles, looks away |
| everybody else | under 20 each | one voice for each named person, kept through the whole story; age and trade from `src/content/residents`; twelve to fifteen voices in all are enough if two of the same voice never meet |

**Where they go.** Too heavy for `main` (about 700 MB when complete): push them to a branch of their own, `voices`, as `recordings/vo_*.wav`, after every few missions. The swarm renders them into the game's audio and imports them. Until then those lines are murmured.

## To record again
Changed on 31 December 2026 to keep to history (`docs/HISTORY.md`). Every file name here is new, and `story_lines.json` already has the story lines. The recordings below the table belong to lines that are no longer said.
| Mission | Who | File | Text |
|---|---|---|---|
| `st_03_two_toes_short` | clyde | `vo_79f2f879.wav` | There's a new Buick parked outside. It has eight cylinders. |
| `st_03_two_toes_short` | Motorcycle officer | `vo_0e58a3ce.wav` | IS THAT THE NEW BUICK? |
| `st_03_two_toes_short` | clyde | `vo_b1453039.wav` | The police don't have a car this fast. In a car like this, nobody could catch me. |
| `st_06_stringtown` | clyde | `vo_f976bfa9.wav` | The sheriff has his gun out, Raymond! Keep shooting! |
| `st_06_stringtown` | raymond | `vo_d6bcffe4.wav` | Then why did you shoot too? |
| `st_06_stringtown` | clyde | `vo_ac9c101d.wav` | Because I was afraid of the sheriff. I don't know which of us killed the deputy. He had a wife, and we shot him for nothing. |
| `st_06_stringtown` | clyde | `vo_1b05cc1a.wav` | Did you hear the radio? It's true, Bonnie. Raymond and I both shot, and a man is dead. You should stay with your mother. |
| `st_08_birthday` | bonnie | `vo_d457fbf3.wav` | Is this where you and Raymond shot him? |
| `st_09_cotton_rows` | Radio announcer | `vo_62fbcdf5.wav` | The police in Texas want him for murder and for bank robbery, and he will be brought back there for trial. |
| `st_12_red_lamp` | clyde | `vo_c1a80eda.wav` | Yes. In Stringtown Raymond and I both fired. This time it was only me. |
| `st_17_developed` | bonnie | `vo_57aac1ab.wav` | It was W.D.'s. It was a joke, for my friends. Now my mother thinks I'm like that. |
| `st_19_wellington` | mrs_pritch | `vo_4e932122.wav` | You've shot my daughter in the hand! |
| `st_19_wellington` | wd_jones | `vo_da5aa5ad.wav` | I was shooting at the tires of your truck, so that nobody could follow us! I didn't see her! |
| `st_19_wellington` | mrs_pritch | `vo_b42a1c2d.wav` | We took you in and bandaged that girl's leg, and now you've done this to us. |
| `st_19_wellington` | clyde | `vo_434d7010.wav` | You were good to us, ma'am. I'm sorry. |
| `st_23_dexfield_park` | Newspaper | `vo_c75e4bdf.wav` | His widow Blanche, who is blind in one eye, was sentenced to ten years in prison. |
| `st_27_shares` | henry_methvin | `vo_4d35e263.wav` | There are police cars on the lake road, Mr. Barrow! Somebody must have recognised us! |
| `st_27_shares` | raymond | `vo_8dfa7592.wav` | Let me in, Clyde! Please! Don't leave me here! |
| `st_27_shares` | raymond | `vo_a02234d7.wav` | Then I'll tell you something too. The man at the boathouse recognised us and ran to his telephone. Take the road to the east, because the police will come from the west. |
| `sm_law_dime` (side mission) | bonnie | `vo_1d5453ea.wav` | It was W.D.'s cigar. I only held it for the photograph, as a joke, and now everybody thinks I smoke them. |
| radio WDT, last news | Prentiss Vane | `vo_904239d8.wav` | Clyde Barrow and Bonnie Parker were shot dead by police at a quarter past nine this morning, on a road near Sailes, in Louisiana. He was twenty-four years old, and she was twenty-three. |

No longer used: `vo_9ee82ca5.wav`, `vo_1b2ad6dd.wav`, `vo_8357941c.wav`, `vo_2d1a0027.wav`, `vo_bf661541.wav`, `vo_ba499d82.wav`, `vo_ac24fa9f.wav`, `vo_b1f4ff91.wav`, `vo_9c895579.wav`, `vo_f7a97767.wav`, `vo_2dacaa13.wav`, `vo_5dace4b2.wav`, `vo_8d1162db.wav`, `vo_ec40155c.wav`, `vo_ea0defaa.wav`.
