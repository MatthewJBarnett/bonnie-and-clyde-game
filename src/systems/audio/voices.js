import {meta} from './catalog.js';
const clamp=(v,a,b)=>v<a?a:v>b?b:v;const SOS=343;
export const listener={x:0,y:0,z:0,rx:1,rz:0,fx:0,fz:-1,vx:0,vy:0,vz:0,fresh:true};
export function updateListener(cam,dt){cam.updateMatrixWorld();const l=listener,e=cam.matrixWorld.elements,x=e[12],y=e[13],z=e[14];if(!l.fresh&&dt>0){const k=1/dt,vx=(x-l.x)*k,vy=(y-l.y)*k,vz=(z-l.z)*k;if(vx*vx+vy*vy+vz*vz<12000){l.vx+=(vx-l.vx)*.2;l.vy+=(vy-l.vy)*.2;l.vz+=(vz-l.vz)*.2}else l.vx=l.vy=l.vz=0}l.fresh=false;l.x=x;l.y=y;l.z=z;l.rx=e[0];l.rz=e[2];const n=Math.hypot(l.rx,l.rz)||1;l.rx/=n;l.rz/=n;l.fx=-e[8];l.fz=-e[10]}
export const distTo=p=>Math.hypot(p.x-listener.x,p.y-listener.y,p.z-listener.z);
export const atten=(d,r,m)=>{if(d>=m)return 0;const g=d<=r?1:r/(r+1.15*(d-r)),f=(d-m*.6)/(m*.4);return f>0?g*(1-f)*(1-f):g};
// The gain/filter/pan strip shared by one-shots, loops and engines
export class Strip{
 constructor(ac,mixer,bus,send){this.ac=ac;this.f=ac.createBiquadFilter();this.f.type='lowpass';this.f.Q.value=.4;this.g=ac.createGain();this.g.gain.value=0;this.p=ac.createStereoPanner?ac.createStereoPanner():null;this.f.connect(this.g);const o=this.p||this.g;if(this.p)this.g.connect(this.p);o.connect(mixer.bus[bus].in);if(send>0){this.s=ac.createGain();this.s.gain.value=send;this.g.connect(this.s);this.s.connect(mixer.rev)}this.G=this.F=-1;this.P=9;this.occ=0;this.occT=0}
 // place the strip in the world; instant=true at the start of a sound
 place(pos,vol,m,instant,t){const l=listener,dx=pos.x-l.x,dy=pos.y-l.y,dz=pos.z-l.z,d=Math.sqrt(dx*dx+dy*dy+dz*dz);this.d=d;const o=this.occ;const g=vol*atten(d,m.r,m.m)*(1-o*.55);const h=Math.max(d,.01),side=(dx*l.rx+dz*l.rz)/h,front=(dx*l.fx+dz*l.fz)/h,near=clamp(d/Math.max(1.5,m.r*.4),0,1);
  const pan=clamp(side*.82*near,-.9,.9);let fc=20000*Math.exp(-d/(170+m.r*4));if(front<0)fc*=1+front*.35;if(o>0)fc=Math.min(fc,20000)*(1-o)+Math.min(fc,750)*o;fc=clamp(fc,280,20000);this._set(g,pan,fc,instant,t)}
 flat(vol,pan,instant,t){this.d=0;this._set(vol,pan||0,20000,instant,t)}
 _set(g,pan,fc,instant,t){if(instant){this.g.gain.setValueAtTime(g,t);this.p?.pan.setValueAtTime(pan,t);this.f.frequency.setValueAtTime(fc,t)}else{if(Math.abs(g-this.G)>.01*Math.max(this.G,.02))this.g.gain.setTargetAtTime(g,t,.04);else g=this.G;if(this.p&&Math.abs(pan-this.P)>.015)this.p.pan.setTargetAtTime(pan,t,.04);else pan=this.P;if(Math.abs(fc-this.F)>this.F*.04)this.f.frequency.setTargetAtTime(fc,t,.06);else fc=this.F}this.G=g;this.P=pan;this.F=fc}
 free(){this.f.disconnect();this.g.disconnect();this.p?.disconnect();this.s?.disconnect()}
}
export const doppler=(pos,vel)=>{const l=listener,dx=pos.x-l.x,dy=pos.y-l.y,dz=pos.z-l.z,d=Math.sqrt(dx*dx+dy*dy+dz*dz);if(d<1.5)return 1;const v=((vel.x-l.vx)*dx+(vel.y-l.vy)*dy+(vel.z-l.vz)*dz)/d;return clamp(SOS/(SOS+clamp(v,-90,90)),.75,1.35)};
const NOOP={stop(){},setVolume(){},setPitch(){},setPos(){},playing:false};
const ZERO={x:0,y:0,z:0};
export class Voices{
 constructor(S){this.S=S;this.all=[];this.last=new Map();this.max=S.quality==='low'?36:S.quality==='medium'?48:64;this.rot=0;this.vi=0}
 // o:{pos,entity,volume,pitch,loop,delay,bus,pan,occlude,fade,offset,silentPrio}
 play(name,o={}){const S=this.S,bank=S.bank,loop=!!o.loop,m=meta(name);if(!bank.exists(name))return NOOP;
  if(!loop){if(!S.running())return NOOP;const pos=o.pos||o.entity?.pos;let d=0;if(pos){d=distTo(pos);if(d>m.m)return NOOP}const now=S.ac.currentTime;const lk=this.last.get(name);if(lk!==undefined&&now-lk<m.cd&&!(o.delay>0))return NOOP;this.last.set(name,now);
   let same=0,old=null;for(const v of this.all)if(v.name===name){same++;if(!old||v.t0<old.t0)old=v}if(same>=m.lim&&old)old.kill(.03);if(this.all.length>=this.max&&!this._steal(m.pr))return NOOP}
  const v=new Voice(this,name,o,loop,m);if(loop){this.all.push(v);v.tick(true)}else{if(!v.start())return NOOP;this.all.push(v)}return v}
 _steal(pr){let w=null,s=1e9;for(const v of this.all){if(v.loop||v.m.pr>pr)continue;const k=v.m.pr+(v.strip?.G||0)*4;if(k<s){s=k;w=v}}if(!w)return false;w.kill(.02);return true}
 update(dt){const a=this.all;this.frame=(this.frame||0)+1;for(let i=a.length-1;i>=0;i--){const v=a[i];if(v.dead){a[i]=a[a.length-1];a.pop();continue}if((i+this.frame)%2===0||v.fresh)v.tick(false)}
  // occlusion: two rays per frame, round robin
  const ph=this.S.ctx.sys.physics;if(ph?.raycast)for(let k=0;k<2&&a.length;k++){const v=a[this.rot++%a.length];if(v.strip&&v.pos&&!v.dead&&v.o.occlude!==false&&v.strip.d>3&&v.strip.d<260)v.strip.occ+=(this.S.occluded(v.pos)-v.strip.occ)*(v.loop?.5:1)}}
 stopAll(f=.05){for(const v of this.all)v.kill(f)}
}
class Voice{
 constructor(M,name,o,loop,m){this.M=M;this.name=name;this.o=o;this.loop=loop;this.m=(o.ref||o.range)?{...m,r:o.ref||m.r,m:o.range||m.m}:m;this.vol=o.volume??1;this.pitch=(o.pitch??1)*(m.p&&!loop?1+(Math.random()*2-1)*m.p:1);this.entity=o.entity||null;const p=o.pos||o.entity?.pos;this.pos=p?{x:p.x,y:(p.y||0)+(o.entity?1:0),z:p.z}:null;this.t0=0;this.dead=false;this.fresh=true;this.playing=true;this.vel=o.entity?.vel||ZERO}
 _pick(){const b=this.M.S.bank,n=b.variants(this.name);let v=(this.M.vi=(this.M.vi+1+(Math.random()<.4?1:0))%997)%n;if(!b.has(this.name,v))for(let i=0;i<n;i++)if(b.has(this.name,i)){b.request(this.name,v,1);v=i;break}return v}
 start(){const S=this.M.S,ac=S.ac,v=this._pick();let buf=S.bank.get(this.name,v);if(!buf){if(this.loop)return false;buf=S.bank.renderNow(this.name,v);if(!buf)return false}
  const now=ac.currentTime;let t=now+(this.o.delay||0);if(this.pos&&this.m.delay&&!this.loop)t+=Math.min(2.5,Math.max(0,distTo(this.pos)-12)/343);
  const s=this.src=ac.createBufferSource();s.buffer=buf;s.loop=this.loop;this.strip=new Strip(ac,S.mixer,this.o.bus||this.m.b,this.m.s*(this.o.send??1));if(this.pos&&this.o.occlude!==false&&!this.loop&&this.m.m>30&&distTo(this.pos)>4)this.strip.occ=S.occluded(this.pos);
  s.playbackRate.value=this.rate=this.pitch*S.slow();s.connect(this.strip.f);const V=this.vol*this.m.v;
  if(this.loop){this.strip._set(0,0,20000,true,now);s.start(t,Math.random()*buf.duration)}else{this.pos?this.strip.place(this.pos,V,this.m,true,now):this.strip.flat(V,this.o.pan,true,now);s.start(t,this.o.offset||0)}
  this.t0=now;this.fresh=!!this.loop;s.onended=()=>{if(this.src===s){this._free();if(!this.loop)this.dead=true,this.playing=false}};return true}
 _free(){this.src=null;this.strip?.free();this.strip=null}
 tick(){if(this.dead)return;const S=this.M.S;if(this.entity){if(this.entity.removed&&this.loop){this.kill(.2);return}const p=this.entity.pos;this.pos.x=p.x;this.pos.y=p.y+1;this.pos.z=p.z}
  if(this.loop&&!this.src){if(!S.running()||this.vol<=.001||(this.pos&&distTo(this.pos)>this.m.m))return;if(!this.start())return}if(!this.src)return;const t=S.ac.currentTime,V=this.vol*this.m.v;
  if(this.loop&&(this.vol<=.001||(this.pos&&distTo(this.pos)>this.m.m*1.06))){if(!this.off){this.off=t+.3;this.strip._set(0,this.strip.P,this.strip.F,false,t)}else if(t>this.off){const s=this.src;s.onended=null;try{s.stop()}catch{}this._free();this.off=0}return}this.off=0;
  if(this.pos)this.strip.place(this.pos,V,this.m,false,t);else this.strip.flat(V,this.o.pan,false,t);this.fresh=false;
  const r=this.pitch*S.slow()*(this.entity?doppler(this.pos,this.vel):this.mv?doppler(this.pos,this.mv):1);if(Math.abs(r-this.rate)>.004){this.rate=r;this.src.playbackRate.setTargetAtTime(r,t,.05)}}
 kill(f=.05){if(this.dead)return;this.dead=true;this.playing=false;const s=this.src,st=this.strip;if(!s)return;const t=this.M.S.ac.currentTime;this.src=null;this.strip=null;st.g.gain.cancelScheduledValues(t);st.g.gain.setTargetAtTime(0,t,Math.max(.005,f/3));s.onended=()=>st.free();try{s.stop(t+f+.02)}catch{st.free()}}
 stop(f){this.kill(typeof f==='number'?f:this.loop?.15:.04)}
 setVolume(v){this.vol=+v||0;if(!this.loop&&this.src)this.tick()}setPitch(p){this.pitch=Math.max(.05,+p||1)}
 setPos(p){if(!p)return;if(this.pos){const t=this.M.S.ctx.elapsed,d=t-(this.pt??-9);if(this.loop&&!this.entity&&d>.001){const k=1/d,x=(p.x-this.pos.x)*k,z=(p.z-this.pos.z)*k,ok=d<.3&&x*x+z*z<8000,v=this.mv||={x:0,y:0,z:0};v.x+=((ok?x:0)-v.x)*.3;v.z+=((ok?z:0)-v.z)*.3;this.pt=t}this.pos.x=p.x;this.pos.y=p.y;this.pos.z=p.z}else this.pos={x:p.x,y:p.y||0,z:p.z}}
}
export {NOOP};
