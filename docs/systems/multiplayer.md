# Two-player co-op
One player is Clyde, the other Bonnie, each on their own computer. Solo play is unchanged when nobody connects.

    node src/systems/multiplayer/server.mjs                  # this computer only: http://127.0.0.1:8080
    node src/systems/multiplayer/server.mjs --host=0.0.0.0   # other computers on the network can join
    node --test src/systems/multiplayer/multiplayer.test.mjs
    node src/systems/multiplayer/playtest.mjs                # two real browser windows

Press **O**, choose Host a game, and send the code or link. `npm run dev` has no co-op server; use the command above.
To play over the internet, run the server on a public machine or behind a tunnel. A dropped player has about 45 seconds to come back.

## Direction: one connected world, up to six players
Everyone in a game shares one continuous map: no separate levels, instances or loading screens, for robberies too. Players may stand together or be in different
states. What one player does to the world (a car stolen, a guard shot, a bank robbed, a road blocked) is true for all of them.
Each player picks one of the ten characters in the playable cast; no two pick the same one. **The code below is still the two-player version.**

## How it works
- The server serves the game and passes messages between the two players. It has no game logic and no dependencies.
- Each player's game decides that player's own position, health and death. The host's game decides time, weather and money.
- Movement is sent 15 times a second and played back 120 ms late to stay smooth.

## api (`ctx.sys.multiplayer`)
`host()->Promise<code>`, `join(code)->Promise`, `leave()`, `status` ('off'|'connecting'|'waiting'|'playing'|'reconnecting'), `connected`,
`role` ('host'|'guest'|null), `character`, `code`, `inviteLink`, `latency`, `isAuthority` (true in solo play and for the host),
`send(type,data)` and `on(type,fn)->off` for other systems' own messages (plain JSON; treat what arrives as untrusted).

Events: `mp:connected{role,character}` `mp:interrupted` `mp:disconnected{reason}`.

## Shared now
Both characters' movement, heading and health, harm to a partner, time, weather, money. Friendly fire is off. Characters cannot be switched during co-op.

## Not shared yet
Vehicles, townspeople, traffic, police and heat, weapons and shots, missions, inventory, saves. Each player would see their own version of these.
They come in that order as the systems reach main.

## Needed from other systems
1. **player**: `setPartnerControl('ai'|'remote')`. In 'remote', do not move or steer the partner; animate its rig from `partner.data.net`
   `{speed,crouch,aim,aimPitch,air,swim,limp}`.
2. **player**: a readable `motion` with the same fields for the active character.
3. **npc, traffic, law, encounters, missions**: spawn and decide only when `ctx.sys.multiplayer?.isAuthority !== false`.
4. **hud**: in co-op a menu must not stop the world for the other player.
5. **tools**: a fresh clone fails to build because git drops the empty `src/content` folder; create it when missing.

Until a player system is in the build, co-op uses two simple stand-in figures (`standin.js`). They are never created once it exists.
