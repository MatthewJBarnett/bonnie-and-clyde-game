import {Bank} from './bank.js';import {Mixer} from './mixer.js';import {Voices,updateListener,listener,NOOP} from './voices.js';import {Engine,tickEngines,engineSpec} from './engine.js';import {Space} from './space.js';import {Scene} from './scene.js';import {Ambience} from './ambience.js';import {Speaker,speech} from './voice.js';import {Director} from './director.js';import {resolve,meta} from './catalog.js';
import {MusicPlayer,PIECES,stinger,stingerBuffers,moodOf} from './music/player.js';import {STINGERS} from './music/pieces.js';
const NOENG={update(){},stop(){},setVolume(){}};
let S=null;
function create(ctx){
 const AC=globalThis.AudioContext||globalThis.webkitAudioContext;
 S={ctx,ac:null,mixer:null,bank:null,engines:new Set(),quality:ctx.quality,listener,vols:{master:.8,music:.6,sfx:.9,voice:.9},unknown:new Map(),log:null,radioOn:false,
  running:()=>S.ac!==null&&(S.offline||S.ac.state==='running'),slow:()=>ctx.timeScale<.95?.5+.5*Math.max(.1,ctx.timeScale):1,occluded:p=>S.space.occlusion(p)};
 S.extEngine=e=>{for(const g of S.engines)if(g.ext&&g.e===e)return g;return null};S.raw=(n,o)=>{S.log?.push(n);return S.voices.play(n,o)};S.sting=n=>{if(!S.running())return;for(const z of stingerBuffers(S.bank,n))if(z)S.bank.request(z.name,z.v,1);S.mixer.duck(.7,3.2,'music');stinger(S.ac,S.bank,n,S.mixer.bus.music.vol,S.ac.currentTime+.06);S.log?.push('sting:'+n)};
 S.musicAt=(m,o)=>S.director.diegetic(m,o);S.voices=new Voices(S);S.space=new Space(S);S.ambience=new Ambience(S);S.speaker=new Speaker(S);S.director=new Director(S);S.scene=new Scene(S);
 if(!AC||typeof AudioBuffer==='undefined'){S.off=true;S.bank={exists:()=>false,variants:()=>0,isLoop:()=>false,tick(){}};return}
 try{S.bank=new Bank();S.bank.preload();for(const m of['v8','a4'])for(let i=0;i<4;i++)for(const w of['on','off'])S.bank.request('eng_'+m+'_'+i+'_'+w,0,2);for(const k of Object.keys(STINGERS))for(const z of stingerBuffers(S.bank,k))if(z)S.bank.request(z.name,z.v,2)}catch(e){ctx.reportError('audio:bank',e);S.off=true;return}
 const wake=()=>{if(S.off)return;if(!S.ac){try{S.ac=new AC({latencyHint:'interactive'});S.mixer=new Mixer(S.ac,S.bank,S.quality);Object.assign(S.mixer.vol,S.vols);S.mixer.applyVolumes(0);S.mixer.setSpace('open',.55);S.ac.onstatechange=()=>{if(S.ac.state==='interrupted')S.ac.resume?.().catch?.(()=>{})}}catch(e){S.ac=null;S.off=true;console.warn('audio unavailable: '+e.message);return}}if(S.ac.state==='suspended'&&!document.hidden)S.ac.resume()?.catch?.(()=>{})};
 S.wake=wake;for(const e of['pointerdown','mousedown','keydown','touchend'])addEventListener(e,wake,{capture:true,passive:true});if(navigator.userActivation?.hasBeenActive)wake();
 document.addEventListener('visibilitychange',()=>{if(!S.ac)return;(document.hidden?S.ac.suspend():S.ac.resume())?.catch?.(()=>{})});
}
const FAM=n=>/^gun_(?!dry|cock)/.test(n)?'gun':/^explosion/.test(n)?'explosion':/^crash/.test(n)?'crash':/^door_/.test(n)?'door':/^car_(starter|catch)/.test(n)?'starter':/^(punch|bat_hit|stab)/.test(n)?'punch':/^whoosh/.test(n)?'swing':/^hurt/.test(n)?'hurt':/^die/.test(n)?'die':/^impact|^ricochet/.test(n)?'impact':/^(cash|coins|money)/.test(n)?'money':/^(crate|glass|bottle)/.test(n)?'prop':/^body_fall/.test(n)?'fall':/^pickup/.test(n)?'pickup':/^paper/.test(n)?'paper':/^ui_star/.test(n)?'star':/^ui_note/.test(n)?'note':null;
const safe=(name,fn,dflt)=>(...a)=>{try{const r=fn(...a);return r===undefined?dflt:r}catch(e){S.ctx.reportError('audio:'+name,e);return dflt}};
function api(ctx){
 const play=(name,o={})=>{if(S.off||!name)return NOOP;const r=resolve(name,n=>S.bank.exists(n));if(!r){S.unknown.set(name,(S.unknown.get(name)||0)+1);return NOOP}if(r.guess)S.unknown.set(name,(S.unknown.get(name)||0)+1);
  if(r.sting){S.scene.mark(r.sting,null);S.sting(r.sting);return NOOP}let n=r.n.length>1?r.n[Math.floor(Math.random()*r.n.length)]:r.n[0];const pos=o.pos||o.entity?.pos;if(o.pos&&!Number.isFinite(o.pos.x+o.pos.z))return NOOP;const fam=FAM(n);if(fam)S.scene.mark(fam,pos);
  if(/^step_|^hoof/.test(n)&&pos&&S.scene.npcSteps){const p=ctx.sys.player;if(p?.entity&&(!p.partner||Math.hypot(p.partner.pos.x-pos.x,p.partner.pos.z-pos.z)>3)&&Math.hypot(p.entity.pos.x-pos.x,p.entity.pos.z-pos.z)>3)S.scene.npcSteps=false}
  if(n==='siren'&&o.loop)S.scene.extSiren=true;if(/^train_(loop|wheels)/.test(n)&&o.loop)S.scene.extTrain=true;if(/^thunder/.test(n))S.lastThunder=ctx.elapsed;
  if(fam==='gun'&&!o.loop&&S.running()){const pl=ctx.sys.player?.entity;return S.scene.gun(n,{...o,pos,mine:pos&&pl&&Math.hypot(pl.pos.x-pos.x,pl.pos.z-pos.z)<2.2})||NOOP}if(fam==='explosion'&&!o.loop&&S.running()&&pos)return S.scene.explosion(pos,n==='explosion_small'?3:o.radius||7)||NOOP;
  S.log?.push(n);return S.voices.play(n,o)};
 return{
  play:safe('play',play,NOOP),
  engine:safe('engine',e=>{if(S.off||!e)return NOENG;S.scene.managed.add(e);const k=S.scene.cars.get(e);if(k?.eng){k.eng.stop();k.eng=null}for(const g of S.engines)if(g.e===e&&!g.dead)return g;const g=new Engine(S,e);g.ext=true;return g.dead?NOENG:g},NOENG),
  music:safe('music',(n,o)=>{if(!S.off)S.director.set(n,o||{})}),
  ambience:safe('ambience',(n,v)=>{if(!S.off)S.ambience.set(n,v)}),
  setVolumes:safe('volumes',v=>{for(const k of['master','music','sfx','voice'])if(v?.[k]!==undefined&&Number.isFinite(+v[k]))S.vols[k]=Math.min(1,Math.max(0,+v[k]));if(S.mixer){Object.assign(S.mixer.vol,S.vols);S.mixer.applyVolumes()}}),
  getVolumes:()=>({...S.vols}),
  say:safe('say',(s,t,o)=>S.off?(t?speech(t).dur:0):S.speaker.say(s,t,o),0),stopSpeech:safe('stopSpeech',()=>S.speaker.stopAll()),
  duck:safe('duck',(a=.5,s=1)=>{S.mixer?.duck(a,s)}),
  // --- additions
  musicAt:safe('musicAt',(m,o)=>S.off?NOOP:S.musicAt(m,o||{}),NOOP),
  radio:safe('radio',(m,o)=>{if(S.off)return NOOP;S.radio?.stop(.25);S.radio=null;S.radioOn=!!m;if(!m)return NOOP;S.raw('radio_tune',{volume:.7,entity:o?.entity});return S.radio=S.musicAt(m,{radio:true,range:45,...o})},NOOP),
  stinger:safe('stinger',n=>{if(!S.off){S.scene.mark(n,null);S.sting(n)}}),setIntensity:v=>{S.intensity=v==null?undefined:Math.min(1,Math.max(0,+v))},concuss:safe('concuss',k=>{S.mixer?.concuss(k)}),
  hornFor:e=>engineSpec(e?.data?.model)?.[5]||null,autoMusic:b=>{S.director.autoOn=!!b;if(!b&&S.director.explicit===null)S.director._go(null,1)},autoAmbience:b=>{S.noAutoAmbience=!b},setVoiceStyle:v=>{S.speaker.style=v},
  has:n=>!S.off&&!!resolve(n,x=>S.bank.exists(x)),names:()=>S.off?[]:Object.keys(S.bank.S.recipes).filter(n=>!/^(ins|syl|eng|ir)_/.test(n)),moods:Object.keys(PIECES),
  get unlocked(){return S.running()},get mood(){return S.director.cur?.name||S.director.want?.mood||null},get moodTitle(){const m=S.director.cur?.name;return m?PIECES[m].title:null},get space(){return S.space.name},
  debug:{get S(){return S},log(on=true){S.log=on?[]:null;return S.log},unknown:()=>Object.fromEntries(S.unknown),stats:()=>S.off?{off:true}:{state:S.ac?.state||'locked',voices:S.voices.all.length,sounding:S.voices.all.filter(v=>v.src).length,engines:[...S.engines].filter(e=>e.src).length,buffers:S.bank.buf.size,MB:+(S.bank.bytes/1e6).toFixed(1),queued:S.bank.pend.size,mood:S.director.cur?.name||null,section:S.director.cur?.section,notes:S.director.cur?.live.size||0,space:S.space.name,reduction:S.mixer?.limiter.reduction},
   // Renders a mood through the real mixer without playing it (tests, previews)
   async renderMusic(mood,sec=20,{intensity=.6,startIdx=0,seed=1,sr=32000}={}){const ac=new OfflineAudioContext(2,Math.ceil(sec*sr),sr),mx=new Mixer(ac,S.bank,'high');Object.assign(mx.vol,{master:.8,music:.6});mx.applyVolumes(0);mx.initMusicReverb();const p=new MusicPlayer(ac,{...proxy(S.bank)},mx.bus.music.in,mx.mrev);p.intensity=intensity;p.cap=1e6;p.start(moodOf(mood),{fade:.02,at:.05,seed,startIdx});p.pump(0,sec);return ac.startRendering()},meta}}}
// a view of the bank that always renders on demand
const proxy=b=>({zoneFor:(k,m)=>b.zoneFor(k,m),request(){},has:()=>true,get:(n,v)=>b.renderNow(n,v),renderNow:(n,v)=>b.renderNow(n,v)});
export default{id:'audio',order:14,loading:'Tuning the band',runWhenPaused:true,
 init(ctx){create(ctx);return api(ctx)},
 update(dt,ctx){if(S.off)return;const real=ctx.realDt||dt;S.bank.tick();if(!S.ac)return;const pl=ctx.sys.player;const md=pl?.cameraRig?.mode;S.inCarView=!!pl?.inVehicle&&(md==='first'||md==='hood');
  if(!ctx.paused){updateListener(ctx.camera,dt);S.space.update(dt)}if(!S.running()){S.scene.pending.length=0;return}
  if(!ctx.paused){S.scene.update(dt);S.ambience.update(dt);tickEngines(S,dt)}S.voices.update(real);S.director.update(real);
  if(ctx.paused!==S.wasPaused){S.wasPaused=ctx.paused;S.mixer.bus.music.in.gain.setTargetAtTime(ctx.paused?.5:1,S.ac.currentTime,.2)}S.mixer.update(real,{paused:ctx.paused,slow:ctx.timeScale})}
};
