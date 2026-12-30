# audio [14]
Everything is synthesised; there are no sound files. Files in `src/systems/audio/`:
`dsp.js` toolkit · `synth-*.js` recipes (guns/feet/crashes, world, engines, instruments) · `synth.js` recipe book and worker source · `bank.js` sample bank (Web Worker, main thread fallback, LRU cache 130 MB) ·
`mixer.js` buses, reverb, limiter, ducking · `voices.js` play(), distance, pan, doppler, voice limits · `engine.js` · `space.js` reverb choice and occlusion · `scene.js` automatic sound from world and events ·
`ambience.js` beds, places, stray sounds · `voice.js` speech babble · `director.js` score and radios · `music/` theory, playing styles, pieces, player · `catalog.js` volumes, ranges, aliases.

**The `synth-*.js`/`dsp.js` factories must stay self-contained** (no imports or module variables inside): their source text is sent to the worker.

## Contract notes
- Sound starts at the first key, click or touch. Before that, and with no AudioContext, every call returns a harmless handle and `say` still returns the right duration.
- `play(name,{pos|entity,volume=1,pitch=1,loop=false,delay,pan,ref,range,occlude,send,bus,offset})`. `entity` follows it, with doppler. **Loop only when `loop:true`**; loops out of range stop costing anything and resume by themselves. Keep the handle and `stop()` it.
  `volume` is relative to a sensible catalogue level, so 1 is normally right. Guns and explosions add distance layers, travel delay and environment tails on their own.
- Names: `names()` lists them. Families: `gun_<weapon>` `reload_revolver|mag|shell` `pump` `bolt` `gun_dry` `ricochet` `bullet_whiz` `impact_<surface>` `step_<surface>` `glass_break` `explosion` `crash_light|medium|heavy` `door_*` `horn_*` `siren` `telephone` `cash_register` `coins` `money` `safe_*` `lockpick`
  `train_*` `church_bell` `typewriter` `camera` `paper` `hurt|die|scream|shout|laugh|gasp|effort_<m|f>` `dog_bark cow horse hoof gallop rooster owl coyote ...` `thunder thunder_far` `ui_click hover back error stamp star note`. Common guesses are aliased; unknown names are silent and listed by `debug.unknown()`.
- `engine(entity)` picks the engine from `data.model`; call `update(rpm01,load01)` each frame. One handle per vehicle.
- `music(name|null,{fade,volume,auto})`. Extra moods: `blues church newsreel`; aliases such as `stealth race jazz ragtime funeral poker`. `music(null)` hands the score back to the automatic director; `{auto:false}` keeps it silent.
- `ambience(name,vol)` overrides one bed (0 = off, null = automatic again).
- `say(speaker,text,{radio,entity,volume})`: voice chosen from the name; empty or paper-like speakers (narrator, newspaper, letter, poem) get typewriter ticks.

## Done automatically (do not duplicate, but a duplicate within 0.2 s and 9 m is dropped)
From events: shots, explosions, vehicle impacts/landings, car doors, starter, hurt and death voices, flesh/metal hits, money, items, shop, props, heat stars, evaded, mission passed/failed, new region, achievement, news, save, church clock on the hour.
From state: engines of driven vehicles nobody called `engine()` for (reads `data.driver`/`data.seats[0]`, `body.rpm01/load01/engineOn`, else speed), tyre roll by `wheels[].surface`, skids by `.slip`, `body.scrape`, `wheels[].flat`, wind, damage rattle, `data.siren`,
footsteps of nearby NPCs and hooves (off as soon as someone plays `step_*` for them), `traffic.trains` (`pos`, `speed`), weather/time/town/water beds, dance halls and Sunday service heard from the street.

## Added api
`musicAt(mood,{pos|entity,volume,ref,range,radio,record,seed})` music inside the world · `radio(mood|null,{entity|pos,...})` single radio with band-limit and static; silences the score · `stinger(name)` passed failed discovery chapter busted star evaded ·
`setIntensity(0..1|null)` · `concuss(0..1)` · `hornFor(vehicle)` -> sound name · `stopSpeech()` · `setVoiceStyle('mumble'|'typewriter'|'off')` · `autoMusic(bool)` · `autoAmbience(bool)` · `has(name)` · `names()` · `moods` · `mood` · `moodTitle` · `getVolumes()` · `unlocked` · `space` ·
`debug.{stats(),log(),unknown(),renderMusic(mood,sec,{intensity,startIdx})}`.

## Music
Twelve original pieces written as melody and chord text in `music/pieces.js`, arranged bar by bar by `parts.js`, so repeats differ; `church` adds the 1829 hymn tune New Britain. "Trail's End" is the couple's motif (menu, finale, explore). Melody bars are length-checked when a piece is compiled.
