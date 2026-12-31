# Working through the night, 30 December 2026
Matthew is asleep and asked the swarm to keep building. **Until noon Pacific time (20:00 UTC) every open question takes the recommended path**; nothing waits for him. Contributor 2's decisions still win.
Not covered by that: spending money, creating accounts, changing who can see the repository, or deleting other people's work. Such things are written below and wait.

## Order of work
1. Whatever the Unreal build computer reports: compile errors, then the first playable test (`first-playable.md`).
2. Six-player quality: second round of `network-review.md`.
3. `INTEGRATION.md`, until every finished part is connected.
4. When the art team's first pass ends: a review against the quality bar, weak pieces go back.
5. The Grapevine bank robbery from start to finish, for one to six players, as the first complete piece of the game.
6. Frame rate on the M5 Max, which both leads have: measured, then improved. A base M5 comes second.

## Decisions made without asking
| Time (UTC) | Decision | Why | How to undo |
|---|---|---|---|
| 09:20 | Four outside mission directors judge all missions and rebuild the shallow ones, at least the weakest third | Matthew asked for missions that are diverse, rich and interesting; the set has strong writing but too much talking and too few big playable moments | Older versions are in Git history |
| 09:25 | Missions never set the clock or the date. Dated missions open when their day arrives; players can sleep, lie low for a week, or lie low until there is news | Matthew: "A mission should not change the date". The story spans two years, so players need a way to let time pass by their own choice | The rule is in `docs/ARCHITECTURE.md`, extensions |
| 09:32 | Every window still breaks, but only near a player (about 80 m) or where a shot can be seen; farther away bullets meet one plain box per building | Saves most of the 411,000 physics bodies in Dallas without anybody noticing | `docs/unreal/performance.md`, fix 1 |
| 09:50 | The M5 Max is the main target, at Ultra (corrected by Matthew: he has the M5 Max, not the base M5) | Both leads play on it, so realism gets more room | Graphics menu |
| 09:32 | The base M5 starts at Medium-High settings tuned for it instead of High; the M5 Max gets its own higher limits | Dynamic resolution does not exist on Mac, so a wrong start would stutter | Graphics menu, `UBCGameUserSettings` |
| 09:40 | A second mission pass: story missions get opening dates, scenes that jump in time become waiting, too many identical police escapes and sieges are replaced | The four directors named these themselves as still weak | Git history of `src/content/missions` |
| 10:05 | "The Legend" becomes the core mechanic: crimes turn into stories that change how people and Hamer act. Design in `docs/LEGEND.md`, code in BCLife | Matthew likes the idea | Leave out the legend files in `Source/BCLife` |
| 10:10 | **Decided by Matthew:** information is the core and works as in the real world (nobody knows anything by magic). Ripples, true consequences, as long as many killings or robberies never make the game unplayable. The investigator's desk with the real file on you | His words, 30 December 2026 | Ask Matthew |
| 10:15 | **Decided by Matthew:** friends can shoot each other (on by default; a partner played by the computer still never hurts the crew by accident). Some people of the world are ambitious criminals, others autonomous honest citizens with goals of their own: `docs/MINDS.md`, module BCAI | His words, 30 December 2026 | `bFriendlyFire` in `BCCombatWorldComponent.h` |
| 10:20 | **Decided by Matthew:** an arrest gives the police real information (photograph, pockets, answers), and players who are shot down or in jail always have something useful to do | His words, 30 December 2026 | Ask Matthew |
| 11:25 | **Decided by Matthew:** film has to be developed by somebody, and gunfire can deafen you. Not chosen for now: fatigue, jamming guns and the others | His words, 30 December 2026 | Ask Matthew |

## Waiting for a person
- Epic Online Services product for playing over the internet by invite code (free, needs an account).
- **MetaHuman for faces:** on hold. Matthew approved a test, contributor 2 wants to be asked first. Question for contributor 2: may we test it with Clyde, for free, and would they sign in and read Epic's terms themselves?
- **Pillow and SciPy on the build computer:** contributor 2 has been asked. Until then finished art travels as temporary branches `art-*`.
- Matthew, 30 December, morning: fonts on posters are fine; he also has nothing against Pillow and SciPy, a free MetaHuman test and an Epic Online Services product. For the last three contributor 2 still answers for their own computer and account.
- Matthew, 31 December: **all ten characters can be played at any date** ("Anyone, any time"), also those who were dead or in prison then. One timeline for the story, always forward; the world has to be coherent and as true to the real people as the game allows (docs/TIMELINE.md, docs/HISTORY.md).
