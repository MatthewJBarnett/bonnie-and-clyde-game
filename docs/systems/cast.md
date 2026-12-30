# Playable cast
Ten characters, up to six in play. Data in `src/systems/cast/roster.js`; tests: `node --test src/systems/cast/cast.test.mjs`.

## api (`ctx.sys.cast`)
- `list()`, `get(id)`: `{id,name,role,bio,style,skills,move,gait,special,mods}`. `maxPlayers` is 6.
- `skills(id)`: `{driving,shooting,stealth,charm,stamina,special:{name,text,cooldown,duration}}`, skills 1..5. Every character has 15 points.
- `mod(id,key)`: play-style multiplier, 1 when there is none. Each system applies the ones in its area.
- `has(id)`, `create({preset})`: false and null until that character's model is finished, so `characters` keeps its stand-in.

## Multipliers, and who reads them
| System | Keys |
|---|---|
| player | `noise` `detection` `damageTaken` `carry` `meleeDamage` `reviveSpeed` `healing`, and `move` for walking, running and stamina |
| vehicles | `vehicleGrip` `vehicleSpeed` `hotwireSpeed` `repairSpeed` |
| combat | `driveByAccuracy` `weaponSpread` `magazine` `suppression` |
| npc | `distractTime` `witnessReports` `crowdPanic` `crowdControl` `shelter` |
| law | `policeWarning` `bribeCost` `jailTime` |
| economy | `robberySpeed` `vaultSpeed` `lootValue` `fencePrice` `prices` `appraise` `sympathyGain` `planningSlots` |

`gait` (`limp` `sway` `swagger` `stoop`, 0..1) shapes each character's walk so they can be told apart from behind.
