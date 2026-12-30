import {V,dist2D,headingTo,wrap} from './util.js';
const p=V();
// World prompts. Anything may register; the nearest thing in front of the player wins.
export function createInteractions(S){
  const {ctx}=S,all=new Map();let near=[],scan=0,cur=null,prog=0,shown=null,n=0,lock=0,el=null,shownP=-1;
  const posOf=i=>{const q=i.entity?i.entity.pos:i.pos;return typeof q==='function'?q():q};
  const textOf=i=>{try{return typeof i.prompt==='function'?i.prompt():i.prompt}catch(e){ctx.reportError('interaction:'+i.id,e);return null}};
  const ok=i=>{if(i.entity?.removed)return false;try{return i.enabled?!!i.enabled():true}catch(e){ctx.reportError('interaction:'+i.id,e);return false}};
  function show(text,pr){const k=pr==null?-1:Math.round(pr*50);if(text===shown&&k===shownP)return;shown=text;shownP=k;const H=ctx.sys.hud;if(H?.prompt){H.prompt(text||null,pr??undefined);return}
    if(!el){el=document.createElement('div');el.style.cssText='position:absolute;left:50%;bottom:17%;transform:translateX(-50%);padding:7px 16px;font:17px Georgia,serif;color:#f1e4c6;background:linear-gradient(#1c1610dd,#120d09dd);border:1px solid #8b6b3a;letter-spacing:.02em;display:none;white-space:nowrap';ctx.ui.appendChild(el)}
    if(!text){el.style.display='none';return}el.style.display='block';el.textContent=text;el.style.boxShadow=pr!=null?`inset ${Math.round(el.offsetWidth*Math.min(1,pr))}px 0 0 #c9983f55`:'none'}
  const K=()=>S.keyName('interact');
  return{all,get current(){return cur},
    add(def){const i={radius:1.8,hold:0,...def};i.id??='interaction_'+(++n);if(i.pos&&!i.pos.isVector3&&typeof i.pos!=='function')i.pos=V(i.pos.x,i.pos.y??ctx.sys.world.heightAt(i.pos.x,i.pos.z),i.pos.z);all.set(i.id,i);scan=0;return{id:i.id,remove(){if(all.get(i.id)===i)all.delete(i.id);if(cur===i){cur=null;prog=0;show(null)}}}},
    clear(){cur=null;prog=0;show(null)},
    update(c,dt){const free=S.canAct()&&!c.down&&!c.approach&&(c.mode==='ground'||c.mode==='cover'||c.mode==='car'||c.mode==='swim')&&!S.aim.zoom;lock-=dt;
      if(!free){if(shown)show(null);cur=null;prog=0;return}
      if((scan-=dt)<=0){scan=.15;near.length=0;for(const i of all.values()){if(i.entity?.removed){all.delete(i.id);continue}const q=posOf(i);if(q&&Math.abs(q.x-c.pos.x)<i.radius+3&&Math.abs(q.z-c.pos.z)<i.radius+3)near.push(i)}}
      let best=null,bs=1e9;for(const i of near){const q=posOf(i);if(!q||(c.vehicle&&!i.inVehicle)||(!c.vehicle&&i.inVehicle==='only'))continue;const D=dist2D(q,c.pos);if(D>i.radius||(q.y!=null&&Math.abs(q.y-c.pos.y)>(i.height||2.6)))continue;
        const a=D<.5?0:Math.min(Math.abs(wrap(headingTo(c.pos,q)-c.heading)),Math.abs(wrap(headingTo(c.pos,q)-S.cam.yaw)));if(a>2.1&&D>.9)continue;const s=D+a*.7-(i.priority||0)*3-(i===cur?.35:0);if(s<bs&&ok(i)){bs=s;best=i}}
      if(best!==cur){cur=best;prog=0}
      let text=best?textOf(best):null,key=K();
      if(!text){// fall back on the car door
        if(!c.vehicle&&c.mode==='ground'){if((S._vt=(S._vt||0)-dt)<=0){S._vt=.2;S._nv=S.veh.nearest(c.pos,3.4)}const v=S._nv;if(v&&!v.removed&&v.alive!==false){const D=v.data||{},occ=D.driver||D.seats?.[0];show(`${S.keyName('enter')}  ${occ&&!S.charOf(occ)?'Take':'Drive'} the ${S.veh.label(v)}`);return}}
        show(null);return}
      const h=best.hold===true?.9:+best.hold||0,I=ctx.input;
      if(h>0){if(I.isDown('interact')&&lock<=0){prog+=dt/h;if(prog>=1){prog=0;lock=.6;fire(best,c)}}else prog=Math.max(0,prog-dt*2.5);show(`${key}  ${text}`,prog)}
      else{show(`${key}  ${text}`);if(I.wasPressed('interact')&&lock<=0){lock=.25;fire(best,c)}}}};
  function fire(i,c){const q=posOf(i);if(q&&c.mode==='ground'&&dist2D(q,c.pos)>.4)c.face=headingTo(c.pos,q);ctx.bus.emit('player:interact',{id:i.id});try{const r=i.action?.(ctx,i);r?.catch?.(e=>ctx.reportError('interaction:'+i.id,e))}catch(e){ctx.reportError('interaction:'+i.id,e)}if(i.once){all.delete(i.id);cur=null;show(null)}scan=0}}
