import {LOCATIONS} from '../../data/locations.js';
import {clamp,V,d2,pick} from './util.js';
// Being taken alive: cuffs, giving up, a folded bill in a handshake, and the county jail.
export function createArrest(S){
 const {ctx}=S,prog=new Map();let busy=false,shown=false,bribeT=0;const q3=V();
 const P=()=>ctx.sys.player,H=()=>ctx.sys.hud,me=()=>P()?.entity,isMe=e=>e===me();
 // Officers who are not here to kill close in with a gun up and take hold of whoever stands still.
 function approach(q,s,dt,d,face){const e=s.e,car=S.carOf(e),given=S.surrendered.has(s.id),down=e.data?.down,sp=(car||e).vel.length();q.look=face;q.crouch=0;q.aim=d<22&&!given?1:.35;q.st='idle';
  S.officers_.shout(q,given?['Easy now. Keep them up.','Cuff \'em, nice and slow.']:q.K.halt,7);const reach=car?2.6:1.75;
  if(d>reach){const lead=clamp(d/6,0,1.2);S.officers_.go(q,e.pos.x+(car?0:e.vel.x*lead),e.pos.z+(car?0:e.vel.z*lead),d>5,reach*.75)}else q.goal=null;
  if(d<reach+.5&&sp<1.7&&S.now-q.seeT<99){q.st='arrest';const k=prog.get(s.id)||{v:0,t:0};k.v+=dt/(given||down?1.1:2.4);k.t=S.now;k.by=q;prog.set(s.id,k);if(k.v>=1){prog.delete(s.id);take(s,q)}}}
 function take(s,q){const e=s.e;if(!S.isHuman(e)){e.data.surrendered=true;S.bark(q.e,pick(['This one\'s caught!','Got one!']));setTimeout(()=>{e.data.surrendered=false},9000);S.surrendered.add(s.id);setTimeout(()=>S.surrendered.delete(s.id),9000);return}
  ctx.bus.emit('law:arrest',{id:s.id,by:q?.e.id||null,heat:S.heat});if(!isMe(e)){S.send('law.arrest',{id:s.id});S.suspects.delete(s.id);return}arrest(q)}
 const fine=()=>Math.round(clamp(25+S.f.record.arrests*20+S.peak*35,25,400)/5)*5;
 const nearest=type=>{const p=me()?.pos;let b=null,bd=1e9;if(p)for(const l of LOCATIONS)if(l.type===type){const d=d2(l,p);if(d<bd){bd=d;b=l}}return b};
 const ask=async(speaker,text,options)=>{const h=H();if(!h?.dialogBox)return 0;try{const i=await h.dialogBox({speaker,text,options:options.map(o=>o.text)});return Number.isInteger(i)&&i>=0&&i<options.length?i:0}catch(e){ctx.reportError('law:ask',e);return 0}};
 async function arrest(q){if(busy)return false;const pl=P();if(!pl?.entity)return false;busy=true;const heat=S.heat;S.holdFire=S.now+30;S.surrendered.add(pl.entity.id);try{
   if(pl.inVehicle)pl.exitVehicle?pl.exitVehicle():ctx.sys.vehicles?.exit?.(pl.entity);pl.setControl?.(false);pl.entity.data.rig?.play?.('hands_up',{loop:true});ctx.sys.audio?.play?.('police_whistle',{pos:pl.entity.pos,volume:.8});const who=q?.e.data.name||'Arresting officer';
   const price=S.bribePrice(),O=[{id:'go',text:'Go quietly'}];if(heat<3&&q?.K.faction!=='ranger'&&ctx.state.money>=price)O.push({id:'bribe',text:`Offer him $${price}`});O.push({id:'run',text:'Tear loose and run'});
   const c=O[await ask(who,heat>=3?'You two have led us a dance. Turn around.':'Hands behind your back. You\'re coming with me.',O)].id;
   if(c==='bribe'){pl.setControl?.(true);release(pl);if(bribe(price,q?.e))return false;S.lethal=true;return false}
   if(c==='run'&&Math.random()<clamp(.62-heat*.11+(ctx.state.player.stats?.[pl.active]?.stamina||2)*.03,.1,.8)){release(pl);pl.setControl?.(true);if(q){q.stun=2.4;q.rig.play?.('hit',{})}S.crime('resisting',{pos:pl.entity.pos.clone(),by:pl.entity,witnesses:q?[q.e]:[]});return false}
   if(c==='run'){ctx.entities.damage(pl.entity,Math.min(25,Math.max(0,pl.entity.health-5)),{source:q?.e,weapon:'fists',nonLethal:true})}
   S.f.record.arrests++;ctx.sys.profile?.stat?.('arrests',1);H()?.banner?.('BUSTED',who,{style:'failed'});const jail=nearest('police'),cost=fine(),J=[{id:'pay',text:`Pay the fine and go ($${cost})`}];J.push({id:'break',text:'Work on the cell lock tonight'});
   const j=H()?.dialogBox?J[await ask('Turnkey',`${jail?.name||'County jail'}. ${S.f.record.arrests>1?`That makes ${S.f.record.arrests} times. `:''}The judge sits in the morning.`,J)].id:'pay';
   if(j==='break'){const r=ctx.sys.minigames?.start?await Promise.resolve(ctx.sys.minigames.start('lockpick',{difficulty:2,reason:'jail'})).catch(()=>null):{success:Math.random()<.45};if(r?.success){await H()?.fade?.(1,.6);S.clearHeat();const at=ctx.sys.world.spawnPoint(jail?.id||'dallas_police');pl.teleport(at.x,at.z);const env=ctx.sys.environment;env?.skipTo?.(23);release(pl);pl.setControl?.(true);await H()?.fade?.(0,.8);S.stats.breakouts++;ctx.bus.emit('law:jailbreak',{locationId:jail?.id});S.crime('jailbreak',{pos:pl.entity.pos.clone(),by:pl.entity,severity:.6});return true}
    S.say(null,'The turnkey found the wire in your shoe.')}
   release(pl);pl.setControl?.(true);if(pl.busted)pl.busted();else{S.clearHeat();pl.teleport?.(ctx.sys.world.spawnPoint(jail?.id||'dallas_police').x,ctx.sys.world.spawnPoint(jail?.id||'dallas_police').z);ctx.bus.emit('player:respawn',{reason:'jail'})}return true}
  finally{busy=false;P()?.setControl?.(true);release(P());S.holdFire=0}}
 function release(pl){if(pl?.entity){S.surrendered.delete(pl.entity.id);pl.entity.data.rig?.stop?.('hands_up')}prog.clear()}
 // ---- giving up on purpose
 function surrender(e){S.surrendered.add(e.id);e._gaveUp=S.now;e.data.rig?.play?.('hands_up',{loop:true});ctx.bus.emit('law:surrender',{id:e.id});for(const o of S.officers)if(d2(o.e.pos,e.pos)<30)o.fireT=Math.max(o.fireT,1.5)}
 S.surrender=e=>surrender(e||me());
 // ---- money
 S.bribePrice=()=>Math.round((15+Math.pow(Math.max(S.heat,.5),1.7)*22+S.f.record.bribes*6)/5)*5;
 const open=o=>o.alive&&!o.removed&&(o.faction==='police')&&o.data?.lawKind!=='posse'&&!o.data?.surrendered;
 function bribe(amount,officer){const e=me();if(!e)return false;amount=Math.max(0,+amount||0);const o=officer||ctx.entities.near(e.pos.x,e.pos.z,8,q=>q.kind==='ped'&&open(q)).sort((a,b)=>d2(a.pos,e.pos)-d2(b.pos,e.pos))[0];if(!o||S.heat>=3||S.lethal)return false;const pay=ctx.sys.economy?.spend?ctx.sys.economy.spend(amount,'Bribe'):(ctx.state.money>=amount&&(ctx.state.money-=amount,ctx.bus.emit('money',{delta:-amount,total:ctx.state.money,reason:'Bribe'}),true));if(!pay)return false;
  const odds=clamp(amount/S.bribePrice()*.78-S.f.record.officers*.04,0,.95);S.f.record.bribes++;if(Math.random()<odds){S.bark(o,pick(['I never saw this motor car. Go on.','Funny, my eyes ain\'t what they were.','Be over the county line by supper.']));S.clearHeat();ctx.bus.emit('law:bribed',{amount});return true}S.bark(o,pick(['You think I\'m for sale?','That\'s one more charge, friend.']));S.crime('resisting',{pos:e.pos.clone(),by:e,witnesses:[o]});return false}
 S.bribe=bribe;let mark=null;
 function ready(){const I=P()?.addInteraction;if(!I)return;const far=V(1e6,0,1e6);
  I({id:'law_bribe',pos:()=>mark?mark.pos:far,radius:2.7,hold:.7,priority:1,prompt:()=>`Slip him $${S.bribePrice()}`,enabled:()=>!!mark&&S.heat>=.5&&S.heat<3&&!S.lethal&&ctx.state.money>=S.bribePrice(),action:()=>{if(S.authority)bribe(S.bribePrice(),mark);else S.send('law.bribe',{amount:S.bribePrice()})}});
  I({id:'law_giveup',pos:()=>mark&&!S.surrendered.has(me()?.id)&&S.heat>=1?q3.copy(me().pos):far,radius:3,hold:1.3,priority:-2,prompt:()=>'Put your hands up',enabled:()=>!!mark&&S.heat>=1&&d2(mark.pos,me().pos)<20&&!P().inVehicle&&!busy,action:()=>{if(S.authority)surrender(me());else{me().data.rig?.play?.('hands_up',{loop:true});S.send('law.surrender',{})}}});
  for(const l of LOCATIONS)if(l.type==='police'){const at=ctx.sys.world.spawnPoint(l.id);I({id:'law_grease_'+l.id,pos:at,radius:2.4,hold:.8,prompt:()=>`Grease the desk sergeant ($${grease()})`,enabled:()=>S.heat<1&&(S.f.regions[S.jurisdiction]?.heat||0)>=.8,action:()=>{const g=grease();if(ctx.sys.economy?.spend?!ctx.sys.economy.spend(g,'Police'):ctx.state.money<g)return S.say(null,'Not enough money.');if(!ctx.sys.economy?.spend)ctx.state.money-=g;delete S.f.regions[S.jurisdiction];S.f.desc=null;S.say('Desk sergeant','That file? Must have fell behind the cabinet.')}})}}
 const grease=()=>Math.round((S.f.regions[S.jurisdiction]?.heat||1)*45/5)*5;
 function update(dt){const e=me();if((bribeT-=dt)<0){bribeT=.25;mark=null;if(e&&S.heat>0)for(const o of ctx.entities.near(e.pos.x,e.pos.z,22,q=>q.kind==='ped'&&open(q)))if(!mark||d2(o.pos,e.pos)<d2(mark.pos,e.pos))mark=o}
  for(const id of S.surrendered){const s=S.suspects.get(id);if(!s||busy)continue;if(s.e._gaveUp&&S.now-s.e._gaveUp>1&&(S.carOf(s.e)||s.e).vel.length()>2){S.surrendered.delete(id);s.e.data.rig?.stop?.('hands_up');S.crime('resisting',{pos:s.e.pos.clone(),by:s.e})}}
  for(const[id,k]of prog)if(S.now-k.t>.25){k.v-=dt*.8;if(k.v<=0)prog.delete(id)}const mine=e&&prog.get(e.id);if(mine&&!busy){shown=true;H()?.bar?.('law_arrest','Being arrested: break away',clamp(mine.v,0,1))}else if(shown){shown=false;H()?.bar?.('law_arrest','',null)}}
 return{approach,arrest,ready,update,take,get busy(){return busy},progress:id=>prog.get(id)?.v||0}}
