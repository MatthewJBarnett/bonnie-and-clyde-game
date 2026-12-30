import {clamp,damp,V,dist2D,headingTo} from './util.js';
import {LOCATIONS} from '../../data/locations.js';
const NAME={clyde:'Clyde',bonnie:'Bonnie'};
// Health, bleeding out, revival, and what happens when nobody comes.
export function createLife(S){
  const {ctx}=S;let seq=null,prog=null,overlay=null,label=null,veil=null,red=0,heartbeat=0,lastTxt='',give=0;
  const fx=()=>{if(overlay)return;overlay=document.createElement('div');overlay.style.cssText='position:absolute;inset:0;opacity:0;background:radial-gradient(ellipse at center,transparent 38%,#4d0a06aa 78%,#210302ee 100%)';label=document.createElement('div');label.style.cssText='position:absolute;left:50%;top:62%;transform:translateX(-50%);text-align:center;font:19px/1.5 Georgia,serif;color:#f0dfc0;text-shadow:0 2px 6px #000;display:none;white-space:pre';
    veil=document.createElement('div');veil.style.cssText='position:absolute;inset:0;background:#0b0907;opacity:0;transition:opacity .6s;z-index:40';ctx.ui.append(overlay,label,veil)};
  const fade=on=>{if(ctx.sys.hud?.fade)ctx.sys.hud.fade(on?1:0,.6);else{fx();veil.style.opacity=on?1:0}};
  const difficulty=()=>{const d=ctx.sys.profile?.difficulty;const k=typeof d==='object'?d?.damageTaken??d?.playerDamage:{easy:.6,normal:1,hard:1.35,outlaw:1.35,legend:1.7}[d];return Number.isFinite(k)?k:1};
  S.hurt=(c,n,cause)=>{if(n>0)ctx.entities.damage(c.e,n,{weapon:cause,cause,self:true})};
  function onDamage(c,n,info){const src=info.source;if(c.down||seq||S.far||S.godMode)return false;if(src&&S.charOf(src))return false;if(src?.kind==='vehicle'&&(src===c.vehicle||S.charOf(src.data?.driver)))return false;
    if(!info.self){n*=difficulty()*(c===S.active?1:.55);if(c.vehicle)n*=.7;if(c.mode==='cover'&&!(c.cover?.pop>.4))n*=.35}
    if(!(n>0))return false;c.hurtT=0;const at=src?.kind==='vehicle'?src.data?.driver:src;if(at?.id&&at.kind==='ped')S.attackers.set(at.id,ctx.elapsed);
    if(info.part==='leg'&&n>6)c.legT=14;if(c===S.active){red=Math.min(1,red+n/45);if(!info.self||n>3)S.cam.shake(clamp(n/70,.05,.5))}
    if(n>4&&!c.vehicle&&c.mode==='ground')c.rig.play?.('hit',{upper:true});
    if(c.e.health-n<=0){fall(c,info);return Math.max(0,c.e.health-1)}return n}
  function fall(c,info){if(c.down)return;c.down=true;c.bleed=1;c.approach=null;c.e.data.down=true;c.e.tags.add('down');c.in.aim=c.in.fire=false;S.motor.leaveCover(c);if(c.mode==='ladder'||c.mode==='tween'){c.mode='ground';c.grounded=false;c.tw=null}
    if(!c.vehicle)c.rig.play?.(info?.dir&&info.dir.x*Math.sin(c.heading)+info.dir.z*Math.cos(c.heading)>0?'die_front':'die_back',{});else if(c.seat===0)S.veh.release(c.vehicle);c.rig.face?.('pain');c.drowned=c.mode==='swim';
    if(c===S.active){S.special.stop();ctx.sys.audio?.duck?.(.6,2)}ctx.bus.emit('player:bleeding',{id:c.id,ped:c.e});S.bark(c===S.active?S.partner:S.active===c?S.partner:c,'down')}
  function up(c,hp){c.down=false;c.bleed=1;c.drowned=false;c.stun=0;c.e.data.down=false;c.e.tags.delete('down');c.e.alive=true;c.e.health=Math.max(c.e.health,hp);c.hurtT=0;c.legT=0;c.rig.stop?.('die_back');c.rig.stop?.('die_front');c.rig.face?.('neutral');if(c.vehicle)c.rig.play?.(c.seat===0?'drive':'sit',{loop:true})}
  function revive(c,by){if(!c.down)return;up(c,45);c.stun=.5;prog=null;ctx.sys.audio?.play?.('cloth_move',{pos:c.pos});ctx.bus.emit('player:revived',{id:c.id,by:by?.id});ctx.sys.profile?.stat?.('revives',1);if(by)S.bark(by,'revive')}
  const lawNear=c=>(ctx.sys.law?.heat||0)>0&&ctx.entities.near(c.pos.x,c.pos.z,22,e=>e.kind==='ped'&&e.alive&&(e.faction==='police'||e.faction==='ranger')).length>0;
  function finish(reason){if(seq)return;reason=reason||(lawNear(S.active)?'jail':'hospital');seq={t:0,reason,stage:0};S.special.stop();S.inter.clear();ctx.timeScale=.35;ctx.bus.emit('player:down',{reason,id:S.active.id})}
  const place=(types,p)=>{let b=null,bd=1e12;for(const l of LOCATIONS)if(types.includes(l.type)){const d=dist2D(l,p);if(d<bd){bd=d;b=l}}return b};
  function respawn(reason='hospital'){const a=S.active,st=ctx.state,jail=reason==='jail',loc=place(jail?['police']:['hospital','doctor'],a.pos);seq=null;ctx.timeScale=1;
    for(const k in S.chars){const c=S.chars[k];if(S.remote&&c===S.partner)continue;if(c.vehicle)S.veh.exit(c);c.mode='ground';c.tw=null;c.cover=null;up(c,100);c.e.health=c.e.maxHealth;c.stamina=c.staminaMax;c.vel.set(0,0,0);c.rig.blood?.(0)}
    const cost=Math.floor(jail?Math.min(st.money*.25,250):Math.min(st.money*.1,60));if(cost>0){if(ctx.sys.economy?.addMoney)ctx.sys.economy.addMoney(-cost,jail?'Fines and a bribed turnkey':'Doctor\'s bill');else{st.money-=cost;ctx.bus.emit('money',{delta:-cost,total:st.money,reason:'medical'})}}
    if(jail){const w=st.inventory.weapons;for(const k in w)if(w[k]&&typeof w[k]==='object'&&w[k].ammo>0)w[k].ammo=Math.floor(w[k].ammo*.5)}
    ctx.sys.law?.clearHeat?.();S.attackers.clear();const p=ctx.sys.world.spawnPoint?.(loc.id)||loc;S.teleport(p.x,p.z,undefined,{internal:true});const env=ctx.sys.environment;if(env?.skipTo&&env.hour!=null)env.skipTo((env.hour+(jail?9:5))%24);
    ctx.state.flags.player&&(ctx.state.flags.player.lastRespawn=reason);S.sync();ctx.bus.emit('player:respawn',{reason,locationId:loc.id,cost});setTimeout(()=>fade(false),250);
    S.toast(jail?`Sprung from ${loc.name}. It cost $${cost} and half your shells.`:`Patched up at ${loc.name}, no names asked. $${cost}.`)}
  return{onDamage,revive,respawn,finish,get active(){return !!seq},progress(v){prog=v},
    cancel(){if(seq){seq=null;ctx.timeScale=1;fade(false)}for(const k in S.chars)if(S.chars[k].down)up(S.chars[k],60)},
    heal(id,n){const c=S.chars[id]||S.active;if(c.down&&n>0)up(c,1);c.e.health=clamp(c.e.health+n,0,c.e.maxHealth);return c.e.health},
    fade,
    update(dt,rdt){for(const k in S.chars){const c=S.chars[k],e=c.e;if(S.remote&&c===S.partner)continue;c.hurtT+=dt;c.legT=Math.max(0,(c.legT||0)-dt);
        if(!c.down&&c.hurtT>7&&e.health<60&&c.breath>.1)e.health=Math.min(60,e.health+4*dt);c.limp=damp(c.limp,Math.max(c.legT>0?.55:0,clamp((32-e.health)/32,0,.8)),3,dt);
        const bl=Math.round(clamp(1-e.health/85,0,1)*8)/8;if(bl!==c._bl){c._bl=bl;c.rig.blood?.(bl)}if(!e.alive&&!seq){e.alive=true;e.health=1;fall(c)}}
      const a=S.active,p=S.partner;
      if(seq){seq.t+=rdt;if(seq.stage===0&&seq.t>2.6){seq.stage=1;fade(true)}if(seq.stage===1&&seq.t>3.6){respawn(seq.reason)}return paint(rdt,a,p)}
      if(a.down||p.down){const c=a.down?a:p,mate=a.down?p:a,canHelp=!mate.down&&!c.drowned&&(a.down?(dist2D(a.pos,p.pos)<90||!!p.vehicle):true);let rate=1/(c===a?26:45);if(!canHelp)rate*=c.drowned?5:4;const ln=c===a&&ctx.entities.near(c.pos.x,c.pos.z,2.6,q=>q.kind==='ped'&&q.alive&&(q.faction==='police'||q.faction==='ranger')).length;if(ln&&(ctx.sys.law?.heat||0)>0&&(mate.down||dist2D(mate.pos,c.pos)>6))rate*=5;
        if(prog>0)rate*=.2;c.bleed-=rate*dt;if(a.down&&S.control&&ctx.input.context==='game'&&ctx.input.isDown('interact')){give+=rdt;if(give>1.4){give=0;c.bleed=0}}else give=0;
        if(S.remote&&c===p)c.bleed=1;if(a.down&&p.down){p.bleed-=dt/26}if(c.bleed<=0){if(c===p&&!a.down){ctx.bus.emit('player:lost',{id:p.id})}finish()}}
      paint(rdt,a,p);prog=a.down?prog:null},
  };
  function paint(rdt,a,p){red=Math.max(0,red-rdt*.8);const low=a.down?.85:clamp((30-a.e.health)/30,0,1)*(.45+.12*Math.sin(ctx.elapsed*5)),op=Math.min(1,Math.max(red*.7,low,seq?1:0));if(op>.01||overlay){fx();if(Math.abs((overlay._o??-1)-op)>.01){overlay._o=op;overlay.style.opacity=op.toFixed(2)}
      let txt='';if(seq)txt='';else if(a.down){const sec=Math.max(0,Math.ceil(a.bleed*26));txt=`BLEEDING OUT  ${sec}\n`+(p.down||a.drowned?'Nobody is coming':prog>0?`${NAME[p.id]} is patching you up  ${Math.round(prog*100)}%`:(S.remote?`${NAME[p.id]} can reach you`:`${NAME[p.id]} is on the way`))+`\n${p.down||S.remote?'':S.keyName('switchChar')+'  play as '+NAME[p.id]+'     '}Hold ${S.keyName('interact')}  give up`}else if(p.down)txt=`${NAME[p.id]} is down  ${Math.max(0,Math.ceil(p.bleed*45))}`;
      if(txt!==lastTxt){lastTxt=txt;label.textContent=txt;label.style.display=txt?'block':'none'}}
    if(!a.down&&a.e.health<25&&(heartbeat-=rdt)<0){heartbeat=1;ctx.sys.audio?.play?.('heartbeat',{volume:.5})}}}
