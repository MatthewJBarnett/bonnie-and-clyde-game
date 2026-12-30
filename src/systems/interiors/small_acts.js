// What people can do with the things in the small-town interiors. State lives in ctx.state.flags.small so it survives saves; ids only, no objects.
const F=ctx=>{const f=ctx.state.flags;return f.small||={taken:{},read:{},on:{}}};
const day=ctx=>ctx.sys.environment?.day??ctx.state.time.day,hour=ctx=>ctx.sys.environment?.hour??ctx.state.time.hour;
const toast=(ctx,t,o)=>ctx.sys.hud?.toast?.(t,{time:3.6,...o}),sfx=(ctx,n,pos,o)=>ctx.sys.audio?.play?.(n,{pos,...o});
const me=ctx=>ctx.sys.player?.entity,said=(ctx,who,t)=>ctx.sys.hud?.subtitle?.(who,t,Math.max(3,t.length*.062));
const heal=(ctx,n)=>{const p=ctx.sys.player;p?.heal?.(p.active,n)},rig=ctx=>me(ctx)?.rig||me(ctx)?.data?.rig;
const seen=(ctx,r=14)=>{const p=me(ctx);if(!p)return false;for(const e of ctx.entities.near(p.pos.x,p.pos.z,r,'ped'))if(e.alive&&e!==p&&e.faction!=='player'&&e.faction!=='gang'&&Math.abs(e.pos.y-p.pos.y)<2.5&&(ctx.sys.physics?.lineOfSight?.({x:e.pos.x,y:e.pos.y+1.6,z:e.pos.z},{x:p.pos.x,y:p.pos.y+1.2,z:p.pos.z},[e,p])??true))return true;return false};
const give=(ctx,g,why)=>{const E=ctx.sys.economy,out=[];for(const id in g){const n=g[id];if(id==='money'){E?.addMoney?.(n,why);out.push('$'+(n%1?n.toFixed(2):n))}else{E?.addItem?.(id,n);out.push((E?.items?.[id]?.name||id.replace(/_/g,' '))+(n>1?' x'+n:''))}}return out.join(', ')};
export const A={
 // take something once. o.own: it belongs to somebody, so being watched makes it a theft. o.days: comes back after so many days
 loot:(id,g,o={})=>ctx=>{const f=F(ctx),t=f.taken[id];if(t!==undefined&&(!o.days||day(ctx)-t<o.days)){toast(ctx,o.empty||'Nothing left here.');return}f.taken[id]=day(ctx);const p=me(ctx);rig(ctx)?.play?.('pickup');if(o.line)said(ctx,o.who||'',o.line);toast(ctx,(o.found||'Took')+': '+give(ctx,g,o.why||'found'));sfx(ctx,'pickup',p?.pos);if(o.own&&seen(ctx)&&ctx.sys.multiplayer?.isAuthority!==false)ctx.sys.law?.crime?.('theft',{pos:p.pos.clone(),severity:.4,witnesses:true});if(o.sympathy)ctx.state.sympathy=Math.max(0,Math.min(100,(ctx.state.sympathy??50)+o.sympathy));if(o.flag)ctx.state.flags[o.flag]=true;o.then?.(ctx)},
 gone:(id,days)=>ctx=>{const t=F(ctx).taken[id];return t===undefined||!!(days&&day(ctx)-t>=days)},
 // letters, ledgers, photographs
 read:(id,title,text,o={})=>async ctx=>{const f=F(ctx),first=!f.read[id];f.read[id]=1;rig(ctx)?.play?.('pickup');const H=ctx.sys.hud;if(o.fact)ctx.sys.life?.gossip?.(o.fact,me(ctx)?.pos);if(o.flag)ctx.state.flags[o.flag]=true;if(first)ctx.sys.profile?.stat?.('papersRead',1);if(H?.dialogBox)await H.dialogBox({speaker:title,text,options:['Put it back']});else said(ctx,title,text)},
 say:(who,lines)=>{let i=-1;return ctx=>{i=(i+1)%lines.length;said(ctx,who,lines[i])}},
 // a door to listen at: changes with the hour
 listen:(day_,night)=>{let i=-1;return ctx=>{const l=(hour(ctx)<6||hour(ctx)>19)&&night?night:day_;i=(i+1)%l.length;const[w,t]=l[i];said(ctx,w,t)}},
 sound:(name,o={})=>ctx=>{const p=me(ctx)?.pos;sfx(ctx,name,p,o);if(o.loud)ctx.bus.emit('noise',{pos:p.clone(),radius:o.loud});if(o.line)said(ctx,o.who||'',o.line)},
 play:(clip,sec=4,o={})=>ctx=>{const r=rig(ctx);r?.play?.(clip,{loop:true});if(o.sound)sfx(ctx,o.sound,me(ctx)?.pos);if(o.line)toast(ctx,o.line);if(o.heal)heal(ctx,o.heal);const until=ctx.elapsed+sec,from=me(ctx)?.pos.clone();const off=setInterval(()=>{const p=me(ctx)?.pos;if(ctx.elapsed>=until||!p||p.distanceTo(from)>.5){clearInterval(off);r?.stop?.(clip)}},120)},
 // water, wash, food: small comforts, limited so they are not a free hospital
 use:(id,o)=>ctx=>{const f=F(ctx),now=day(ctx)*24+hour(ctx),k='u:'+id;if(f.on[k]!==undefined&&now-f.on[k]<(o.hours??6)){toast(ctx,o.wait||'That will do for now.');return}f.on[k]=now;rig(ctx)?.play?.(o.clip||'drink');if(o.heal)heal(ctx,o.heal);if(o.clean)rig(ctx)?.blood?.(0);if(o.sympathy)ctx.state.sympathy=Math.min(100,(ctx.state.sympathy??50)+o.sympathy);if(o.cost){if(!ctx.sys.economy?.spend?.(o.cost,o.why||'')){toast(ctx,'Not enough money.');delete f.on[k];return}}toast(ctx,o.text);if(o.sound)sfx(ctx,o.sound,me(ctx)?.pos)},
 // drop out of sight: only works when nobody is watching you do it
 hide:(where)=>async ctx=>{const L=ctx.sys.law,h=L?.heat||0;if(seen(ctx,30)){toast(ctx,'Not while someone is watching.');return}const H=ctx.sys.hud;ctx.sys.player?.setControl?.(false);try{rig(ctx)?.play?.('crouch',{loop:true});await H?.fade?.(1,.6);await new Promise(r=>setTimeout(r,900));if(h>0&&ctx.sys.multiplayer?.isAuthority!==false)L.setHeat?.(Math.max(0,h-1.5));toast(ctx,h>0?`Boots went by ${where}. They did not look.`:`You wait ${where}. Quiet.`);await H?.fade?.(0,.6)}finally{rig(ctx)?.stop?.('crouch');ctx.sys.player?.setControl?.(true)}},
 rest:()=>ctx=>{const E=ctx.sys.environment;heal(ctx,40);if(E?.skipTo&&!ctx.sys.multiplayer?.connected)E.skipTo((hour(ctx)+4)%24);toast(ctx,'Four hours, one eye open.')},
 donate:(n,line)=>ctx=>{if(!ctx.sys.economy?.spend?.(n,'charity')){toast(ctx,'Your pockets are empty too.');return}ctx.state.sympathy=Math.min(100,(ctx.state.sympathy??50)+1.5);toast(ctx,line||`You leave $${n}.`)},
 game:(id,opts)=>ctx=>ctx.sys.minigames?.start?ctx.sys.minigames.start(id,opts):toast(ctx,'Nobody is playing just now.'),
 shop:id=>ctx=>ctx.sys.economy?.openShop?.(id),
 burn:(id,text,sym,flag)=>ctx=>{const f=F(ctx);if(f.taken[id]!==undefined){toast(ctx,'Only ash.');return}f.taken[id]=day(ctx);ctx.state.sympathy=Math.min(100,(ctx.state.sympathy??50)+sym);if(flag)ctx.state.flags[flag]=true;toast(ctx,text,{time:6});sfx(ctx,'fire',me(ctx)?.pos)},
 both:(...a)=>ctx=>{for(const f of a)f(ctx)}
};
export const enabledFor=(ctx,u)=>u.enabled?u.enabled(ctx):true;
