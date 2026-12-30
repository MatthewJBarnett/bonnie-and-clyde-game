import * as THREE from 'three';
import {createGround} from './ground.js';
import {createAtlas} from './atlas.js';
import {Forest} from './forest.js';
import {Cover} from './cover.js';
import {Trample,tickWind} from './mat.js';
export default{id:'nature',order:29,loading:'Growing the woods',async init(ctx){const G=createGround(ctx),map=createAtlas(ctx),tr=new Trample();const F=new Forest(ctx,G,map);F.update(ctx.camera.position,4000);const C=new Cover(ctx,G,map);return{forest:F,cover:C,G,_atlas:map,propTypes:[],tr}},
update(dt,ctx){const n=ctx.sys.nature,c=ctx.camera.position;tickWind(dt,ctx,c);n.forest.update(c,2);n.tr.center(c.x,c.z);n.tr.update(dt);n.cover.update(c,2)}};
