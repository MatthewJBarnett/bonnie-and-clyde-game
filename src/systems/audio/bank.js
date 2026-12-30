import {makeSynth,workerSource} from './synth.js';
// Synthesised sample bank. Buffers are rendered in a Web Worker the first time they are wanted; the main thread can render
// one immediately when a short sound is needed before the worker has delivered it.
const CAP=130e6;
export class Bank{
 constructor(){this.S=makeSynth();this.buf=new Map();this.pend=new Set();this.q=[[],[],[]];this.busy=0;this.id=0;this.jobs=new Map();this.bytes=0;this.clock=0;this.eager=new Set();
  try{const url=URL.createObjectURL(new Blob([workerSource()],{type:'text/javascript'}));this.w=new Worker(url);this.w.onmessage=e=>this._done(e.data);this.w.onerror=e=>{e.preventDefault?.();this._workerFailed()};this.url=url}catch{this.w=null}}
 _workerFailed(){this.w?.terminate();this.w=null;for(const{name,v}of this.jobs.values())this.q[0].push([name,v]);this.jobs.clear();this.busy=0}
 exists(n){return !!this.S.recipes[n]}variants(n){return this.S.recipes[n]?.[0]||0}isLoop(n){return !!this.S.recipes[n]?.[3]?.includes('l')}
 key(n,v){return n+'#'+v}
 has(n,v=0){return this.buf.has(n+'#'+v)}
 get(n,v=0){const e=this.buf.get(n+'#'+v);if(!e){this.request(n,v,0);return null}e.at=++this.clock;return e.b}
 request(n,v=0,pri=2){const k=n+'#'+v;if(this.buf.has(k)||!this.S.recipes[n])return;if(this.pend.has(k)){if(pri===0&&!this.jobs.has(k))this.q[0].push([n,v]);return}this.pend.add(k);this.q[pri].push([n,v]);this._feed()}
 _next(){for(const q of this.q)while(q.length){const j=q.shift();if(!this.buf.has(j[0]+'#'+j[1])&&!this.jobs.has(j[0]+'#'+j[1]))return j}return null}
 _feed(){while(this.w&&this.busy<3){const j=this._next();if(!j)return;const k=j[0]+'#'+j[1];this.jobs.set(k,{name:j[0],v:j[1]});this.busy++;this.w.postMessage({id:k,name:j[0],v:j[1]})}}
 _done(m){this.busy--;this.jobs.delete(m.id);if(m.error||!m.data){this.pend.delete(m.id)}else this._store(m.id,m.data,m.sr);this._feed()}
 _store(k,data,sr){this.pend.delete(k);if(this.buf.has(k))return this.buf.get(k).b;let b;try{b=new AudioBuffer({length:data.length,sampleRate:sr,numberOfChannels:1});b.copyToChannel(data,0)}catch{return null}this.buf.set(k,{b,at:++this.clock});this.bytes+=data.length*4;if(this.bytes>CAP)this._evict();return b}
 _evict(){const l=[...this.buf].filter(([k])=>!this.eager.has(k)).sort((a,b)=>a[1].at-b[1].at);for(const[k,e]of l){if(this.bytes<CAP*.75||this.clock-e.at<150)break;this.bytes-=e.b.length*4;this.buf.delete(k)}}
 // synchronous render, for short sounds only
 renderNow(n,v=0){const k=n+'#'+v,e=this.buf.get(k);if(e)return e.b;const o=this.S.render(n,v);return o?this._store(k,o.data,o.sr):null}
 // called once per frame: without a worker the queue is drained here within a small time budget
 tick(ms=3){if(this.w)return;const t=performance.now();while(performance.now()-t<ms){const j=this._next();if(!j)return;this.pend.delete(j[0]+'#'+j[1]);this.renderNow(j[0],j[1])}}
 preload(){for(const n in this.S.recipes){const r=this.S.recipes[n];if(r[3]?.includes('e'))for(let v=0;v<r[0];v++){this.eager.add(n+'#'+v);this.request(n,v,2)}}}
 zoneFor(k,m){if(k.startsWith('drm_')){const n=this.variants(k);if(!n)return null;const v=this._dv=((this._dv||0)+1)%n;return{name:k,v,midi:0}}const z=this.S.meta.zones[k];if(!z)return null;const top=z[0]+3*Math.floor((z[1]-z[0])/3);const mz=Math.max(z[0],Math.min(top,z[0]+3*Math.round((m-z[0])/3)));
  return{name:'ins_'+k+'_'+mz,v:0,midi:mz,rel:/piano|guitar|dobro|bass|banjo/.test(k)?.16:/organ|strings/.test(k)?.2:.09}}
 dispose(){this.w?.terminate();if(this.url)URL.revokeObjectURL(this.url)}
}
