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

## Models
Made by script in `assets-src/cast`, on the shared body (`base.py`), in Blender. One command each; nothing large is kept in Git.

    tools/blender.sh assets-src/cast/cast.py <id> draft bust,full     a quick look: shots/blender/<id>.jpg
    TEX=.25 tools/blender.sh assets-src/cast/cast.py <id> final       trial export, about a minute
    tools/blender.sh assets-src/cast/cast.py all final                everybody at full quality, about 5 minutes each on 4 cores
    tools/blender.sh assets-src/cast/check.py <id> walk full          loads the exported file, poses it, renders it

| File | What it holds |
|---|---|
| `looks.py` | How each person looks: build, face, skin, hair, brows. Change a person here |
| `cast.py` | Puts a person together; clothes and colours of each are in `dressed` |
| `figure.py` | Heads: skin, eyes, lashes, brows, hair, the nine expressions |
| `tailor.py`, `wardrobe.py` | Clothes cut round the body and draped with cloth simulation; shoes, hats, glasses, fur |
| `anim.py` | Clips made from goals with inverse kinematics: getting in and out of cars, driving, hot-wiring, ten personal idles. `anim.py build`, `anim.py look <clip> <id>` |
| `finish.py` | UVs, baked textures, skeleton, export. `check.py` looks at the result |

| Id | Outfit | Hat |
|---|---|---|
| clyde | brown chalk-stripe three-piece suit, striped tie | brown fedora |
| bonnie | red and cream striped jersey, long dark skirt | beret |
| blanche | cream blouse, dotted scarf, riding breeches, tall boots, dark glasses | none |
| buck | brown tweed, open collar | dark fedora |
| dillinger | light grey pinstripe three-piece suit, pencil moustache | straw boater |
| floyd | plain navy three-piece suit | grey fedora |
| nelson | tan check three-piece suit | newsboy cap |
| kelly | cream suit, blue shirt, wine tie, tan shoes | cream fedora |
| ma_barker | navy printed dress | cloche |
| st_clair | burgundy coat with a fur collar | burgundy cloche with a gold pin |

These looks are reserved: nobody else in the game may be mistaken for them (`docs/ASSETS.md`).
