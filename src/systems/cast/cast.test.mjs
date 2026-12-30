// node --test src/systems/cast/cast.test.mjs
import test from 'node:test';import assert from 'node:assert/strict';import {ROSTER,MAX_PLAYERS} from './roster.js';import cast from './index.js';
const IDS='clyde bonnie buck blanche dillinger floyd nelson kelly ma_barker st_clair'.split(' '); // docs/ARCHITECTURE.md, "Playable cast"
test('the ten agreed characters, each complete and none stronger overall',()=>{assert.deepEqual(ROSTER.map(c=>c.id).sort(),[...IDS].sort());assert.equal(MAX_PLAYERS,6);
 for(const c of ROSTER){assert.equal(Object.values(c.skills).reduce((a,b)=>a+b),15,c.id);assert.ok(Object.values(c.skills).every(v=>v>=1&&v<=5),c.id);
  assert.ok(c.name&&c.role&&c.bio&&c.style&&c.special.name&&c.special.cooldown>c.special.duration,c.id);assert.ok(c.move.crouch<c.move.run&&c.move.walk<c.move.run&&c.move.run<c.move.sprint,c.id);assert.ok(Object.values(c.mods).every(v=>v>0&&v!==1),c.id)}});
test('no two characters play the same',()=>{const seen=new Set();for(const c of ROSTER){const k=JSON.stringify(c.skills)+Object.keys(c.mods).sort();assert.ok(!seen.has(k),c.id);seen.add(k)}});
test('api answers for unknown characters and mods',()=>{const a=cast.init({});assert.equal(a.mod('nelson','hotwireSpeed'),2);assert.equal(a.mod('nelson','nothing'),1);assert.equal(a.mod('hamer','noise'),1);assert.equal(a.skills('hamer'),null);assert.equal(a.has('clyde'),false)});
