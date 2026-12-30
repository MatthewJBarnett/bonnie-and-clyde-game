# player [22]
Files: `index.js` wiring, api, frame order · `motor.js` movement (`TUNE`) · `camera.js` lenses, collision, character-switch sweep (`CAM`) · `aim.js` aim ray, assist, steadiness ·
`vehicle.js` doors, driving input, chauffeur · `partner.js` partner AI · `life.js` damage, bleeding out, respawn · `interact.js` prompts · `special.js` focus, persuasion · `barks.js` · `fallbackRig.js`.

## Who reads which input
- **player**: axis, sprint, jump, crouch, cover, aim, interact, enter, switchChar, camera, lookBack, mask, order, handbrake and `special` (added to `input.bindings` at init: CapsLock / Y / middle mouse).
  It writes `vehicle.data.body.controls` for the car the active character drives; vehicles must not write them for that car.
- **combat**: fire, reload, melee, throwItem, next/prevWeapon for the active character. Player only turns to face the shot. **vehicles**: horn, headlights. **media**: radio.
- F tap = drive, F hold = ride as passenger and the partner drives. U tap = cycle partner order, U hold = partner drives. Z while aiming = swap shoulder. C in water = dive.
  Q = cover; jump in cover = vault it; pull away or Q = leave. E held while bleeding out = give up.

## Entities
`clyde` and `bonnie`, kind `ped`, faction `player`; tag `player` or `partner` swaps on a switch; tag `down` and `data.down` while bleeding out (health held at 1, further damage refused).
`e.rig` and `e.data.rig` are the character rig, `e.data.weapon` the partner's gun. Player calls `rig.setMotion/update` for both and owns their transform, except while seated or launched by physics.
`strafe` in setMotion is m/s to the character's right, `speed` is signed forward m/s.

## Added api
`switchTo(id,{instant,force})`, `teleport(x|locationId,z,heading,{y,partner:false,keepVehicle})` (cancels a pending respawn and revives, so mission retry can just call it), `cameraRig.{yaw,pitch,mode,side,kick(pitch,yaw),shake(n),ease(sec),snap(heading)}`,
`aim.{point,hit,distance,target,over (0 none,1 ped,2 hostile),headshot,zoom,spread}`: **combat multiplies weapon spread by `aim.spread`** (about 1 standing, .1 with Bonnie's steady hand) and calls `cameraRig.kick`.
`special.{start,stop,persuade(ped),odds(ped),add(id,n),level,on,kind}`, `focus`, `stamina`, `breath`, `inCover`, `crouching`, `sprinting`, `moveState`, `motion`, `interaction`, `order`,
`setMask(b)`, `setOutfit(id,o)`, `setPartnerWeapon(w)`, `enterVehicle(v,seat,id)`, `exitVehicle(id)`, `driveTo(pos|null)` (chauffeur target; else `hud.waypoint`), `moveTo(id,pos,{run,stop,stay})->Promise`, `release(id)` (partner puppeteering for missions),
`revive(id)`, `isDown(id)`, `respawn('hospital'|'jail')`, `busted()` (law calls this on arrest), `godMode`, `setPartnerControl('ai'|'remote')`.
`lockCamera({pos,look|quat,fov,freeze:false})`: movement is frozen under a locked camera unless `freeze:false`.
addInteraction extras: `priority, height, once, inVehicle:true|'only'`; `pos` and `prompt` may be functions; `hold:true` = 0.9 s. Prompt text sent to `hud.prompt` already starts with the key name.

## Events
`player:bleeding{id}` `player:revived{id,by}` `player:down{reason,id}` (3.6 s later hospital/jail unless teleported) `player:respawn{reason,locationId,cost}` `player:switchEnd` `player:teleport` `player:focus{id,on,kind}` `player:persuade{ped,success}`
`player:order` `player:mask{on}` `player:carjack{ped,victim,vehicle}` `player:shove{ped,speed}` `player:skill{id,skill,level}` `player:interact{id}` `player:splash`.

## Hooks other systems can offer
Static tag `ladder` makes a climbable face. Settings read: `sensitivity aimSensitivity invertY aimAssist(0..1) cameraShake`. `profile.difficulty` may be a name or `{damageTaken}`. `vehicle.data.eye` (Vector3, model space, left seat) places the first-person driver camera.
Barks: `content/dialogue_barks` with role `clyde`/`bonnie`, events: switch follow hold cover drive combat down revive arrive idle drive_idle.
Saved in `state.flags.player`: focus meters, order, partner weapon and position. Skills are `state.player.stats` (0..10) and rise with use.
