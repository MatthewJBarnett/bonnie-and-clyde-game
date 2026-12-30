import {melody,chords,midi} from './theory.js';import {PIECES,MOOD_ALIAS,STINGERS} from './pieces.js';import {rng as mkRng} from '../../../core/rng.js';
export {PIECES,MOOD_ALIAS};
const ready=new Map();
export function compile(name){let p=ready.get(name);if(p)return p;const d=PIECES[name];if(!d)return null;p={...d,name,secs:{}};for(const k in d.sections){const s=d.sections[k],be=s.beats||d.beats;const ch=chords(s.ch,be);const mel=s.mel?melody(s.mel,be):null;if(mel&&mel.length!==ch.length)throw new Error(name+'.'+k+': '+mel.length+' melody bars, '+ch.length+' chord bars');p.secs[k]={ch,mel,beats:be}}ready.set(name,p);return p}
export const moodOf=n=>PIECES[n]?n:MOOD_ALIAS[n]||null;
const NONE=[];
// Writes a piece bar by bar. No audio here, so it can be tested without a browser.
export class Composer{
 constructor(name,seed=1,startIdx=0){this.p=compile(name);this.r=mkRng(name+seed);this.idx=startIdx%this.p.form.length;this.barN=0;this.mem={};this.passes={};this.total=0}
 next(intensity=.5){const p=this.p,sec=p.form[this.idx],S=p.secs[sec],n=S.ch.length,ev=[],bar=this.barN,sw=p.swing||0;
  const follow=()=>{if(bar+1<n)return S.ch[bar+1][0].c;const i=this.idx+1<p.form.length?this.idx+1:p.loop;return p.secs[p.form[i]].ch[0][0].c};
  // swing moves the off-beat eighth from .5 towards 2/3
  const w=t=>{const f=t-Math.floor(t);return Math.abs(f-.5)<.02&&sw?t+(sw>.5?sw-.5:sw*.5):t};
  const b={sec,idx:this.idx,bar,nbars:n,beats:S.beats,chords:S.ch[bar],next:follow(),mel:S.mel?S.mel[bar]:NONE,r:this.r,I:intensity,mem:this.mem,pass:this.passes[sec]||0,total:this.total,
   on:(inst,t,m,d,v,o)=>{ev.push({k:inst,t:Math.max(0,w(t)+(this.r()-.5)*.014),m:Math.round(m),d:Math.max(.05,d),v,o})},dr:(k,t,v,tr)=>{ev.push({k:'drm_'+k,t:Math.max(0,w(t)+(this.r()-.5)*.008),m:0,d:1,v,o:null,tr})}};
  p.bar(b);this.total++;if(++this.barN>=n){this.barN=0;this.passes[sec]=b.pass+1;this.idx++;if(this.idx>=p.form.length){this.idx=p.loop||0;this.mem={}}}return{beats:S.beats,ev,sec}}}
const DEF={drums:[.8,0,.18]};
export class MusicPlayer{
 // out: destination node; send: reverb input or null
 constructor(ac,bank,out,send){this.ac=ac;this.bank=bank;this.g=ac.createGain();this.g.gain.value=0;this.g.connect(out);this.send=null;if(send){this.send=ac.createGain();this.send.connect(send);this.send.gain.value=0}this.strips={};this.live=new Set();this.queue=[];this.playing=false;this.intensity=.5;this.cap=200}
 strip(k){let s=this.strips[k];if(s)return s;const c=this.comp.p.mix[k.startsWith('drm_')?'drums':k]||DEF.drums,ac=this.ac;const g=ac.createGain();g.gain.value=c[0];const p=ac.createStereoPanner?ac.createStereoPanner():ac.createGain();if(p.pan)p.pan.value=c[1];g.connect(p);p.connect(this.g);if(this.send){const x=ac.createGain();x.gain.value=c[2]*(this.comp.p.room??.4)*1.3;p.connect(x);x.connect(this.send)}return this.strips[k]=g}
 start(name,{fade=1.5,seed=1,volume=1,at,startIdx=0,tempo=1}={}){this.name=name;this.comp=new Composer(name,seed,startIdx);this.tempo=tempo;this.vol=volume;this.gn=this.comp.p.gain||1;this.fadeIn=fade;this.playing=true;this.t=null;this.queue=[];this.startAt=at??null;for(let i=0;i<2;i++)this.compose();return this}
 compose(){const b=this.comp.next(this.intensity);for(const e of b.ev){const z=this.bank.zoneFor(e.k,e.m);e.z=z;if(z)this.bank.request(z.name,z.v,1)}this.queue.push(b)}
 // buffers of the first two bars present (or we waited long enough)?
 _ready(now){this.wait0??=now;if(now-this.wait0>4)return true;return this.queue[0].ev.every(e=>!e.z||this.bank.has(e.z.name,e.z.v))}
 pump(now,ahead=.7){if(!this.playing||this.stopping)return;if(this.t===null){if(!this.startAt&&!this._ready(now))return;this.t=this.startAt??now+.06;const g=this.g.gain;g.cancelScheduledValues(now);g.setValueAtTime(.0001,this.t);g.linearRampToValueAtTime(this.vol*this.gn,this.t+Math.max(.02,this.fadeIn));if(this.send){this.send.gain.setValueAtTime(0,this.t);this.send.gain.linearRampToValueAtTime(this.vol*this.gn,this.t+Math.max(.02,this.fadeIn))}}
  if(this.t<now-.05)this.t=now+.05;
  while(this.t<now+ahead){const b=this.queue.shift(),spb=60/(this.comp.p.bpm*this.tempo);for(const e of b.ev)this.note(e,this.t+e.t*spb,e.d*spb);this.t+=b.beats*spb;this.section=b.sec;this.compose()}}
 note(e,t,d){const z=e.z;if(!z)return;const buf=this.bank.get(z.name,z.v)||(z.alt&&this.bank.get(z.alt,0));if(!buf||this.live.size>this.cap)return;const ac=this.ac,s=ac.createBufferSource();s.buffer=buf;const g=ac.createGain(),o=e.o||NONE,v=Math.min(1.2,e.v),base=Math.pow(2,((z.name.startsWith('drm_')?(e.tr||0):e.m-z.midi))/12);
  s.playbackRate.setValueAtTime(o.sl?base*Math.pow(2,o.sl/12):base,t);if(o.sl)s.playbackRate.exponentialRampToValueAtTime(base,t+Math.min(.09,d*.4));
  const a=g.gain,att=o.att||0;if(att){a.setValueAtTime(0,t);a.linearRampToValueAtTime(v,t+Math.min(att,d*.7))}else a.setValueAtTime(v,t);let end;
  if(z.name.startsWith('drm_'))end=t+buf.duration/base;else{const rel=o.rel||z.rel;end=Math.min(t+d,t+buf.duration/base-.13);if(end<t+.03)end=t+.03;a.setValueAtTime(v,end);a.setTargetAtTime(0,end,rel/3);end+=rel*1.4}
  s.connect(g);g.connect(this.strip(e.k));s.start(t);s.stop(end);this.live.add(s);s.onended=()=>{this.live.delete(s);g.disconnect()}}
 setVolume(v,tc=.3){this.vol=v;const n=this.ac.currentTime;if(this.stopping||this.t===null)return;for(const p of[this.g.gain,this.send?.gain])if(p){p.cancelScheduledValues(n);p.setTargetAtTime(v*this.gn,n,tc)}}
 stop(fade=1.5){if(this.stopping)return;this.stopping=true;const n=this.ac.currentTime;for(const p of[this.g.gain,this.send?.gain])if(p){p.cancelScheduledValues(n);p.setTargetAtTime(0,n,Math.max(.02,fade/3.5))}this.deadAt=n+fade+.3}
 dispose(){for(const s of this.live)try{s.onended=null;s.stop()}catch{}this.live.clear();this.playing=false;this.g.disconnect();this.send?.disconnect()}}
export function stinger(ac,bank,name,out,t){const s=STINGERS[name];if(!s)return 0;const k=60/s.bpm,g=ac.createGain();g.gain.value=.5;g.connect(out);let end=0;const mix={fiddle:.6,banjo:.8,strings:.5,trombone:.6,mute:.4,whistle:.35,cello:.8,tuba:.9};
 const hit=(z,at,d,v,m,o)=>{const buf=bank.get(z.name,z.v)||bank.renderNow(z.name,z.v);if(!buf)return;const b=ac.createBufferSource(),a=ac.createGain();b.buffer=buf;const r=m==null?1:Math.pow(2,(m-z.midi)/12);b.playbackRate.setValueAtTime(o?.sl?r*Math.pow(2,o.sl/12):r,at);if(o?.sl)b.playbackRate.exponentialRampToValueAtTime(r,at+.08);const e=m==null?at+buf.duration:Math.min(at+d,at+buf.duration/r-.1);if(o?.att){a.gain.setValueAtTime(0,at);a.gain.linearRampToValueAtTime(v,at+o.att)}else a.gain.setValueAtTime(v,at);a.gain.setValueAtTime(v,Math.max(e,at+(o?.att||0)));a.gain.setTargetAtTime(0,Math.max(e,at+(o?.att||0)),.12);b.connect(a);a.connect(g);b.start(at);b.stop(e+.6);end=Math.max(end,e+.6);b.onended=()=>a.disconnect()};
 for(const[i,b,n,d,v,o]of s.n){const m=midi(n);hit(bank.zoneFor(i,m),t+b*k,d*k,v*(mix[i]??.8),m,o)}for(const[n,b,v]of s.d)hit(bank.zoneFor('drm_'+n,0),t+b*k,1,v*.8,null);setTimeout(()=>g.disconnect(),Math.max(500,(end-ac.currentTime)*1000+500));return end-t}
export const stingerBuffers=(bank,name)=>{const s=STINGERS[name];return s?[...s.n.map(([i,,n])=>bank.zoneFor(i,midi(n))),...s.d.map(([n])=>bank.zoneFor('drm_'+n,0))]:[]};
