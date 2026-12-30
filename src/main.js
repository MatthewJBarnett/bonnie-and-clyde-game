import * as THREE from 'three';
import {createBus,reportError} from './core/bus.js';
import {createEntities} from './core/entities.js';
import {createInput} from './core/input.js';
import {newState} from './core/state.js';
import {rng} from './core/rng.js';
import {createAssets} from './core/assets.js';
import {fallbackWorld,fallbackPhysics} from './core/fallbacks.js';
import {systems,content} from 'virtual:registry';
const params=new URLSearchParams(location.search);const has=k=>params.has(k)||(globalThis.__opts?.[k]!==undefined);
const canvas=document.getElementById('game');
const test=has('test');
const renderer=new THREE.WebGLRenderer({canvas,antialias:!test,powerPreference:'high-performance',preserveDrawingBuffer:test});
renderer.setSize(innerWidth,innerHeight);renderer.setPixelRatio(test?1:Math.min(devicePixelRatio,1.75));
const scene=new THREE.Scene(),camera=new THREE.PerspectiveCamera(60,innerWidth/innerHeight,.1,4500);camera.position.set(-720,6,1215);camera.lookAt(-720,1.5,1195);
const bus=createBus();
const ctx={THREE,assets:createAssets(reportError),renderer,scene,camera,canvas,ui:document.getElementById('ui'),bus,entities:createEntities(bus),input:createInput(canvas),state:newState(),rng:rng(Date.now()>>>0),makeRng:rng,sys:{},content,
 quality:globalThis.__opts?.quality||params.get('quality')||(test?'low':'high'), // low|medium|high|ultra
 test,elapsed:0,frame:0,paused:false,timeScale:1,
 render:()=>renderer.render(scene,camera), // the render system replaces this with its post-processing pipeline
 newState,reportError};
globalThis.__game={ctx,step,errors:globalThis.__errors||=[],ready:false,manual:has('manual'),perf:{}};
addEventListener('error',e=>reportError('window',e.error||e.message));addEventListener('unhandledrejection',e=>reportError('promise',e.reason));
const list=[...systems].sort((a,b)=>(a.order??50)-(b.order??50));
const bar=document.getElementById('loadbar'),msg=document.getElementById('loadmsg');
async function boot(){let i=0;
 if(!list.some(s=>s.id==='world'))ctx.sys.world=fallbackWorld(ctx);if(!list.some(s=>s.id==='physics'))ctx.sys.physics=fallbackPhysics(ctx);
 if(!list.some(s=>s.id==='render')){scene.add(new THREE.HemisphereLight(0xcfe0ff,0x6b5a3a,1.4));const d=new THREE.DirectionalLight(0xfff0d8,2.5);d.position.set(60,90,30);scene.add(d);scene.background=new THREE.Color(0xa9c0d0)}
 for(const s of list){if(msg)msg.textContent=s.loading||s.id;if(bar)bar.style.width=(100*i++/list.length)+'%';await new Promise(r=>setTimeout(r));
  try{const t=performance.now();ctx.sys[s.id]=(await s.init(ctx))||{};globalThis.__game.perf['init:'+s.id]=performance.now()-t}catch(e){reportError('init:'+s.id,e);s.failed=true;
   if(s.id==='world')ctx.sys.world=fallbackWorld(ctx);if(s.id==='physics')ctx.sys.physics=fallbackPhysics(ctx)}}
 for(const s of list)if(!s.failed)try{await s.ready?.(ctx)}catch(e){reportError('ready:'+s.id,e)}
 document.getElementById('loading')?.remove();globalThis.__game.ready=true;bus.emit('game:ready');if(!globalThis.__game.manual)requestAnimationFrame(loop)}
let last=0;function loop(t){requestAnimationFrame(loop);const dt=Math.min(.05,(t-last)/1000||.016);last=t;tick(dt,true)}
function tick(real,draw){const dt=ctx.paused?0:real*ctx.timeScale;ctx.elapsed+=dt;ctx.frame++;ctx.realDt=real;const P=globalThis.__game.perf;
 for(const s of list){if(s.failed||!s.update||(ctx.paused&&!s.runWhenPaused))continue;const t=performance.now();try{s.update(dt,ctx)}catch(e){reportError('update:'+s.id,e)}P[s.id]=(P[s.id]||0)*.95+(performance.now()-t)*.05}
 ctx.entities._tick();if(draw)try{ctx.render()}catch(e){reportError('render',e)}ctx.input._end()}
function step(n=1,dt=1/30,draw=true){for(let i=0;i<n;i++)tick(dt,draw&&i===n-1);return globalThis.__errors.length}
addEventListener('resize',()=>{camera.aspect=innerWidth/innerHeight;camera.updateProjectionMatrix();renderer.setSize(innerWidth,innerHeight);bus.emit('resize',{w:innerWidth,h:innerHeight})});
boot();
