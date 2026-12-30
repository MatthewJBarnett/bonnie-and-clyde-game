# Who is building what
"Swarm" is the main cloud session. "Contributor 2" rows are set aside for the second developer; if they stay untouched, the swarm may ask to take them.

| Area | Files | Owner |
|---|---|---|
| Core, tools, contracts, integration | `src/core` `src/main.js` `tools` `src/data` | Swarm |
| render, world, physics, characters, audio, vehicles, player, towns, interiors, nature, combat, npc, traffic, law, environment, economy, media, missions, encounters, hud, profile | `src/systems/<id>` | Swarm |
| Minigames | `src/systems/minigames` | Contributor 2 |
| Wildlife, horses, hunting, fishing spots | `src/systems/wildlife` | Contributor 2 |
| Main story | `src/content/missions/story_*.js` | Swarm |
| Side missions: robbery, driving, bounty, people, gang, moonshine, dustbowl, law | `src/content/missions/side_<theme>.js` | Swarm |
| Side missions: mystery, showbiz | `src/content/missions/side_mystery.js` `side_showbiz.js` | Contributor 2 |
| Encounters, collectibles, news, radio, items, dialogue_barks | `src/content/*` | Swarm |
