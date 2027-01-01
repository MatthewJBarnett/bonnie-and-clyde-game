# Who is heard after what happens

The principle behind M8, M9 and M15 of `PLAYTEST.md`: what happens is heard, as loud as it is important, from where it happens, and every change of the sound ends again.

## One budget

`UBCPerceptionSubsystem::MayAsk` and `AskVoice` (server) are the only place that decides whether somebody of the street may speak. Each rank has places of its own near a player; the ranks do not wait for each other.

| Rank (`EBCVoiceRank`) | Who | At once | Within | Loudness |
|---|---|---|---|---|
| Talk | small talk, a hello, remarks of the partner | 1, then 28 s without small talk for this player, about 20 lines in ten minutes at most; two who chat with each other may say up to 4 lines, and the pause after them is as many times as long | 25 m | 0.9 |
| Call | pushed, a horn, something to look at, being followed | 2 | 35 m | 0.95 |
| Fear | people run, lie down, scream; a car comes at them | 5 | 50 m | 1.25, carries to 130 m |
| Direct | orders of the police, guards, warnings, pleas | 3 | 50 m | 1.05, carries to 130 m |
| Answer | whoever was asked with E | always | always | 1, never farther than 4 m from the ears |

- Never two in the same moment: 0.15 to 0.4 s lie between two beginnings. Orders and answers do not wait.
- No line twice within a minute within 60 m. Whoever finds none left in a fright screams without words.
- Several people share one recorded voice, so each is up to 5 percent higher or lower, always the same for the same person. People with a name keep their voice.
- While a job is told, or somebody answers this player, all others go down to 40 percent and come back within half a second (`UBCAudioSubsystem::GetRankVolume`). Nobody is forbidden to speak because of it.
- Written on the screen: answers, what is said to the player's face, orders. Never a cry.
- Two things are not the budget: whoever has just seen somebody die does not chat for 20 s, and in a cutscene the street is not in the picture and not heard.

## Every event

| Event | Who reacts | First voice | Heard | What the bodies do | How it ends |
|---|---|---|---|---|---|
| A gun is drawn | whoever sees it, 11 m | 0.1 s | Direct, up to 3: "Look out! That person has a gun!" | step back, run, clerks raise their hands | 12 to 20 s |
| A shot | everybody in earshot | 0.1 to 0.4 s | Fear, up to 5, a third of them without words; again at later shots | run, lie down, those far away look | 10 to 20 s after the last shot |
| Somebody is hit | the one who is hit | at once | a groan | staggers or falls | with the fall |
| Somebody dies or lies there | who sees it, 14 m | 0.4 s | Fear, up to 5 | run | 12 s, no small talk for 20 s |
| A car comes at them | the one in its way | at once | Fear: "You nearly ran me over!" | jump, dive, or stand rooted | 5 s |
| A car hits something | 12 m, and a quarter of those farther away | 0.4 s | Call, up to 2 | look | 3 s |
| A robbery | whoever is in the room | at once | Direct: pleas; Fear outside | hands up, run | with the robbery |
| A fire | 25 m | 0.4 s | Fear | run, look from far away | 12 to 20 s |
| A chase with a siren | 12 m, and a quarter up to 40 m, when it begins | 0.4 s | Call | look | 3 s |
| An arrest | 22 m | 0.4 s | Call | look | 3 s |
| A fight with fists | 18 m | 0.4 s | Call | look | 3 s, at most every 5 s |
| Pushed | the one who is pushed | 0.4 s | Call | a step aside | at once, not again for 20 to 40 s |
| A car is taken | the driver, and 20 m around | at once | Direct: "Hey! That's my car!"; Fear | falls, gets up; others run | 12 s |
| Followed for 9 s | the one who is followed | then | Call | stops and looks round | 3 s, not again for a minute |
| A hello | who stands within 8 m | sometimes | Talk | nods, talks with the hands | 4 to 7 minutes for this person |
| Nothing happens | the town | every 9 to 20 s | murmuring by the number of people; a laugh or a call from where somebody really walks | their day | goes down at the first shot |

## The check

`Scripts/check_next.sh heard` puts ten people around the player, lets seven of these events happen and counts the voices that are really played (`GetHeard`), of how many people, how soon, whether a line came twice and whether two began together. Every voice is in `Saved/CheckNext/heard.txt`. Not in it: cars coming at people (`runover`), sirens, arrests, fists, being followed.

## Nobody murmurs

- A line without a recording makes no sound and moves no mouth. In the street another recorded line that fits is taken; if there is none, nothing is said.
- A line of a scene, a talk or a job must have a recording. `node tools/voice-check.mjs --must` (also `tools/all-checks.sh heard`) fails when one is missing, and when the people of one kind have nothing at all to say at a moment that needs a voice. It also names what the ten still need.
- In scenes and talks every voice is equally loud: it comes from the direction of the speaker and never from farther than four metres, whatever stands between, wherever the camera is (`PlaceStory`).
