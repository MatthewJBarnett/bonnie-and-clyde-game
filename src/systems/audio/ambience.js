import {ambName} from './catalog.js';import {listener} from './voices.js';import {LOCATIONS} from '../../data/locations.js';
const clamp=(v,a,b)=>v<a?a:v>b?b:v,bump=(h,a,b,w=1)=>clamp(Math.min((h-a)/w,(b-h)/w),0,1);
// Beds chosen from hour, weather, town and ground, plus sounds that belong to places and stray events in the distance.
const PLACE={oilfield:['amb_oilfield',1.3,30,300],mine:['amb_mill',1,18,160],grain:['amb_mill',.7,14,140],speakeasy:['amb_saloon',.9,8,55,h=>h>=17||h<3],racetrack:['amb_crowd',.9,30,200,h=>h>=11&&h<19],train_station:['amb_crowd',.6,14,90,h=>h>=6&&h<22],cafe:['amb_crowd',.5,6,30,h=>h>=6&&h<21],dancehall:['amb_crowd',.9,12,90,h=>h>=19||h<1],docks:['amb_river',.9,25,150],bridge:['amb_river',.9,22,140],newspaper:['amb_mill',.35,8,45,h=>h>=8&&h<18]};
const JUKE={speakeasy:['speakeasy',h=>h>=18||h<3,.75],dancehall:['chase',h=>h>=19||h<1,.7],church:['church',(h,d)=>d%7===5&&h>=9&&h<12,.9]}; // 1 March 1932 was a Tuesday: Sundays are day%7===5
export class Ambience{
 constructor(S){this.S=S;this.manual=new Map();this.v=new Map();this.t=0;this.next=8;this.places=[];this.water=0;this.jt=0}
 set(name,vol=1){const n=ambName(name,x=>this.S.bank.exists(x));if(!n)return;if(vol==null)this.manual.delete(n);else this.manual.set(n,clamp(+vol||0,0,1.5))}
 clear(){this.manual.clear()}
 env(){const c=this.S.ctx,e=c.sys.environment;const h=e?.hour??c.state.time?.hour??12;return{h,day:e?.day??c.state.time?.day??0,w:e?.weather||c.state.weather||'clear',night:e?.isNight??(h<6||h>=20)}}
 update(dt){const S=this.S;if((this.t-=dt)<=0){this.t=.5;this.plan()}for(const[n,x]of this.v){if(x.vol!==x.to){const k=Math.min(1,dt*(x.to>x.vol?1.1:.9));x.vol+=(x.to-x.vol)*k;if(Math.abs(x.vol-x.to)<.004)x.vol=x.to;if(x.vol>0&&!x.h)x.h=S.voices.play(n,{loop:true,volume:0,occlude:false});if(x.h){x.h.setVolume(x.vol);if(x.vol===0){x.h.stop(.2);x.h=null}}}}
  if((this.next-=dt)<=0&&S.running()){this.next=5+Math.random()*16;this.stray()}this.juke(dt)}
 plan(){const S=this.S,E=this.env(),sp=S.space,T={},c=S.ctx,h=E.h,W=E.w,town=sp.town,big=town?({city:1,town:.7,village:.35}[town.size]??.5)*clamp(1.3-Math.hypot(town.x-listener.x,town.z-listener.z)/(town.radius||150),0,1):0;
  if(!S.noAutoAmbience){const rain=W==='rain'?1:W==='storm'?1:0,storm=W==='storm'?1:0,dust=W==='duststorm'?1:0,fair=1-Math.max(rain,dust);const alt=clamp((listener.y-(c.sys.world?.heightAt?.(listener.x,listener.z)??0))/60,0,1);
   T.amb_wind=.32+.2*(W==='cloudy')+.35*rain*.6+(1-big)*.12+alt*.4;T.amb_wind_strong=storm*.75+dust*.5;T.amb_dust=dust;T.amb_rain=rain&&!storm?.75:0;T.amb_rain_heavy=storm*.9;
   T.amb_birds=fair*bump(h,4.8,19.5,.8)*(1-big*.75)*(W==='snow'?.1:.6)*(1+.5*bump(h,5,8.5,.8));T.amb_crickets=fair*(h>12?bump(h,19,29,1.2):bump(h,-5,5.8,1))*(1-big*.65)*(W==='snow'?0:.62);T.amb_cicadas=(W==='heat'?.6:.18)*fair*bump(h,11,19.5,1.5)*(1-big*.7);
   T.amb_leaves=/grass|crop/.test(sp.surface||'')?.18+.3*storm:0;this.water=this.nearWater();T.amb_river=this.water*.6;T.amb_frogs=this.water*fair*(E.night?.6:0);T.amb_city=big*(.25+.55*bump(h,6,23,1.5));T.amb_crowd=big*.3*bump(h,7.5,21,1.2)*fair;
   if(S.scene.panic>0){S.scene.panic-=.5;T.amb_panic=big*.8;T.amb_crowd=0}
   const car=!!c.sys.player?.inVehicle;if(sp.inside){for(const k in T)T[k]*=.22;T.amb_rain_roof=rain*.7;T.amb_room=.22}else if(car){for(const k in T)T[k]*=.75;T.amb_rain_roof=rain*.45}}
  for(const[n,v]of this.manual)T[n]=v;for(const n in T){let x=this.v.get(n);if(!x){if(!T[n])continue;this.v.set(n,x={vol:0,to:0,h:null})}x.to=T[n]<.015?0:T[n]}for(const[n,x]of this.v)if(!(n in T))x.to=0;
  // place emitters
  if(!S.noAutoAmbience)for(const l of LOCATIONS){const p=PLACE[l.type];if(!p||!p[1])continue;const near=Math.abs(l.x-listener.x)<p[3]+20&&Math.abs(l.z-listener.z)<p[3]+20&&(!p[4]||p[4](h));if(near&&!l._no){let k=this.places.find(q=>q.l===l);if(!k){const y=c.sys.world?.heightAt?.(l.x,l.z)??0;this.places.push(k={l,h:S.voices.play(p[0],{loop:true,pos:{x:l.x,y:y+2,z:l.z},volume:p[1],ref:p[2],range:p[3]})})}k.keep=true}}
  for(let i=this.places.length-1;i>=0;i--){const k=this.places[i];if(k.keep)k.keep=false;else{k.h.stop(.8);this.places.splice(i,1)}}}
 nearWater(){const w=this.S.ctx.sys.world;if(!w?.waterAt)return 0;let n=0;try{for(let i=0;i<8;i++){const a=i*.785,r=i%2?18:42;if(w.waterAt(listener.x+Math.sin(a)*r,listener.z+Math.cos(a)*r)!=null)n+=i%2?.3:.15}}catch{return 0}return Math.min(1,n)}
 stray(){const S=this.S,E=this.env();if(S.noAutoAmbience||S.space.inside&&Math.random()<.7||S.ctx.paused)return;const h=E.h,town=S.space.town,wild=!town,r=Math.random,o=[];if(E.w==='storm'&&S.ctx.elapsed-(S.lastThunder||0)>14)o.push(['thunder_far',2500,.8],['thunder_far',1800,1]);if(E.w==='duststorm')return o.length&&0;
  if(E.night){o.push(['dog_bark',160,.6],['train_whistle',1600,.5]);if(wild)o.push(['coyote',420,.8],['owl',55,1],['owl',80,1])}else{o.push(['crow',70,.7]);if(wild)o.push(['cow',150,.8],['crow',110,.8],['train_whistle',1900,.4],['wings',14,.4]);if(h<8)o.push(['rooster',130,.8],['rooster',90,.8]);if(town)o.push(['dog_bark',90,.6],['horn_ahooga',110,.4],['horn_v8',120,.35],['shop_bell',22,.4],['telephone_once',28,.4],['whistle_call',70,.3],['laugh_m',30,.4],['wrench',35,.5],['chicken',40,.6])}
  const p=o[Math.floor(r()*o.length)];if(!p)return;const a=r()*6.283,d=p[1]*(.7+r()*.6);S.raw(p[0],{pos:{x:listener.x+Math.sin(a)*d,y:listener.y,z:listener.z+Math.cos(a)*d},volume:p[2],occlude:false,ref:d>300?d*.4:undefined,range:d>300?d*3:undefined})}
 // music that is really playing somewhere: dance halls, speakeasies, Sunday service
 juke(dt){if((this.jt-=dt)>0)return;this.jt=.7;const S=this.S,E=this.env();if(!S.running()||S.noAutoAmbience)return;let best=null;for(const l of LOCATIONS){const j=JUKE[l.type];if(!j||!j[1](E.h,E.day))continue;const d=Math.hypot(l.x-listener.x,l.z-listener.z);if(d<75&&(!best||d<best.d))best={l,j,d}}
  if(best&&S.director?.explicit===null){if(this.jk?.l!==best.l){this.jk?.h.stop();const y=S.ctx.sys.world?.heightAt?.(best.l.x,best.l.z)??0;this.jk={l:best.l,h:S.musicAt(best.j[0],{pos:{x:best.l.x,y:y+2,z:best.l.z},volume:best.j[2],ref:9,range:85,seed:best.l.id})}}}else if(this.jk){this.jk.h.stop();this.jk=null}}
}
