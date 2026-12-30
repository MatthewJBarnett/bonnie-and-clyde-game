# Co-op
Up to six players on separate computers share one connected world: one continuous map, no separate levels or loading screens, for robberies too.
Each picks a different one of the ten characters in the playable cast. Solo play is unchanged when nobody connects.

    node src/systems/multiplayer/server.mjs                  # this computer only: http://127.0.0.1:8080
    node src/systems/multiplayer/server.mjs --host=0.0.0.0   # other computers on the network can join
    node --test src/systems/multiplayer/multiplayer.test.mjs
    node src/systems/multiplayer/playtest.mjs                # six real browser windows; --only=cast,multiplayer,player,... picks systems

Press **O**, host a game, choose a character, and send the code or link. `npm run dev` has no co-op server; use the command above.
To play over the internet, run the server on a public machine or behind a tunnel.

## How it works
- The server serves the game, keeps the list of players, characters and host, and passes messages on. It has no game logic and no dependencies.
- **Your game decides about you**: position, health, going down. **The host's game decides about the world**: time, weather, money, heat, townspeople, vehicles, animals.
- The host sends whatever is within 260 m of any other player ten times a second. Guests show copies. Harm a guest does to a copy is sent to the host, who applies it.
- A dropped player keeps their place for 60 s. If the host is gone for 8 s, or leaves, another player becomes host and the game goes on; townspeople and traffic start afresh.
- Movement is sent 15 times a second and played back slightly late (120 ms for players, 200 ms for the world) to stay smooth.

## api (`ctx.sys.multiplayer`)
- `isAuthority`: true in solo play and for the host. **Spawn and decide only when true.** Event `mp:authority{authority}` on a change: when it turns false, clear your own crowd.
- `players()`: every living player's ped, on any computer; in solo play the player and the partner. Use it for anything that targets, streams around or counts players.
- `party()`: `[{id,name,character,connected,host,local,entity}]` for name plates, health and maps. While no `hud` system exists, co-op draws names itself.
- `send(type,data,toCharacter?)`, `on(type,(data,fromCharacter)=>…)->off`: messages between copies of the same system. Plain JSON; treat what arrives as untrusted.
- `mirror(kind,{create(info,pos)->{entity,…}|null,update?(made,pose,dt),remove?(made)})`: take over how copies of `ped`, `vehicle` or `animal` are built.
- `host()`, `join(code)`, `pick(character)`, `leave()`, `status` ('off'|'connecting'|'choosing'|'playing'|'reconnecting'), `connected`, `role`, `character`, `code`, `inviteLink`, `latency`, `maxPlayers`.

Other events: `mp:connected{role,character}` `mp:interrupted` `mp:disconnected{reason}`. A teammate's shot arrives as `weapon:fired{…,remote:true}`: show and hear it, do no damage.
Entity tags: `remote` on other players' peds, `copy` on copies of the host's world, `local` to keep something of yours out of sharing. Teammates that are down have `data.down` and the tag `down`.

## Not shared yet
Getting into and driving vehicles, combat beyond harm and shot sounds, missions, inventory, saves.

## Needed from other systems
1. **player**: `switchTo(id)` for all ten characters. Until then someone playing, say, Dillinger is Dillinger to everyone else but sees Clyde or Bonnie as their own body.
2. **player**: nothing for other humans: co-op creates and animates them. It borrows `partner` only when a person plays that character, and hides the AI partner otherwise.
   The current `player.down` and `player.revive` messages assume one partner and should go: co-op now carries both through `data.down` and `revive(id)`.
3. **vehicles**: `spawn(model,pos,heading,{id,copy:true,color,plate})` must use that `id` and not simulate a copy.
4. **characters**: `create({preset,seed})` must give the same person for the same preset and seed on every computer.

Until `characters` and `player` are in the build, co-op uses simple stand-in people (`standin.js`). They are never created once those exist.
