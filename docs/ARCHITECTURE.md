# Architecture and contracts of the browser prototype (frozen)

> **The game is now built in Unreal Engine: read `docs/UNREAL.md` instead.** Only the "Content format" section below is still in force: missions and other content keep this format and are exported to Unreal.

**Read `docs/WORLD.md` too: the map is 4.4 x 4.4 km with one city and a few small towns, and density rules apply to every system.** Never hard-code coordinates or town names; read `src/data/locations.js`.

Three.js r188 (WebGL2), plain ES modules, esbuild. Browser game, must load with no network access other than its own files.

## Rules for every contributor
0. **Check `docs/CLAIMS.md` first.** If your area is listed there and your instructions do not contain the words "claimed builder", someone else is already building it: change nothing and finish immediately with the reply "covered by another agent".
1. **Own your folder.** Edit only the files you own. Need something from another system? Call its contract below with
   optional chaining (`ctx.sys.audio?.play(...)`), and design so the game still works when it is missing.
2. A system is `src/systems/<id>/index.js` with `export default { id, order, loading:'text', init(ctx)->api, ready?(ctx), update?(dt,ctx), runWhenPaused? }`.
   The returned api becomes `ctx.sys.<id>`. In `init` other systems may be absent: resolve them in `ready` or lazily. Split big systems across files.
3. Implement contract signatures EXACTLY. You may add methods; list the additions in `docs/systems/<id>.md` (short: api, events, tuning).
4. Units: metres, seconds, radians. +x east, +z south, +y up. **heading h: forward vector = (sin h, 0, cos h)**, object3D.rotation.y = h, models face +z.
5. No per-frame allocation in hot paths, no unseeded randomness in world generation (`ctx.makeRng(seed)`, `src/core/rng.js` noise).
6. Persistent data goes only in `ctx.state` (plain JSON). Put custom data in `ctx.state.flags.<yourid>`. Listen to `state:loaded` to rebuild from it.
7. Test with `node tools/run.mjs --name=<you> --only=<systems> --script=<your script>` and LOOK at your screenshots with Read. Keep scripts in `.tmp/<you>/`.
   `--only` protects you from others' half-written files. Before finishing, run once with every system that builds.
8. The headless browser has no GPU, so frames are slow; that is not your performance problem. Budget by draw calls (<900 total), triangles (<2.5M) and shadow casters:
   merge static geometry, InstancedMesh for repeats, LOD, share materials from `render.materials`.
9. Do NOT run git commands that change anything (no add/commit/stash/checkout/reset). The lead commits. Do not run npm install, or edit package.json, src/core, src/main.js, tools or src/data/locations.js; report what you need instead.
10. Commits aside, no TODOs or placeholder features: a thing on screen must work. No model names in files.
11. Content rules in `docs/DIMENSIONS.md` apply. **No outside assets**: every model, texture, rig, animation and sound is our own work. Models are made in Blender by script, see `docs/BLENDER.md`. Never download, convert or trace someone else's asset. Libraries from npm are fine. One exception, approved by both leads: all people in the game may start from MakeHuman's CC0 base body, face shapes, eyes and skeleton.

## ctx
`THREE, assets (GLB loader, see src/core/assets.js), renderer, scene, camera, canvas, ui(DOM overlay), bus, entities, input, state, rng, makeRng, sys, content, quality, test, elapsed, realDt, paused, timeScale, render, reportError`.
See `src/core/*` for entities, input actions, state shape. `ctx.input.context` is `'game' | 'ui' | 'cutscene'`.
`ctx.entities.damage(entity, amount, {source,weapon,point,dir,part,nonLethal})` is the only way to hurt anything.
Entity kinds: ped, vehicle, prop, animal, pickup, player (Bonnie and Clyde are kind `ped` with tags `player`/`partner` and ids `clyde`,`bonnie`).
Factions: player, gang, civilian, police, ranger, criminal, guard, animal.

## System contracts (order in brackets)
**render [1]** `materials.get(name)` -> shared MeshStandardMaterial (names: grass dirt mud asphalt gravel concrete brick_red brick_tan wood_plank wood_white wood_dark plaster metal metal_rust metal_corrugated glass glass_lit roof_shingle roof_tar leather cloth paint_black chrome rubber water sand rock bark foliage hay marble tile paper gold);
`materials.tinted(name,hex)`; `sun` (DirectionalLight), `setSun({dir:Vector3, color, intensity})`, `setAtmosphere({turbidity,fogColor,fogDensity,exposure,cloudCover,rain,dust,wetness,night})`, `addLight({pos,color,intensity,range,life,flicker})->{remove(),pos}` (pooled point lights), `setGrade(name)` ('color'|'newsreel'|'sepia'|'noir'), `shake(amount)`, `flash(hex,seconds)`, `setQuality(q)`. Replaces `ctx.render`.
**world [5]** terrain, roads, water, rail. `heightAt(x,z)`, `normalAt(x,z)`, `surfaceAt(x,z)` ('grass'|'dirt'|'mud'|'asphalt'|'gravel'|'sand'|'rock'|'water'|'crop'|'wood'), `waterAt(x,z)`->water surface y or null,
`roads:{nodes:[{id,pos,edges}],edges:[{id,a,b,kind,width,points:[Vector3],length}]}` (includes town streets), `nearestRoad(x,z)->{point,dir,dist,kind,width,edge,t}`, `randomRoadPoint(x,z,dist)`, `findPath(from,to)->[Vector3]` along roads, `rail:[{points,length}]`,
`townAt(x,z)`, `spawnPoint(id|{x,z})->Vector3` safe standing point outside that location, `isFlat(x,z,r)`, `townPlan(townId)->{streets,lots:[{x,z,w,d,heading,frontage,zone,locationId?}]}` (lots are the ground reserved for buildings; every LOCATION in a town gets a lot centred on its coordinates; the towns system builds on them), `streamCenter`.
**physics [8]** `addStatic({type:'box',pos,half:{x,y,z},heading,entity?,tag?,surface?,noBullets?} | {type:'mesh',mesh} | {type:'cylinder',pos,radius,height})->{remove()}` (box pos = centre; support walkable tops, ramps via mesh), `moveCapsule(pos,delta,{radius,height,stepHeight,ignore})->{grounded,hitWall,wallNormal,groundY,surface,hitEntity}` mutates pos (feet position),
`raycast(origin,dir,max,{ignore,entities=true,statics=true,terrain=true})->{point,normal,distance,entity,surface,tag,part}|null`, `lineOfSight(a,b,ignore)`, `groundAt(x,z,fromY)` includes floors, `boxOverlap({pos,half,heading},ignore)`, `spawnDebris({pos,count,color|material,size,velocity,life})`,
`createVehicleBody({entity,mass,halfExtents,wheels:[{x,z,radius}],engine:{torque,topSpeed},grip,brake})->{controls:{throttle,steer,brake,handbrake},speed,forwardSpeed,onGround,wheels:[{spin,steer,compression,contact,slip}],applyImpulse(vec,point),setPose(pos,heading),step(dt),up:Vector3,quat,wake}` which writes entity.pos, entity.heading, object3D transform; crashes emit `vehicle:impact`.
**characters [12]** `create({preset|seed,gender,age,outfit,role})->rig`; rig: `{object3D, setMotion({speed,strafe,crouch,aim,aimPitch,air,swim,limp}), play(clip,{loop,upper,speed,onEnd})` clips: idle walk run sprint crouch aim fire reload melee hit die_front die_back sit drive climb hands_up cower talk wave drink smoke sleep dance pickup crank carry write sax point beg_, `stop(clip)`, `attach(slot,object3D)` slots hand_r hand_l back hip head, `setOutfit(id)`, `setMask(on)`, `blood(amount)`, `face(emotion)`, `lookAt(vec|null)`, `partAt(point)->'head'|'torso'|'arm'|'leg'`, `update(dt,distanceToCamera)`, `dispose()}`. Presets: clyde bonnie wd_jones buck blanche raymond henry_methvin hamer deputy ranger banker farmer worker woman_town man_town drifter guard doctor preacher waitress hobo moonshiner gangster, plus every id in the playable cast.
**audio [14]** `play(name,{pos,volume,pitch,loop})->{stop(),setVolume(),setPitch(),setPos()}`, `engine(entity)->{update(rpm01,load01),stop()}`, `music(name|null,{fade})` moods: explore tension chase shootout sorrow romance town speakeasy finale menu, `ambience(name,vol)`, `setVolumes({master,music,sfx,voice})`, `say(speaker,text)->durationSec` (no real speech needed; mumble/typewriter ticks), `duck(amount,seconds)`.
**vehicles [20]** `spawn(model,pos,heading,opts)->entity` (kind vehicle; data:{model,body,driver,seats:[ped|null],fuel 0..1,plate,color,damage,stolen,locked,occupants}), `models` (ford_v8_b400 ford_v8_sedan ford_model_a ford_model_t chevrolet_confederate plymouth buick_roadster packard hudson_police ford_police truck_flatbed truck_moonshine truck_mail truck_oil bank_car motorcycle bus tractor wagon hearse ambulance), `enter(ped,vehicle,seat=0)`, `exit(ped)`, `nearestEnterable(pos,r)`, `repair(v)`, `setPlate(v,plate)`, `paint(v,hex)`, `explode(v)`, `aiDrive(v,{path|target,speed,aggressive,avoid})`, `aiStop(v)`, `store(v)`/`garage()`, `popTyre(v,i)`.
**player [22]** `active` ('clyde'|'bonnie'), `entity` (active ped), `partner` (other ped), `switchTo(id)`, `teleport(x,z,heading,opts)` (moves both, streams the world), `inVehicle` (vehicle|null), `setControl(bool)`, `setCamera(mode)` ('third'|'first'|'hood'|'cinematic'), `cameraRig`, `aim:{origin,dir,active}`, `addInteraction({id,pos|entity,radius,prompt,hold,enabled(),action(ctx)})->{remove()}` (HUD shows the prompt), `heal(id,n)`, `isMasked`, `noise` (0..1), `visibility` (0..1), `lockCamera({pos,look,fov}|null)`, `partnerOrder('follow'|'hold'|'drive'|'cover')`. Active or partner bleeding out -> partner can revive -> otherwise `player:down` then hospital/jail respawn.
**towns [25]** buildings on lots, streets furniture, signs, lamps, windows that light at night. `buildingAt(x,z)`, `building(locationId)->{pos,heading,door:Vector3,size,interiorId}`, `breakWindow(...)`.
**interiors [27]** walk-in interiors for enterable locations (built in place when near, no loading screen) and landmarks. `get(locationId)->{counter:Vector3,safe:Vector3,register:Vector3,exit:Vector3,spots:[{pos,heading,role}],inside(x,z)}|null`, `openDoor(id)`, `isInside(pos)`.
**nature [29]** vegetation, crops, props, destructibles. `spawnProp(type,pos,heading)->entity`, `ignite(pos,radius)`, `propTypes`.
**combat [32]** `weapons` table (fists knife bat revolver colt45 sawed_off shotgun rifle bar thompson dynamite molotov tear_gas), `give(id,weapon,ammo)`, `equip(ped,weapon)`, `fire(ped,{origin,dir,weapon})`, `reload(ped)`, `melee(ped)`, `throwItem(ped,type,velocity)`, `explode(pos,{radius,damage,source})`, `bulletHole(hit)`, `current`, `ammo`.
**npc [35]** `spawn({pos,preset,role,faction,behavior,weapon,name,health,essential})->entity` behaviours: idle wander guard sit work follow flee hostile cower surrender drive scripted; `setBehavior(ped,b,opts)`, `goTo(ped,pos,{run})->Promise`, `population:{density,setDensity(n)}`, `witnesses(pos,r)`, `robberyReact(ped)`, `gang:{recruit(id),dismiss(id),members,order(o)}`, `say(ped,text)` (speech bubble/subtitle).
**life [36]** named residents and lasting consequences. Residents come from `src/content/residents/` (`{id,name,preset|look,home,work,routine:[{from,to,at,do}],relations,traits,barks,secrets}`). `resident(id)->{entity|null,data,opinion}`, `opinion(id,delta)`, `placeState(locationId)->{open,guarded,boarded,priceFactor,robbedTimes,burnt}`, `setPlaceState(id,patch)`, `knows(id,fact)`, `gossip(fact,pos)`, `hideWith(id)`. Mission spawns with `resident:'<id>'` reuse the living person instead of making a copy.
**traffic [38]** ambient cars and trains. `setDensity(n)`, `trains:[...]`, `stopTrain(t)`, `spawnRoadblock(pos,dir)`.
**law [40]** `heat` (0..5 stars, fractional), `crime(type,{pos,severity,witnesses,victim})`, `setHeat(n)`, `clearHeat()`, `evading`, `searchZone`, `jurisdiction`, `cutPhone(pos)`, `bribe(amount)`, `hunter` (Hamer campaign state), `spawnPolice(pos,n,{kind,vehicle})`, `arrest()`, `disabled` (missions may suppress).
**environment [42]** `hour`, `day`, `dateString()`, `isNight`, `weather`, `setWeather(name,{instant,duration})` clear cloudy rain storm fog duststorm heat snow, `setTime(h)`, `skipTo(h)`, `gripMultiplier`, `visibility`.
**economy [45]** `addMoney(n,reason)`, `spend(n,reason)->bool`, `shops`, `openShop(locationId)`, `rob(locationId,opts)`, `robState`, `addItem(id,n)`, `hasItem(id,n)`, `removeItem(id,n)`, `items` table, `sellValuables()`, `sleep(safehouseId)`, `unlockSafehouse(id)`.
**wildlife [48]** `spawn(species,pos)`, `mountHorse(ped,horse)`.
**minigames [50]** `start(id,opts)->Promise<{success,score}>` ids: safecrack lockpick poker sax photo shooting_gallery race hotwire fishing poem arm_wrestle dice.
**media [52]** `radio:{stations,tune(i),on}`, `newspaper:{latest(),publish(headline,body,tags)}` auto-published from events, `wantedPosters`.
**missions [55]** runs content below. `start(id)`, `active`, `available()`, `complete()`, `fail(reason)`, `retry()`, `list()`, `isDone(id)`, `playCutscene(def)->Promise`, `dialogue(lines)->Promise`, `choose(prompt,options)->Promise<optionId>`, `setObjective(text)`, `blips`.
**encounters [57]** random events from content/encounters, collectibles from content/collectibles.
**hud [60]** `toast(text,{icon,time})`, `objective(text)`, `subtitle(speaker,text,dur)`, `prompt(text|null,progress)`, `banner(title,sub,{style})` style: passed failed region chapter, `blip({id,pos|entity,type,color,label,route})->{remove()}`, `timer(seconds|null,label)`, `bar(id,label,0..1|null)`, `menu(def)->Promise`, `dialogBox({speaker,text,options})->Promise<index>`, `fade(to,sec)->Promise`, `letterbox(bool)`, `setVisible(bool)`, `openMap()`, `waypoint`.
**profile [65]** saves, settings, stats, achievements, difficulty, cheats, gamepad. `save(slot)`, `load(slot)`, `slots()`, `autosave()`, `stat(name,delta)`, `unlock(achId)`, `settings`, `difficulty`.

## Multiplayer (core requirement)
Several people, each on their own computer, join one game. Solo play must also work, with the computer playing the partner.
**Up to 6 people play at the same time on one server.** Each chooses one of the ten characters in the
playable cast below, so never tie player slots to Clyde and Bonnie. **Do not write code that assumes one or two players.** Budget for 6 players spread over the map, not only standing together.
The host's game is the authority for the shared world; guests send intentions and mirror results. The `multiplayer` system belongs to the second contributor.
- **Who is a player**: any living entity with the tag `player`, local or remote. Law, npc, traffic, encounters, wildlife and missions must target, stream around, detect and count all of them, not just `player.entity`. Use `ctx.sys.multiplayer?.players?.() ?? [player.entity, player.partner]`.
- **player** system: controls the local character only, which may be any of the ten. There may be zero to five other players and several AI companions: expose `partners` (all other peds in the party) and treat `partner` as shorthand for the first. Provide `setPartnerControl('ai'|'remote')`; in 'remote' do not move or steer that ped, animate its rig from `entity.data.net` `{speed,crouch,aim,aimPitch,air,swim,limp}`. Any gang ped may be remote. Provide a readable `motion` with the same fields for the local character.
- **Decisions in one place**: spawning, AI choices, loot, heat and mission progress happen only when `ctx.sys.multiplayer?.isAuthority !== false`, from one function in your code, separate from visuals, so results can be sent to guests.
- **Stable identity**: anything shared needs a serialisable state (id, kind, model or preset, pos, heading, health, key flags). Pass ids, not object references, in new events.
- **Vehicles**: any seat may hold a human; the driver may be remote.
- **Missions**: goals can be met by any player unless a stage names a character; a player who is down can be revived by any other; missions fail only when all are down or a failIf says so.
- **hud, profile**: pause through one function that never sets `ctx.paused` when `ctx.sys.multiplayer?.connected`. Show names, health and map markers for every player. Only the host saves the shared world.

## Playable cast (`cast`, led by the second contributor)
Ten characters: `clyde bonnie buck blanche dillinger floyd nelson kelly ma_barker st_clair`. `cast` owns their models, movement and play styles, in solo play too.
- `ctx.sys.cast.has(id)` and `ctx.sys.cast.create({preset:id,...})` return a rig with the `characters` rig contract. `list()` gives `[{id,name,...}]`; `skills(id)` gives driving, shooting, stealth, charm, stamina and the special ability.
- **One entry point**: everyone still calls `characters.create(...)`. For these ids it must return `ctx.sys.cast.create(...)` when `ctx.sys.cast?.has?.(id)`, checked at call time. The versions of clyde, bonnie, buck and blanche inside `characters` are stand-ins until then; do not polish them further.
- `characters` owns everyone else: townsfolk, lawmen, other gang members.
- Every system applies the play-style multipliers listed for it in `docs/systems/cast.md` through `ctx.sys.cast?.mod(id,key) ?? 1`. Bank jobs follow `docs/HEISTS.md`: casing, phone lines, bags carried by people and shares must be possible in `economy`, `law`, `npc` and `interiors`.
- `player` reads skills and specials from `cast` when present and keeps its own as defaults.
- Solo story: the player switches between Clyde and Bonnie. The other eight are choices in multiplayer; Buck and Blanche also appear in the story.
- `ctx.state.player` maps (`health`, `outfit`, `stats`) are keyed by character id. An id may be missing: use defaults and never list only two ids.

## Events on ctx.bus
entity:add entity:remove damage death weapon:fired{ped,weapon,pos,loud} explosion{pos,radius,source} noise{pos,radius} crime{type,pos,severity} heat:changed{heat,prev} heat:cleared player:switched{active} player:down player:respawn{reason}
vehicle:enter{ped,vehicle} vehicle:exit vehicle:impact{vehicle,speed,other,point} vehicle:destroyed robbery:start{locationId} robbery:done{locationId,amount} money{delta,total,reason} item{id,delta} mission:start{id} mission:stage{id,index} mission:complete{id,rewards} mission:failed{id,reason}
region:enter{region} town:enter{town} weather{name} hour{hour} day{day} state:loaded game:ready ui:open ui:close news{headline} achievement{id} prop:destroyed{type,pos} shop:buy{item} save:done

## Content format
Each file in `src/content/<bucket>/` default-exports an object or array. `ctx.content.<bucket>` is the merged array. Files starting `_` are ignored.
### missions
```js
{ id:'sm_run_01', title, kind:'story'|'side', chapter?, theme?, giver:{name,preset,location,resident?}, // location id; story missions may use giver:null + auto:true to chain
  requires:{missions:[],flags:{},heatMax?,afterDay?,active?:'clyde'|'bonnie'}, blurb, date?, // date: story card text
  setup?:{hour?,weather?,heat?,character?,weapons?:{id:ammo},teleport?:location,companions?:['wd_jones']},
  stages:[ ...stage ], rewards:{money,sympathy,fame,items:{},unlock:{safehouses,weapons,vehicles,flags}},
  medals?:[{id,text,test:'time<240'|'noKills'|'noDamage'|'stealth'|'accuracy>60'|'vehicleHealth>70'}], news?:{headline,body}, epilogue?:'text' }
```
Position `at` = location id | {x,z} | {loc:id,dx,dz} | {spawn:key} (an actor spawned earlier). Every stage takes optional `objective`, `say:[[speaker,text],...]` (plays over gameplay), `checkpoint:true`, `failIf:[...]`, `timeLimit`, `optional:true`, `spawn:[...]` (created at stage start), `heat`, `music`, `weather`, `onDone:{flags,heat,money,sympathy}`.
spawn item: `{key,type:'ped',preset,name,at,behavior,weapon,faction,health,essential}` | `{key,type:'vehicle',model,at,heading,locked,driver?:key,color}` | `{key,type:'prop',prop,at}` | `{key,type:'pickup',item,at,label}`; `count:n, spread:m` makes groups `key_0..`.
Stage types (`type`): `goto{at,radius,inVehicle?,onFoot?,stealth?}` `cutscene{shots:[{cam:{at,from:[dx,dy,dz],look:at,fov,move:[dx,dy,dz]},dur,lines}],title?}` `dialogue{with?,lines}` `choice{prompt,options:[{id,text,goto?:stageLabel,effects:{flags,money,sympathy,heat}}]}` `enter{vehicle:key|'any'|model}` `steal{vehicle:key,deliver?:at}` `deliver{item|vehicle|ped,at}` `collect{keys:[]|item,count}`
`eliminate{keys:[]}` `defend{key|at,seconds,waves:[{delay,spawn}]}` `escape{heatBelow:1}` `lose{key,distance}` `chase{key,distance,path:[at..]}` `follow{key,path,min,max}` `escort{key,at}` `destroy{keys:[]}` `rob{at,min?}` `race{checkpoints:[at],laps,rivals:[model],timeLimit}` `minigame{game,opts}` `survive{seconds}` `wait{seconds}` `interact{at|key,prompt,hold}` `photograph{at|key}` `sneak{at,detectors:[keys]}` `hold_up{key}` `rescue{key,at}` `buy{item}` `plant{item,at,fuse}` `switch{to}` `label{name}` `jump{to,if?:{flag}}` `ending{id,text}`.
failIf: `{dead:key}|{vehicleDestroyed:key}|{heatAbove:n}|{distance:{key,m}}|{detected:true}|{kills:n}|{character:'dead'}`.
  `{fragile:vehicleKey}`: a load that breaks. Sharp turns, hard brakes and blows fill a bar "Slipping"; use it wherever an objective says "drive gently". `amongPeople:true` on `sneak`: they may see everybody, and only running, or driving faster than about 40 km/h, is noticed; use it wherever it says "do not run" or "drive slowly".
  `fragile` takes `label:'Pain'` for the name of its bar. With `message` it says in its own words what happened ("The nitroglycerin has exploded."). `failMessage` on a stage with `timeLimit` is about the time: a dead person or a wrecked car is named by itself. `arriveLate:true` on a way with `timeLimit` and `onFail`: when the time is up `onFail` happens, but the way still has to be gone to its end. Without it the next stage begins at once, wherever the crew is. `noise:{loud:7,quiet:5}` on `sneak`: they are heard and not seen, and only in the quiet seconds. `desk:'dallas'` on `interact`: the real file of that office has to be read (docs/LEGEND.md); it sets `file_took`, `file_changed`, `file_planted` or `file_left`, and `file_empty`. `friends:[{task,steps:[{at,prompt,hold}],watch?,radius?,distract?,who?,party?,time?,onDone?}]` on any stage: second tasks for whoever is not busy; never needed, and never shown to one player alone (docs/unreal/missions.md, "The story with friends"; the story's own are in `_friends.js`).
Speakers: 'clyde','bonnie', a gang preset id, a spawn key, or a display name.
**Extensions used by the finished missions** (the runner in Unreal must honour them; a missing one must never block a mission):
- Positions: `snap:'road'`, `side:'front'|'back'|'in'|'road'`, `layer` or `level`: roof cellar back mine drain tunnel top, `indoor:true`. Trust these over `dx,dz`, and move spawns out of walls and water.
- Stages: `hour`, `teleport`, `grade`, `place`, `remove:[keys]`, `train:{stop}` or `{roll:[from,to]}`, `failMessage`, `onFoot` on races. `setup.freezeTime`. See also `docs/STORY.md` (`swap`, `solo`, `disarm`).
- Effects, `onDone` and `rewards`: `opinions` or `opinion` `{resident:n}`, `places:{location:patch}`.
- `resident:'<id>'` on a spawn or giver uses the living person. Spawning a key again moves that actor. Pickups with `quest:true` stay out of the inventory but count for `deliver`.
- **A mission never changes the date** (Matthew, 30 December 2026). No mission, stage, checkpoint or cutscene sets the clock or the calendar. Time moves only by playing, and by players choosing to rest or wait.
  - `date` is the text on the story card. `requires.afterDay` keeps a mission closed until its day has come.
  - `setup.hour` is the hour at which a mission can begin, give or take three hours. Too early or late: the giver says when to come, and the crew may choose to wait there.
  - `stage.hour` means "this goes on at that hour": the crew gets a prompt to wait, and time passes because they wait. Write a stage that needs it as waiting, lying low or keeping watch.
  - Safehouses offer: sleep until morning, lie low for a week, lie low until there is news (the day the next story mission opens).
- **Failure that changes the story.** Two optional fields on a stage, alone or together: `onFail:{flags,sympathy,money,heat,opinions}` books these effects instead of `onDone` when the stage is lost; `failGoto:'<label>'` says where the mission goes on. With `onFail` alone it goes on with the next stage; with `failGoto` alone nothing is booked. No failed screen, no retry. An `optional` stage that runs out or is voted off counts as lost. Everybody down at once still fails the mission. A runner that ignores both retries as usual.
- `jump.if` is `{flag:'name'}`. `requires` also has `beforeDay`; days are real days since 1 March 1932, up to about 770. Choices the players cannot pay for are blocked. Losing a minigame never fails a story mission.
#### Any crew
Side missions are written for Clyde and Bonnie and can be played by any party. **A party of exactly Clyde and Bonnie hears the first two items of every line, unchanged.** Every other party uses the optional third item:
```js
['clyde','And you came to us because?',{any:true, nelson:"So? What's it to me?", as:'driver', if:{party:2, cast:'bonnie'}}]
```
| Key | On a line of one of the ten | On a line of anybody else |
|---|---|---|
| a cast id | what that character says instead | what is said when that character is there |
| `any` | `true`: anyone may say the line as it is. Text: anyone may say this instead | the words for every other party |
| `as` | a part in the scene: one player keeps it for the whole mission | said to the player with that part |
| `if` | leave the line out unless the party has `party` people, or includes `cast`; `not:'buck'` leaves it out while Buck is there | the same |

- **A character who is not in the party never speaks.** The one exception is an ordinary actor of the mission (a spawn or companion); if a player is that character, the player takes the part.
- **Who speaks**: the written speaker and every party member with words of their own. Of these, not the one who spoke last if there is a choice, then the one with the fewest lines so far, then the written speaker. If there is nobody, `any` picks from the whole party the same way. Without `any` the line is left out.
- **Who is spoken to**: the holder of the part in `as`, else the player who spoke last, else the first in the party. If only another party member has words here, those are used and said to them.
- **Tokens**: `{other}` crew name of the person spoken to (dropped with its comma when a player is alone), `{name}` "Mr. Floyd", `{full}` "Charley Floyd", `{me}` the speaker's full name, `{crew}` everybody's, `{sir|ma'am}` by the sex of the person spoken to, or of the speaker on a player's line.
- `mission.crew.text`: `{written text: text for other parties}` for objectives, prompts, options, endings, titles, blurb, news and epilogue.
- `requires.cast:['clyde','bonnie']`: the party needs at least one of them. Used where the story is theirs: family, the gang, real history.
- `setup.limp:['bonnie']`: these characters walk with a limp, without losing speed. Set on every side mission after the crash of 10 June 1933. Not the stage field `limp`, which slows everyone.
- A `switch`, or a goal on `clyde` or `bonnie`, goes to the holder of that part, else to any player, when that character is absent.

**If a runner ignores all this**, every party sees today's text spoken by Clyde and Bonnie, and nothing breaks. The rules in code are `crewLine` and `crewText` in `src/content/missions/_story_kit.js`; names are in `NAMES`. In text lines (`L`), a line starting with `>` belongs to the line above: `> any`, `> nelson: text`, `> as: driver`, `> if party 2`, `> unless cast buck`. `jump(label,'cast_buck')` jumps while somebody is Buck. `node tools/lint-missions.mjs [filter] --crew=nelson,kelly` prints what a crew hears.
### encounters
`{ id, title, weight, where:{surface?,kind:'road'|'town'|'wild'|'camp',regions?,night?}, minDay?, cooldownHours, once?, spawn:[...], stages:[...same as missions, short...], rewards }`
### collectibles
`{ id, set:'poems'|'photos'|'clippings'|'coins'|'records'|'plates', title, text, at:{x,z}|{loc,dx,dz}, reward }`
### news, radio, items, dialogue_barks
news templates `{event,headline,body}`; radio `{station,kind:'song'|'show'|'ad'|'bulletin',title,lines}`; items `{id,name,price,sell,kind,effect}`; barks `{role,event,lines:[]}`.
Validate with `node tools/check-content.mjs [filter]`.

## Realism library (`src/gfx/`, built by the realism team)
Shared, dependency-free modules that systems import: surface textures, shader upgrades, lighting data and post passes. Each file documents its use at the top and in `docs/REALISM.md`.
Material textures live in `public/assets/materials/<name>/` (`albedo`, `normal`, `orm` WebP, with real-world size in `materials.json`). `render` adopts them behind the same `materials.get(name)` names.
