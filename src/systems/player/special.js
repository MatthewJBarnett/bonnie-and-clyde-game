import {clamp,damp,dist2D} from './util.js';
// Clyde: the getaway focus (slow motion, extra grip). Bonnie: dead-steady aim, and talking people round.
export function createSpecial(S){
  const {ctx}=S;let on=false,k=0,barT=0,shown=false,held=null,tint=null,extraT=0,persuadeCd=new Map();
  const meter=()=>{const f=S.flags();return f.focus||(f.focus={clyde:1,bonnie:1})};
  const grip=(v,m)=>{for(const w of v?.data?.body?.wheels||[])if(Number.isFinite(w.grip))w.grip*=m};
  function start(){const c=S.active,m=meter();if(on||m[c.id]<.12||c.down||S.life.active)return false;on=true;S.special.on=true;S.special.kind=c.id==='clyde'?(c.vehicle?'drive':'nerve'):'aim';
    if(c.id==='clyde'&&c.vehicle&&c.seat===0){held=c.vehicle;grip(held,1.3)}c.freeStamina=true;ctx.sys.audio?.play?.('focus_on',{volume:.6});ctx.sys.audio?.duck?.(.5,1.2);ctx.bus.emit('player:focus',{id:c.id,on:true,kind:S.special.kind});return true}
  function stop(){if(!on)return;on=false;S.special.on=false;if(held){grip(held,1/1.3);held=null}for(const i in S.chars)S.chars[i].freeStamina=false;ctx.sys.audio?.play?.('focus_off',{volume:.5});ctx.bus.emit('player:focus',{id:S.active.id,on:false})}
  const charm=()=>ctx.state.player.stats.bonnie?.charm||1;
  // Bonnie's silver tongue. Outcome depends on charm, public sympathy, heat and who she is talking to.
  function canPersuade(e){if(S.active.id!=='bonnie'||!e||e.kind!=='ped'||!e.alive||e.removed||S.charOf(e)||e.faction==='gang'||e.data?.essential)return false;return ctx.elapsed-(persuadeCd.get(e.id)??-1e9)>90}
  function odds(e){const st=ctx.state,heat=ctx.sys.law?.heat||0,law=e.faction==='police'||e.faction==='ranger';let p=.34+.07*charm()+(st.sympathy-50)*.004-(S.masked?.25:0)-(law?.18+heat*.12:0)-(e.data?.behavior==='hostile'?.18:0);if(e.data?.role==='ranger')p-=.2;return clamp(p,.04,.95)}
  function persuade(e){if(!canPersuade(e))return false;persuadeCd.set(e.id,ctx.elapsed);const npc=ctx.sys.npc,law=ctx.sys.law,win=Math.random()<odds(e),isLaw=e.faction==='police'||e.faction==='ranger';const b=S.active,say=(who,x)=>npc?.say&&who!==b.e?npc.say(who,x):S.say(who===b.e?'bonnie':(e.data?.name||'Stranger'),x);b.rig.play?.('talk',{upper:true});
    const pick=a=>a[Math.floor(Math.random()*a.length)];S.say('bonnie',isLaw?pick(['Officer, do I look like trouble to you?','You have a kind face for a lawman.']):e.data?.behavior==='hostile'?pick(['Put it away, honey. Nobody has to bleed today.','You want to be the fella who shot a lady?']):pick(['You never saw us, did you, sugar?','Times are hard. We look after folks who look after us.']));
    setTimeout(()=>{if(e.removed||!e.alive)return;if(win){if(isLaw){if(law?.setHeat)law.setHeat(Math.max(0,(law.heat||0)-1));npc?.setBehavior?.(e,'wander');S.attackers.delete(e.id);say(e,pick(['Go on, then. Mind how you go, miss.','My mistake, ma\'am.']))}
          else if(e.data?.behavior==='hostile'){npc?.setBehavior?.(e,'idle');S.attackers.delete(e.id);say(e,pick(['Hell. It ain\'t worth it.','Get out of here before I change my mind.']))}
          else{ctx.state.sympathy=clamp(ctx.state.sympathy+1,0,100);e.data&&(e.data.silenced=true);say(e,pick(['Never seen you in my life, ma\'am.','You ate at my table, far as anybody knows.','Sheriff went out by the Dove Road, if it helps.']));if(Math.random()<.25&&law?.heat>0)law.setHeat?.(Math.max(0,law.heat-.5))}
          S.train(S.chars.bonnie,'charm',.06);ctx.sys.profile?.stat?.('persuaded',1)}else say(e,pick(isLaw?['Hold it. I know that face.','Hands where I can see them, miss.']:['I don\'t want any part of it.','I read the papers, lady.']));if(!win&&isLaw)law?.crime?.('suspicion',{pos:e.pos.clone(),severity:.5,witnesses:[e]});ctx.bus.emit('player:persuade',{ped:e,success:win})},900);return true}
  const api={on:false,kind:null,start,stop,persuade,canPersuade,odds,get level(){return meter()[S.active.id]},add(id,n){const m=meter();m[id]=clamp(m[id]+n,0,1)},
    update(dt,rdt){const m=meter(),c=S.active,I=ctx.input;if(S.canAct()&&I.wasPressed('special')){if(on)stop();else if(!start())S.toast('Focus is spent')}
      const o=S.partner.id;m[o]=Math.min(1,m[o]+rdt*.012);if(on){const st=ctx.state.player.stats[c.id]||{};const sk=c.id==='clyde'?st.driving:st.shooting;m[c.id]-=rdt/(6.5+(sk||1)*.7)*(S.special.kind==='nerve'?1.35:1);if(m[c.id]<=0){m[c.id]=0;stop()}if(!S.canAct()||c.down)stop();if(S.special.kind==='drive'&&c.vehicle!==held)stop()}
      else{let r=.011;const sp=c.vehicle?Math.abs(S.veh.speedOf(c.vehicle)):0;if(sp>20)r+=.02;m[c.id]=Math.min(1,m[c.id]+rdt*r)}
      const want=on?(S.special.kind==='drive'?.36:S.special.kind==='aim'?(S.aim.zoom?.4:.7):.55):1;if(on||k>.001){k=damp(k,on?1:0,9,rdt);const target=on?want:1;api._ts=damp(api._ts??1,target,9,rdt);if(!on&&k<.02){k=0;api._ts=1}if(!S.life.active)ctx.timeScale=api._ts;
        if(!tint){tint=document.createElement('div');tint.style.cssText='position:absolute;inset:0;opacity:0';ctx.ui.prepend(tint)}tint.style.background=c.id==='clyde'?'radial-gradient(ellipse at center,transparent 38%,#b0702a55 78%,#4a2708cc 100%)':'radial-gradient(ellipse at center,transparent 34%,#4f738855 76%,#142a3acc 100%)';tint.style.opacity=(k*.9).toFixed(2)}
      if((barT-=rdt)<=0){barT=.1;const show=on||extraT>0;extraT=on?2:extraT-.1;const H=ctx.sys.hud;if(H?.bar&&(show||shown)){H.bar('focus',c.id==='clyde'?'Getaway focus':'Steady hand',show?m[c.id]:null);shown=show}}}};
  return api}
