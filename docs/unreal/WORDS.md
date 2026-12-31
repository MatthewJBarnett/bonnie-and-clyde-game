# How many words a player of Grapevine meets

> **Above every limit of words.** The owner, 31 December 2026: "Make sure the sentences are not being made shorter by simply making them choppier and less natural writing. They should be clear sentences. Just not very wordy."
> Save words by leaving out whole lines that nobody would miss, never by clipping the ones that stay. People speak in whole sentences that follow from each other: a question gets its answer, and nobody speaks of something that has not been mentioned. After a line has gone, read the whole talk aloud in the order in which the player hears it. Only the goals on the screen are short ("Go to the bank").

Matthew: "I am also worried about parts of the game that are way too wordy." Counted by `python3 tools/words.py`; `tools/all-checks.sh words` says no when a place goes over its limit. Raise a limit only together with whoever holds the HUD. Read from data and code on 31 December 2026, not compiled, not played.

**First ten minutes, about: 1,622 words when the clearing began, 1,032, 907, 511, 567, and 497 now** (third state, with the new intro). The last 56 came back, because talks had begun to jump. Rough: somebody alone takes the bank job at once and goes in with guns, the safe too. The limit is 600. Of the step from 907 to 543, 122 words went because the job has become shorter and the count now follows its short form, 73 because lines were left out, 137 because small talk is now held to one line in thirty seconds.

| Largest first | Words | Next |
|---|---|---|
| Talks of the bank job | 162 | heard as one conversation; leave it |
| Small talk of the street, 20 lines at most | 138 | the most there can be; often fewer |
| First scene | 75 | the new one has about 13 |
| Hints, eight | 67 | |
| Goals, buttons, questions, answers | 28 | |
| Six talks with townspeople (assumed) | 52 | only if one asks |
| Two loading pictures | 23 | |
| Six messages (assumed) | 22 | |

| Where | Before: texts / longest / average | Now | Most words in one text |
|---|---|---|---|
| First scene, spoken | 5 / 21 / 18.4 | 4 / 21 / 18.8 | 25 |
| Talks of the bank job, spoken | 109 / 28 / 10.8 | 90 / 28 / 9.9 | 28 |
| Talks of the other jobs, spoken | 145 / 39 / 16.5 | 139 / 39 / 16.5 | 40 |
| Townspeople with a name, spoken | 256 / 31 / 15.9 | 30 / 10 / 8.7 | 10 |
| Said by chance in the street | 1807 / 18 / 8.5 | 1282 / 10 / 6.9 | 10 |
| Goals | 89 / 23 / 10.2 | 89 / 6 / 3.8 | 6 |
| Second sentences of goals | 45 / 28 / 17.2 | 0 / 0 / 0.0 | 0 |
| Buttons of jobs | 15 / 9 / 4.4 | 15 / 3 / 1.6 | 3 |
| Questions of jobs | 18 / 28 / 15.8 | 18 / 7 / 4.7 | 8 |
| Answers | 48 / 21 / 9.6 | 48 / 4 / 3.3 | 4 |
| Reasons for failing | 2 / 10 / 9.0 | 2 / 5 / 4.5 | 6 |
| Hints | 36 / 41 / 25.6 | 36 / 10 / 8.8 | 10 |
| Messages | 37 / 19 / 8.9 | 10 / 5 / 3.7 | 5 |
| Newspaper, if one opens it | 25 / 51 / 38.2 | 25 / 36 / 25.6 | 40 |
| Description of a job | 4 / 36 / 31.8 | 4 / 7 / 6.0 | 8 |
| Things in the shops, description | 651 / 25 / 11.3 | 651 / 25 / 11.3 | 25 |
| Loading | 3 / 34 / 26.0 | 3 / 12 / 11.3 | 15 |
| First pages, all lines | 74 / 35 / 7.7 | 60 / 28 / 6.0 | 40 |
| Esc, jobs, shop, friends, all lines | 180 / 71 / 6.1 | 173 / 71 / 5.4 | 75 |
| Settings, names and help | 167 / 39 / 5.7 | 167 / 39 / 5.7 | 40 |

"Before" is the state c0f423ead.

## What was cut
- **Townspeople**: the game leaves out what is longer than ten words, in the street (`BCBarks`), when asked (`BCMindTalk`) and for people with a name (`BCLifeTalk`): one sentence, then "I have to get back to work. Goodbye." Whoever has no short sentence says "Hello." The long lines stay in the data for the big game.
- **Newspaper**: only if one opens it, a headline and two sentences.
- **Cards of the jobs**: one line of at most eight words (`blurb` in `_steps.js`).
- **Loading pictures**: a caption and at most eight words.
- **Dallas jobs**: 10 spoken lines out that nobody misses; ten more came back, because an answer or a clue hung on them. Nothing recorded anew.

## Nothing has to be read to get on
Goal, mark and button are enough at each step, by the texts. A question of a job must be answered; it has at most seven words and answers of at most four.

## Still too much
| Where | What | Who |
|---|---|---|
| Talks of the three Dallas jobs | up to 39 words in one line, talks up to 39 s; recorded lines that hold the plot cannot be cut. New, shorter recordings, or leave the three jobs out | owners; `side_showbiz.js` is contributor 2's |
| Talks of the bank job | 13 lines over 15 words, `VOICES.md`, "Later, shorter" | owners: new recordings |
| Pages: first page, Esc, jobs, shop, settings | texts of up to 71 words in the code; the limits here only stop more. Words to build: `ui.md`, "Words of the pages" | ad8c4d5e67325b8dd |
| Shop | 651 descriptions, 11 words each: show name and price only | ad8c4d5e67325b8dd |
| Letters, journal | not counted separately: letters belong to the favors, which are off; the journal is not in the table of the pages | |
