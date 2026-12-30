import * as THREE from 'three';
import {clamp,damp,wrap,V} from './util.js';
import {CAM} from './camera.js';
const chest=V(),d=V(),o=V(),losA=V();
const HOSTILE=new Set(['police','ranger','guard','criminal']);
export function createAim(S){
  const {ctx}=S,opt={ignore:null,entities:true,statics:true,terrain:true};
  const A={origin:V(),dir:V(0,0,1),point:V(),active:false,zoom:false,target:null,hit:null,hip:0,held:false,spread:1,over:0,headshot:false,distance:0};
  // Threat test shared by assist and the partner AI.
  S.isHostile=e=>{if(!e||e.kind!=='ped'||!e.alive||e.removed||e.faction==='player'||e.faction==='gang')return false;const D=e.data||{},b=D.behavior;if(b==='surrender'||b==='cower'||b==='flee'||D.surrendered)return false;
    if(S.attackers.has(e.id)&&ctx.elapsed-S.attackers.get(e.id)<20)return true;if(b==='hostile'||D.hostile)return true;if(e.faction==='police'||e.faction==='ranger')return(ctx.sys.law?.heat||0)>=1&&!ctx.sys.law?.evading;return false};
  S.chestOf=(e,out)=>out.set(e.pos.x,e.pos.y+(e.data?.crouch?.8:e.height*.72),e.pos.z);
  const strength=()=>clamp(S.setting('aimAssist',S.gamepad?1:.45),0,1);
  let scanT=0,list=[],prevYaw=0,prevPitch=0,trackId=null;
  function candidates(c){const R=S.cam,fx=Math.sin(R.yaw),fz=Math.cos(R.yaw);return ctx.entities.near(c.pos.x+fx*32,c.pos.z+fz*32,38,e=>(e.kind==='ped'&&S.isHostile(e))||(e.kind==='animal'&&e.alive))}
  function angles(e){const R=S.cam;S.chestOf(e,chest);d.copy(chest).sub(R.pos);const L=d.length();return{yaw:Math.atan2(d.x,d.z),pitch:Math.asin(clamp(d.y/L,-1,1)),dist:L}}
  // On raising the gun: pull the crosshair onto a threat that is already close to it.
  function snap(c){const s=strength();if(s<=0||c.vehicle)return;let best=null,bs=.13*s+.02;const R=S.cam;for(const e of candidates(c)){if(e.kind==='animal')continue;const a=angles(e),dy=wrap(a.yaw-R.yaw),dp=a.pitch-R.pitch,off=Math.hypot(dy,dp*1.3);if(off<bs&&a.dist<60&&S.clear(c,e)){bs=off;best={dy,dp}}}
    if(best){A.pull={y:best.dy*Math.min(1,s*1.3),p:best.dp*Math.min(1,s*1.3)}}}
  S.clear=(c,e)=>{losA.copy(c.pos);losA.y+=c.crouch?1.05:1.5;return ctx.sys.physics.lineOfSight?.(losA,S.chestOf(e,chest),[c.e,e])!==false};
  A.lookScale=()=>{const s=strength();let k=CAM.sens*S.setting('sensitivity',1);if(A.zoom)k*=.62*S.setting('aimSensitivity',1);if(A.target&&A.active)k*=1-.42*s;if(S.special.on)k*=.8;return k};
  A.update=(c,dt,rdt)=>{const I=ctx.input,R=S.cam,can=S.canAct()&&!c.down&&c.mode!=='swim'&&c.mode!=='tween'&&c.mode!=='ladder'&&!(c.stun>0);
    const wasZoom=A.zoom;A.held=can&&I.isDown('aim');A.zoom=A.held&&!S.cinematicLock;const firing=can&&I.isDown('fire')&&S.hasGun(c);if(firing)A.hip=.7;else A.hip=Math.max(0,A.hip-dt);if(!can)A.hip=0;A.active=A.zoom||A.hip>0;
    if(A.zoom&&!wasZoom)snap(c);if(!A.zoom)A.pull=null;
    if(A.pull){const k=Math.min(1,rdt*14);R.yaw=wrap(R.yaw+A.pull.y*k);R.pitch+=A.pull.p*k;A.pull.y*=1-k;A.pull.p*=1-k;R.idle=0;if(Math.abs(A.pull.y)+Math.abs(A.pull.p)<.002)A.pull=null}
    if(A.active){R.idle=0;
      if((scanT-=rdt)<=0){scanT=.12;list=candidates(c)}
      // stick to the target under the crosshair as it moves
      let best=null,bs=.045;for(const e of list){if(e.removed||!e.alive)continue;const a=angles(e),w=.045+.35/Math.max(a.dist,2),dy=wrap(a.yaw-R.yaw),dp=a.pitch-R.pitch,off=Math.max(Math.abs(dy)/w,Math.abs(dp)/(w*2.6))*.045;if(off<bs&&S.clear(c,e)){bs=off;best=e}}
      if(best&&best.id===trackId){const a=angles(best),my=wrap(a.yaw-prevYaw),mp=a.pitch-prevPitch,s=strength()*.75;if(Math.abs(my)<.1){R.yaw=wrap(R.yaw+my*s);R.pitch+=mp*s}}
      if(best){const a=angles(best);prevYaw=a.yaw;prevPitch=a.pitch;trackId=best.id}else trackId=null;A.target=best}else{A.target=null;trackId=null}
    // steadiness: 1 is an ordinary standing aim; combat multiplies weapon spread by it
    const st=ctx.state.player.stats[c.id]||{},mv=clamp(c.speed/TOP,0,1);let sp=1.25-.06*(st.shooting||1);sp*=A.zoom?1:1.9;sp*=1+mv*1.1;if(c.crouch)sp*=.75;if(c.mode==='cover')sp*=.72;if(c.vehicle)sp*=1.5;if(!c.grounded&&!c.vehicle)sp*=2.2;if(c.exhausted)sp*=1.3;if(S.special.on&&c.id==='bonnie')sp*=.12;sp*=1+.4*c.limp;A.spread=damp(A.spread,sp,9,dt);
    if(A.zoom&&!S.special.on){const w=.0011*sp*Math.min(3,1+(c.exhausted?1.5:0));R.yaw+=Math.sin(ctx.elapsed*1.3)*w*rdt*6;R.pitch+=Math.cos(ctx.elapsed*1.9)*w*rdt*6}};
  const TOP=4;
  // after the camera has settled for this frame
  A.finish=c=>{const R=S.cam;A.dir.copy(R.fwd);const lead=A.dir.x*(c.pos.x-R.pos.x)+A.dir.y*(c.pos.y+1.4-R.pos.y)+A.dir.z*(c.pos.z-R.pos.z);A.origin.copy(R.pos).addScaledVector(A.dir,clamp(lead+.15,0,9));
    if(A.active){opt.ignore=c.vehicle?[c.e,c.vehicle]:c.e;const h=ctx.sys.physics.raycast(A.origin,A.dir,220,opt);A.hit=h||null;if(h){A.point.copy(h.point);A.distance=h.distance;A.over=h.entity&&S.isHostile(h.entity)?2:h.entity?.kind==='ped'?1:0;A.headshot=h.part==='head'}else{A.point.copy(A.origin).addScaledVector(A.dir,220);A.distance=220;A.over=0;A.headshot=false}}else{A.hit=null;A.over=0}};
  return A}
