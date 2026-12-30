import {LOC} from '../../data/locations.js';
import {rollLoot,WEAPONS} from './items.js';
import {clamp,dist,money} from './wallet.js';
// Armed robbery and after-hours burglary of any place with a till or a safe.
// `rob` is plain data. Only the authority changes it, through apply(); everyone else sends commands and mirrors snapshots.
const LINES={
 start:['This is a stick-up! Nobody be a hero!','Hands where I can see them! It is the bank\'s money, not yours!','Easy now. We want the money, not you.'],
 shout:['On the floor! Now!','Get down and stay down!','Face the wall, mister!'],
 comply:['Please, I have children.','Take it, just take it.','Do not shoot!','Lord have mercy.','All right, all right!'],
 vault:['I will open it. Keep that thing off me.','My hands are shaking. Give me a moment.'],
 timelock:['It is on a time lock! I swear to you, nobody can open it!'],
 refuse:['Then shoot me. It is not my money to give.','I do not know the combination, mister.'],
 reach:['He is reaching for something!','Watch the clerk! Under the counter!'],
 flee:['Help! They are robbing the place!'],
 alarm:['They tripped the alarm! Move!'],
 ledger:['There go the mortgages. Somebody will eat better this winter.']};
export function createRobbery(E,places){
 const {ctx}=E,V3=ctx.THREE.Vector3,tmp=new V3();let rob=null,P=null,job=null,lastSnap='',snapT=0,tick=0,aimT=0,work=null,late=[],outT=0;
 const pick=a=>a[Math.floor(ctx.rng()*a.length)],mp=()=>ctx.sys.multiplayer,meId=()=>E.me()?.id;
 const rec=id=>{const e=E.F(),r=e.places[id]||(e.places[id]={level:0,until:0,times:0});return r};
 const cased=id=>{const c=E.F().cased[id];return c&&E.day()-c.day<5?c:null};
 const crewWord=()=>E.crew().find(e=>e!==E.me())||E.me();
 // ---- talk to whoever acted, wherever they are playing
 const fx=(who,o)=>{if(who==='*'){all(o);return}if(!who||who===meId()||E.auth()&&!mp()?.connected)local(o);else mp()?.send?.('eco.fx',{who,...o})};
 function local(o){if(o.toast)E.toast(o.toast);if(o.sfx)E.sfx(o.sfx);if(o.clip)E.me()?.data?.rig?.play?.(o.clip,{upper:true});if(o.bills)E.fx?.bills(E.me()?.pos,o.bills);if(o.items)for(const k in o.items)E.addItem(k,o.items[k]);if(o.guns)for(const g of o.guns)E.giveWeapon(g);if(o.consume)E.removeItem(o.consume);if(o.ammoUse){const w=E.weaponsOwned()[o.ammoUse];if(w){if(w.ammo>0)w.ammo--;else if(w.mag>0)w.mag--}}if(o.summary)E.ui?.summary(o.summary)}
 const all=o=>{local(o);if(mp()?.connected)mp().send?.('eco.fx',{who:'*',...o})};
 const cmd=(c,a={})=>{const who=meId();if(E.auth())return apply(c,a,who);mp()?.send?.('eco.cmd',{c,a,who});return true};
 // ---- starting
 function check(id,forced){const prof=places.profile(id);if(!prof)return'There is nothing here worth taking';if(rob)return'One job at a time';const r=rec(id);if(!forced&&r.until>E.now())return`Boarded up since the last time. Try again in ${Math.ceil((r.until-E.now())/24)} days`;if(!forced&&LOC[id]?.type==='bank'&&places.bankHoliday())return'Closed by order of the President. Every bank in the country is shut';return null}
 function begin(id,o={}){const why=check(id,o.force||job?.id===id);if(why){fx(o.who,{toast:why});return false}P=places.resolve(id);if(!P)return false;const prof=places.profile(id),r=rec(id),R=ctx.rng,open=o.mode?o.mode==='holdup':places.isOpen(id)||!!prof.military||!!prof.mob||P.type==='train'||job?.id===id;
  const c=cased(id),big=(LOC[id]?.type==='bank'?places.tier(id)*(places.payday(id)?1.7:1):1)*(1+.08*Math.min(5,r.times))*(o.scale||1);const lvl=clamp(r.level,0,3),min=o.min||job?.opts?.min||0;
  let till=prof.till?R.range(...prof.till)*big*(open?1:.45):0,safe=prof.safe?R.range(...prof.safe)*big:0;if(min&&till+safe<min*1.2){const k=min*1.2/(till+safe||1);till*=k;safe*=k}
  rob={v:1,locationId:id,name:P.name,type:P.type,label:prof.label,mode:open?'holdup':'burglary',phase:'holdup',t:0,fear:open?45:0,alarm:null,eta:null,known:false,lineCut:!!(r.cut>E.now()),level:lvl,min,
   till:{left:prof.drawers||0,n:prof.drawers||0,each:prof.drawers?Math.round(till/prof.drawers*100)/100:0},safe:{state:prof.safe?'locked':'none',loads:prof.loads||0,left:prof.loads||0,each:prof.loads?Math.round(safe/prof.loads*100)/100:0,hard:clamp(prof.sec+(lvl>1?1:0),1,5),timelock:!!prof.vault&&R()<.18+.12*lvl&&!c},
   cases:prof.cases?4:0,ledger:LOC[id]?.type==='bank',bags:{},people:{},guards:0,shots:0,kills:0,masked:!!ctx.sys.player?.isMasked,hostage:null,noise:0,law:0};
  if(rob.safe.timelock&&P.type==='train')rob.safe.timelock=false;
  staff(prof,lvl,o);ctx.bus.emit('robbery:start',{locationId:id,mode:rob.mode});E.count(open?'holdups':'burglaries');tick=0;outT=0;
  if(open){const me=ctx.entities.get(o.who)||E.me();if(me)places.say(me,pick(LINES.start));for(const e of people()){ctx.sys.npc?.robberyReact?.(e)}if(o.shot)loud('shot');ctx.sys.audio?.music?.('tension',{fade:1.5});if(!rob.masked)fx(o.who,{toast:'Bare-faced. They will remember you'})}
  else fx(o.who,{toast:'Inside. Keep it quiet'});snap(true);return true}
 function staff(prof,lvl,o){const have=places.people(P,18);const add=(role,preset,name,i,x={})=>have.push(places.spawnPerson.call(null,P,{...x,role,preset,name,i,...posFor(role,i)}));
  const posFor=(role,i)=>{const re={clerk:/clerk|teller|keeper|bar|agent|tailor|smith/,guard:/guard/,customer:/custom|patron|guest|wait/}[role],s=(P.spots||[]).filter(q=>re.test(q.role||''))[i];if(s?.pos)return{pos:places.V(s.pos.x,s.pos.y,s.pos.z),heading:s.heading};
    const a=role==='clerk'?0:1.1+i*1.7,k=P.hasInterior?1.5:2.6,m=P.hasInterior?.5:.0,x=P.counter.x+(P.exit.x-P.counter.x)*m+Math.sin(P.heading+a)*k*(role==='clerk'?-.4:1),z=P.counter.z+(P.exit.z-P.counter.z)*m+Math.cos(P.heading+a)*k*(role==='clerk'?-.4:1);return{pos:places.V(x,ctx.sys.physics?.groundAt?.(x,z,P.counter.y+1.4)??P.counter.y,z),heading:Math.atan2(P.exit.x-x,P.exit.z-z)}};
  const n=r=>have.filter(e=>(e.data?.staffRole||e.data?.role)===r||(r==='clerk'&&e.data?.staffOf===P.id&&e.data.staffRole==='clerk')).length;
  const wantG=o.guards??(prof.guards+(lvl>1?1:0)-(rob.mode==='burglary'?Math.max(0,prof.guards-1):0));for(let i=n('guard');i<wantG;i++)add('guard',prof.mob?'gangster':'guard',prof.mob?'Bouncer':prof.military?'Sentry':'Bank guard',i,{weapon:prof.military?'rifle':'revolver',faction:prof.mob?'criminal':'guard',behavior:'guard'});
  if(rob.mode==='holdup'&&!prof.military){const[nm,pre]=places.keeper(P.id);const wantC=prof.vault&&P.type==='bank'?2:1;for(let i=have.filter(e=>e.data?.staffOf===P.id&&e.data.staffRole!=='guard'&&e.data.staffRole!=='customer').length;i<wantC;i++)add('clerk',P.type==='train'?'worker':pre,P.type==='train'?'Express messenger':i?'Bank manager':nm,i);
   const wantU=Math.max(0,prof.customers-have.filter(e=>!e.data?.staffOf).length);for(let i=0;i<wantU;i++)add('customer',pick(['man_town','woman_town','farmer','worker','man_town']),'Customer',i,{behavior:'idle'})}
  for(const e of have)person(e,prof)}
 const person=(e,prof)=>rob.people[e.id]||(rob.people[e.id]={role:e.data?.staffRole||(e.faction==='guard'||/guard|deputy|ranger/.test(e.data?.role||'')?'guard':e.data?.staffOf?'clerk':'customer'),courage:clamp(ctx.rng.range(.08,.55)+(e.faction==='guard'||e.data?.staffRole==='guard'?.35:0)+rob.level*.06+(prof?.armed?.3:0)+(cased(rob.locationId)?.wary?.12:0),0,1),fear:rob.mode==='holdup'?38+ctx.rng()*24:0,st:'up',act:0,seen:0,gun:!!(e.data?.weapon&&e.data.weapon!=='fists')||prof?.armed&&e.data?.staffRole==='clerk'});
 const people=()=>{const o=[];if(rob)for(const id in rob.people){const e=ctx.entities.get(id);if(e&&e.alive)o.push(e)}return o};
 // ---- commands
 function apply(c,a,who){const me=ctx.entities.get(who);
  if(c==='start')return begin(a.id,{...a,who});if(c==='cut')return cutLine(a.id,who);
  if(!rob||!me||me.data?.down||dist(me.pos,P.counter)>40&&!['release','drop'].includes(c))return false;const bag=rob.bags[who]||(rob.bags[who]={cash:0,weight:0,items:{},guns:[]}),pe=a.ped&&rob.people[a.ped],pm=a.ped&&ctx.entities.get(a.ped);
  switch(c){
   case'shout':places.say(me,pick(LINES.shout));for(const e of people()){const p=rob.people[e.id],d=dist(e.pos,me.pos);if(d<13&&p.st!=='fight'){p.fear=clamp(p.fear+34*(1-d/16)*(a.charm?1.2:1),0,100);if(e.id===a.ped)p.fear=Math.max(p.fear,62);p.act=0}}rob.noise+=.25;break;
   case'till':if(rob.till.left<=0)return false;rob.till.left--;take(bag,rob.till.each,who);fx(who,{sfx:'cash_register',bills:5,clip:'pickup'});break;
   case'fill':if(!pe||pe.st==='tied'||pe.fear<32||rob.till.left<=0){fx(who,{toast:'He is not scared enough to help you'});return false}pe.job='till';pe.jobT=0;pe.who=who;places.behave(pm,'scripted');places.move(pm,P.register);pm.data.rig?.play?.('pickup',{upper:true,loop:true});places.say(pm,pick(LINES.comply));break;
   case'vault':{if(!pe||rob.safe.state!=='locked')return false;const ok=clamp(.3+pe.fear*.0062+(a.charm||0)*.03-pe.courage*.35,.05,.96);if(rob.safe.timelock){places.say(pm,LINES.timelock[0]);rob.safe.told=true;break}if(ctx.rng()>ok){places.say(pm,pick(LINES.refuse));pe.refused=(pe.refused||0)+1;pe.fear=clamp(pe.fear+12,0,100);break}places.say(pm,pick(LINES.vault));pe.job='safe';pe.jobT=0;pe.who=who;places.behave(pm,'scripted');places.move(pm,P.safe);break}
   case'safe':if(rob.safe.state!=='locked')return false;openSafe(a.how||'crack',who);break;
   case'dynamite':if(rob.safe.state!=='locked')return false;rob.safe.state='fuse';rob.safe.fuse=5.5;fx(who,{ammoUse:'dynamite',toast:'Fuse lit. Get back!',sfx:'fuse'});for(const e of people())rob.people[e.id].fear=100;break;
   case'bag':{if(rob.safe.state!=='open'||rob.safe.left<=0)return false;const prof=places.profile(rob.locationId);let n=1;const mate=E.crew().find(e=>e.id!==who&&!ctx.sys.multiplayer?.connected&&dist(e.pos,P.safe)<5);if(mate&&rob.safe.left>1){n=2}let got=false;for(let i=0;i<n;i++){const cap=a.cap||30;if(bag.weight>=cap){fx(who,{toast:'You cannot carry any more. A bigger sack would help'});break}rob.safe.left--;got=true;take(bag,rob.safe.each,who);
      const per=(prof.items||0)/(prof.loads||1);let k=Math.floor(per)+(ctx.rng()<per%1?1:0);while(k-->0)give(bag,rollLoot(ctx.rng,rob.type==='bank'&&places.tier(rob.locationId)>1.4?'bank_big':prof.table));if(prof.arms){const g=prof.arms[prof.loads-1-rob.safe.left]||pick(prof.arms);bag.guns.push(g);bag.weight+=8;fx(who,{toast:WEAPONS[g].name+' into the sack'})}}
     if(got)fx(who,{sfx:'cloth',bills:prof.arms?0:8,clip:'pickup'});if(rob.safe.left<=0)rob.safe.state='empty';break}
   case'case':if(rob.cases<=0)return false;rob.cases--;give(bag,rollLoot(ctx.rng,'jewelry'));fx(who,{sfx:'glass_break',clip:'melee'});rob.noise+=.3;break;
   case'ledger':if(!rob.ledger)return false;rob.ledger=false;rob.burned=true;E.sympathy(8);E.F().ledgers=(E.F().ledgers||0)+1;places.say(me,LINES.ledger[0]);ctx.sys.nature?.ignite?.(P.safe.clone(),.8);fx(who,{sfx:'fire_whoosh'});ctx.bus.emit('economy:mortgages',{locationId:rob.locationId});break;
   case'disarm':if(!pe||!pe.gun)return false;pe.gun=false;pe.fear=Math.max(pe.fear,60);pm.data.weapon=null;ctx.sys.combat?.equip?.(pm,'fists');fx(who,{guns:['revolver'],toast:'You have his gun',sfx:'weapon_draw'});break;
   case'tie':if(!pe||pe.st==='fight')return false;pe.st='tied';pe.act=0;pe.job=null;places.behave(pm,'cower');fx(who,{consume:a.rope,sfx:'cloth'});break;
   case'hostage':if(!pe||rob.hostage||pe.st==='fight')return false;rob.hostage=a.ped;pe.st='hostage';pm.data.hostage=true;pm.data.hostageOf=who;places.behave(pm,'follow',{target:me,leader:me,distance:1.2});places.say(pm,'Please. I will do what you say.');if(rob.eta!=null)rob.eta+=20;E.count('hostages');break;
   default:return false}
  snap(true);return true}
 const take=(bag,n)=>{bag.cash=Math.round((bag.cash+n)*100)/100;bag.weight+=n/100*E.weight('cash100')},give=(bag,L)=>{for(const k in L){bag.items[k]=(bag.items[k]||0)+L[k];bag.weight+=L[k]*E.weight(k)}};
 function openSafe(how,who){rob.safe.state='open';if(how==='blast'){rob.safe.each=Math.round(rob.safe.each*85)/100;rob.safe.blown=true;E.fx?.bills(P.safe,40)}else E.sfx('safe_open',{pos:P.safe});ctx.sys.interiors?.openSafe?.(rob.locationId);E.count('safes');fx(who,{toast:how==='blast'?'The door is off. Some of it burned':'The safe is open'})}
 function cutLine(id,who){const L=LOC[id];if(!L)return false;rec(id).cut=E.now()+10;if(rob?.locationId===id)rob.lineCut=true;const p=L&&places.resolve(id);ctx.sys.law?.cutPhone?.(p?.door||tmp.set(L.x,0,L.z));const pole=nearPole(p.door,75);if(pole)ctx.sys.world.cutWires?.(pole);fx(who,{toast:'The line is dead',sfx:'wire_cut'});return true}
 function nearPole(pos,r){let b=null,bd=r*r;for(const p of ctx.sys.world.poles||[]){const d=(p.x-pos.x)**2+(p.z-pos.z)**2;if(d<bd&&!p.cut){bd=d;b=p}}return b}
 // ---- alarms and the law
 function loud(why){if(!rob)return;if(why==='shot')rob.shots++;for(const e of people()){const p=rob.people[e.id];p.fear=clamp(p.fear+(p.st==='fight'?0:42),0,100);p.act=0}raise(why==='shot'||why==='blast'?'heard':'bell')}
 function raise(kind){if(!rob)return;const prof=places.profile(rob.locationId),base=prof.eta*(1-rob.level*.1);if(prof.mob){if(!rob.alarm){rob.alarm='mob';rob.eta=22}return}
  const eta=kind==='bell'?base*.8:kind==='heard'?base*.7:base;const t=eta*(rob.lineCut?1.9:1);if(rob.alarm){if(rob.eta!=null)rob.eta=Math.min(rob.eta,t);if(kind!=='silent')rob.known=true}else{rob.alarm=kind;rob.eta=t;rob.known=kind!=='silent'||!!cased(rob.locationId);rob.report=kind==='silent'?t*.45:rob.lineCut?t*.4:3;if(rob.known){const w=crewWord();if(w)places.say(w,LINES.alarm[0])}}
  if(kind==='bell'&&!rob.bell){rob.bell=true}snap(true)}
 function report(sev){const prof=places.profile(rob.locationId);if(rob.reported)return;rob.reported=true;const m=rob.masked?.8:1.1;E.crime(rob.mode==='burglary'?'burglary':rob.type==='bank'?'bank_robbery':'robbery',{pos:P.door.clone(),severity:prof.severity*(sev??1)*m,locationId:rob.locationId})}
 function arrive(){const prof=places.profile(rob.locationId);if(prof.mob){for(let i=0;i<2+rob.level;i++){const p=P.door.clone();p.x+=Math.sin(P.heading)*(9+i)+Math.cos(P.heading)*(i-1)*2;p.z+=Math.cos(P.heading)*(9+i)-Math.sin(P.heading)*(i-1)*2;p.y=ctx.sys.world.heightAt(p.x,p.z);const e=ctx.sys.npc?.spawn?.({pos:p,preset:'gangster',role:'gangster',faction:'criminal',behavior:'hostile',weapon:i?'colt45':'shotgun',name:'Hired gun'});if(e)e.data.staffOf=P.id}fx('*',{toast:'The owners sent some friends'});return}
  report();const L=ctx.sys.law;if(L&&!L.disabled&&L.spawnPolice){const h=ctx.sys.world.randomRoadPoint?.(P.x,P.z,85)?.point||P.door;L.spawnPolice(h.clone?h.clone():h,2+Math.min(3,Math.round(prof.severity*.6))+rob.level,{kind:'police',vehicle:true})}fx('*',{toast:'The law is outside'})}
 // ---- the room, five times a second
 const dirTo=(a,b)=>{const dx=b.x-a.x,dz=b.z-a.z,l=Math.hypot(dx,dz)||1;return[dx/l,dz/l,l]};
 function crowd(dt){const crew=E.crew(),pl=ctx.sys.player;let sum=0,n=0;
  for(const id in rob.people){const p=rob.people[id],e=ctx.entities.get(id);if(!e||!e.alive){if(e&&p.st!=='dead'){p.st='dead';for(const q of people())rob.people[q.id].fear=clamp(rob.people[q.id].fear+50,0,100)}else if(!e)p.st='gone';continue}if(p.st==='fled'||p.st==='gone'){if(p.st==='fled'&&(p.out=(p.out||0)+dt)>(rob.lineCut?22:7)){p.st='gone';raise('silent')}continue}
   let w=0;for(const c of crew){const[dx,dz,d]=dirTo(c.pos,e.pos);if(d>15)continue;const me=c===pl?.entity,hd=c.heading,dot=Math.sin(hd)*dx+Math.cos(hd)*dz,gun=me?E.armed():true;if(!gun)continue;const aiming=me?pl.aim?.active:c.data?.net?.aim||!c.tags?.has('player');if(dot>.6)w=Math.max(w,aiming?(dot>.93?1:.7):.4);else if(!me&&dot>-.3)w=Math.max(w,.25)}
   p.seen=w>.2?0:p.seen+dt;if(p.st!=='tied'&&p.st!=='hostage')p.fear=clamp(p.fear+dt*(w>.9?34*(1-p.courage*.4):w>.2?w*11:-(3.2+p.courage*8)),0,w>.9?100:w>.2?Math.max(p.fear,78):100);else p.fear=Math.max(40,p.fear);
   if(p.st==='fight'){if(e.data.behavior==='surrender')p.st='down';continue}
   if(rob.mode==='burglary'){// a watchman who has not noticed anything yet
    const v=E.players().reduce((m,c)=>{const[dx,dz,d]=dirTo(e.pos,c.pos);return Math.max(m,d<14?(Math.sin(e.heading)*dx+Math.cos(e.heading)*dz>.35?1:.25)*(ctx.sys.player?.visibility??.5)*(1-d/15)+(ctx.sys.player?.noise||0)*.5*(1-d/15):0)},0);p.act=clamp(p.act+dt*(v>.12?v*1.1:-.15),0,1.01);if(p.act>=1){rob.mode='holdup';p.fear=20;p.act=0;places.say(e,'Who is there? Stop right there!');raise('bell');fight(e,p)}continue}
   if(p.job){p.jobT+=dt;const at=p.job==='till'?P.register:P.safe,need=p.job==='till'?3.4:7;if(dist(e.pos,at)>2.6&&p.jobT<6)p.jobT=Math.min(p.jobT,need-1.2);if(p.fear<14){p.job=null;places.behave(e,'surrender')}else if(p.jobT>need){p.jobT=0;if(p.job==='safe'){p.job=null;if(rob.safe.state==='locked')openSafe('key',p.who);places.behave(e,'surrender')}else{const bag=rob.bags[p.who]||(rob.bags[p.who]={cash:0,weight:0,items:{},guns:[]});if(rob.till.left>0){rob.till.left--;take(bag,rob.till.each);fx(p.who,{sfx:'cash_register',bills:4,toast:`${money(rob.till.each)} in the sack`})}if(rob.till.left<=0){p.job=null;e.data.rig?.stop?.('pickup');places.behave(e,'surrender')}}snap(true)}}
   else if(p.st!=='tied'&&p.st!=='hostage'){const nerve=p.courage*46;
    if(p.st==='up'&&p.fear>34&&(p.role!=='guard'||p.fear>70)){p.st='down';p.act=0;places.behave(e,p.role==='customer'&&ctx.rng()<.6?'cower':'surrender');if(ctx.rng()<.3)places.say(e,pick(LINES.comply))}
    else if(p.role==='guard'&&p.st==='up'&&p.gun){p.act+=dt;if(p.act>1.8+ctx.rng()*2)fight(e,p)}
    else if(p.fear<nerve&&p.seen>2.2){if(p.role==='guard'&&p.gun)fight(e,p);else if(p.role==='clerk'){if(!p.act){const w=crewWord();if(w&&w!==E.me())places.say(w,pick(LINES.reach));fx('*',{toast:'The clerk is reaching under the counter'})}p.act+=dt;if(p.act>3.2){p.act=0;p.fear=30;if(p.gun)fight(e,p);else raise(places.profile(rob.locationId).vault&&!rob.lineCut?'silent':'bell')}}else{p.st='fled';places.say(e,LINES.flee[0]);places.behave(e,'flee');places.move(e,P.exit.clone().add(tmp.set(Math.sin(P.heading)*14,0,Math.cos(P.heading)*14)),true)}}
    else if(p.act>0&&w>.2)p.act=Math.max(0,p.act-dt*3)}
   if(p.role!=='gone'){sum+=p.fear;n++}}
  rob.fear=n?Math.round(sum/n):0}
 function fight(e,p){if(p.st==='fight')return;p.st='fight';p.act=0;p.job=null;e.data.weapon||='revolver';places.say(e,'Drop it!');places.behave(e,'hostile',{target:E.me()});raise('heard')}
 // ---- leaving
 function total(){let c=0;const items={},guns=[];for(const k in rob.bags){const b=rob.bags[k];c+=b.cash;for(const i in b.items)items[i]=(items[i]||0)+b.items[i];guns.push(...b.guns)}return{cash:Math.round(c*100)/100,items,guns}}
 function finish(ok){const r=rob,prof=places.profile(r.locationId),T=total(),R=rec(r.locationId);const touched=T.cash>0||T.guns.length||Object.keys(T.items).length>0;
  if(ok&&touched){R.until=E.now()+prof.cooldown*24;R.times++;R.level=Math.min(3,(E.day()-(R.day??-99)<30?R.level:0)+1);R.day=E.day()}else if(r.mode==='holdup')R.until=Math.max(R.until,E.now()+12);
  const untied=people().some(e=>['down','up'].includes(r.people[e.id].st));
  if(!r.reported){const at=P.door.clone(),sev=prof.severity*(r.masked?.6:.9)*(untied?1:.5);if(!prof.mob&&(r.mode==='holdup'||touched&&ctx.rng()<.35))late.push({t:untied?9:45,go:()=>E.crime(r.type==='bank'?'bank_robbery':'robbery',{pos:at,severity:sev,locationId:r.locationId})})}
  let cut=0;const gang=(ctx.sys.npc?.gang?.members||[]).length;if(ok&&T.cash>40&&gang){cut=Math.round(T.cash*Math.min(.3,gang*.08));}
  const net=Math.round((T.cash-cut)*100)/100;if(ok&&net>0)E.addMoney(net,'Robbery: '+r.name);
  if(ok)for(const k in r.bags){const b=r.bags[k];if(Object.keys(b.items).length||b.guns.length)fx(k,{items:b.items,guns:b.guns})}
  const st=ctx.state;if(ok&&touched){st.fame=(st.fame||0)+Math.round(prof.fame*(r.masked?.6:1)*(r.type==='bank'?places.tier(r.locationId):1));st.bounty=(st.bounty||0)+Math.round(prof.bounty*(r.masked?.5:1)+r.kills*250);E.F().robberies++;E.sympathy(r.kills?-6*r.kills:prof.vault?2:r.type==='bank'?2:['store','cafe','filling','motel'].includes(r.type)?-2:0);E.count('robberies');E.count('stolen',net);if(r.type==='bank'){E.unlock('first_bank');E.count('banks')}if(!r.alarm&&r.mode==='holdup')E.unlock('clean_job')}
  if(r.hostage){const h=ctx.entities.get(r.hostage);if(h?.alive)hostages.push({id:r.hostage,from:P.door.clone()})}
  rob=null;P0=P;P=null;const out={success:!!ok&&touched,amount:net,locationId:r.locationId,items:T.items,weapons:T.guns,kills:r.kills,masked:r.masked,alarm:r.alarm,time:r.t,burned:!!r.burned};
  E.ui?.strip(null);bellS?.stop?.();bellS=null;work=null;ctx.bus.emit('robbery:done',{...out});if(job&&job.id===r.locationId){job.res(out);job=null}
  if(ok&&touched)all({sfx:'passed',summary:{name:r.name,cash:T.cash,cut,net,items:T.items,guns:T.guns,time:r.t,shots:r.shots,kills:r.kills,alarm:r.alarm,masked:r.masked,burned:!!r.burned}});snap(true);ctx.sys.profile?.autosave?.();return out}
 let P0=null,bellS=null;const hostages=[];
 function dropBag(id){const b=rob?.bags[id];if(!b||!(b.cash||b.guns.length||Object.keys(b.items).length))return;const e=ctx.entities.get(id);delete rob.bags[id];if(e)E.fx?.sack(e.pos,b)}
 // ---- multiplayer
 function snap(now){if(!mp()?.connected||!E.auth())return;const s=JSON.stringify(rob);if(s===lastSnap)return;if(!now&&ctx.elapsed-snapT<.25)return;snapT=ctx.elapsed;lastSnap=s;mp().send?.('eco.rob',rob)}
 let hooked=null;function hook(){const m=mp();if(!m?.on||hooked===m)return;hooked=m;const ids=()=>E.players().map(e=>e.id);
  m.on('eco.cmd',d=>{if(!E.auth()||!d||typeof d.c!=='string'||!ids().includes(d.who))return;const a=d.a&&typeof d.a==='object'?d.a:{};apply(d.c,{id:typeof a.id==='string'?a.id:undefined,ped:typeof a.ped==='string'?a.ped:undefined,how:a.how==='crack'?'crack':undefined,cap:clamp(+a.cap||30,10,100),charm:clamp(+a.charm||0,0,10),rope:a.rope==='rope'?'rope':undefined,mode:a.mode==='burglary'?'burglary':a.mode==='holdup'?'holdup':undefined},d.who)});
  m.on('eco.rob',d=>{if(E.auth())return;const was=rob;rob=d&&typeof d==='object'?d:null;P=rob?places.resolve(rob.locationId):null;if(was&&!rob)E.ui?.strip(null)});
  m.on('eco.fx',d=>{if(d&&(d.who==='*'||d.who===meId()))local(d)})}
 // ---- things that take a moment while you stay put
 function doWork(o){work={t:0,...o};return true}
 const api={get state(){return rob},get place(){return P},get job(){return job},get work(){return work},hostages,cmd,check,rec,cased,nearPole,total,doWork,
  // Missions call this. The job opens the place whatever the hour, and starts at once when you are already inside.
  rob(id,opts={}){return new Promise(res=>{if(!places.profile(id)&&!opts.min){res({success:false,amount:0,locationId:id});return}job={id,opts,res};if(rob?.locationId===id)return;const p=places.resolve(id),me=E.me();if(p&&me&&(opts.start||p.inside(me.pos.x,me.pos.z)&&ctx.sys.player?.isMasked))cmd('start',{id,force:true,...opts})})},
  cancelJob(id){if(job&&(!id||job.id===id)){job.res({success:false,amount:0,locationId:job.id});job=null}},
  abort(){if(rob)finish(false)},reset(){rob=null;P=null;job=null;work=null;late.length=0;hostages.length=0;bellS?.stop?.();bellS=null;E.ui?.strip(null)},
  crack(){const s=rob?.safe;if(s?.state!=='locked')return;const steth=!!E.hasTool('listen'),hard=clamp(s.hard-(steth?1:0)-(cased(rob.locationId)?.k>=3?.5:0),1,5);const G=ctx.sys.minigames;
   if(G?.start){const r=G.start('safecrack',{difficulty:hard,assist:steth,locationId:rob.locationId});if(r?.then){r.then(q=>{if(q?.success)cmd('safe',{how:'crack'});else E.toast('The dial beat you this time')}).catch(()=>slow(hard));return}}slow(hard)},
  update(dt){hook();for(let i=late.length;i--;)if((late[i].t-=dt)<=0){const l=late[i];late.splice(i,1);l.go()}
   const pl=ctx.sys.player,me=E.me();if(!me)return;
   if(work){const w=work;if(dist(me.pos,w.pos)>w.r||me.data?.down||ctx.input.context==='cutscene'){work=null;E.ui?.bar(null);E.toast('Interrupted')}else{w.t+=dt;if(w.tick&&(w.k=(w.k||0)-dt)<0){w.k=w.every||.6;w.tick()}E.ui?.bar(w.label,w.t/w.secs);if(w.t>=w.secs){work=null;E.ui?.bar(null);w.done()}}}
   if(!rob){// levelling a gun at the staff starts it
    const pn=E.near;if(pn&&places.profile(pn.id)&&pl.aim?.active&&E.armed()&&ctx.input.context==='game'&&!pl.inVehicle&&(pn.inside(me.pos.x,me.pos.z)||dist(me.pos,pn.counter)<6)){const t=pl.aim.target,hit=t?.kind==='ped'&&!E.isCrew(t)&&(t.data?.staffOf===pn.id||pn.inside(t.pos.x,t.pos.z))||ahead(me,pn,pl);aimT=hit?aimT+dt:0;if(aimT>.7){aimT=-3;const y=check(pn.id,job?.id===pn.id);if(!y)cmd('start',{id:pn.id})}}else aimT=Math.min(0,aimT+dt);freeHostages();return}
   if(!P||P.t<ctx.elapsed-1.5)P=places.resolve(rob.locationId)||P;
   if(E.auth()){rob.t+=dt;if(ctx.sys.player.isMasked===false&&rob.masked&&E.crew().some(c=>c===me)&&dist(me.pos,P.counter)<9&&rob.mode==='holdup'){rob.masked=false;E.toast('They saw your face')}
    if(rob.safe.state==='fuse'&&(rob.safe.fuse-=dt)<=0){const at=P.safe.clone();rob.safe.state='locked';openSafe('blast','*');at.y+=.7;if(ctx.sys.combat?.explode)ctx.sys.combat.explode(at,{radius:4.5,damage:95,source:me});else{ctx.bus.emit('explosion',{pos:at,radius:4.5,source:me});E.sfx('explosion',{pos:at})}loud('blast')}
    if((tick-=dt)<=0){const d=.2;tick=d;crowd(d);if(!rob)return;if(rob.mode==='burglary'){rob.noise=clamp(rob.noise+((ctx.sys.player?.noise||0)>.55?d*.22:-d*.05),0,1.2);if(rob.noise>=1){raise('bell');rob.noise=0}}snap()}
    if(rob.alarm){if(rob.report!=null&&(rob.report-=dt)<=0){rob.report=null;if(!places.profile(rob.locationId).mob){rob.known=true;report(.7)}}if(rob.eta!=null&&(rob.eta-=dt)<=0){rob.eta=null;rob.law=1;arrive()}}
    let inside=0,far=1e9;for(const c of E.crew()){const d=dist(c.pos,P.door),i=P.inside(c.pos.x,c.pos.z)||dist(c.pos,P.counter)<9;if(i&&(c.tags.has('player')||c===me))inside++;if(rob.bags[c.id]||c===me)far=Math.min(far,d)}
    rob.phase=inside?'holdup':'getaway';if(!inside){outT+=dt;if(far>(rob.alarm?70:38)||outT>240){finish(true);return}}else outT=0}
   const ring=rob.bell&&dist(me.pos,P.door)<130;if(ring&&!bellS)bellS=E.sfx('alarm_bell',{pos:P.door,loop:true,volume:.8})||null;else if(!ring&&bellS){bellS.stop?.();bellS=null}
   E.ui?.strip(rob,total(),E.capacity(),rob.bags[me.id])},
  onShot(ped,pos){if(!E.auth())return;if(rob&&P&&dist(pos,P.counter)<26&&E.isCrew(ped)){const inside=P.inside(pos.x,pos.z)||dist(pos,P.counter)<10;if(inside)loud('shot');else raise('heard')}else if(!rob&&E.near&&ped===E.me()&&places.profile(E.near.id)&&P0?.id!==E.near.id&&E.near.inside(pos.x,pos.z)&&!check(E.near.id,job?.id===E.near.id))cmd('start',{id:E.near.id,shot:true})},
  onDeath(e,src){if(rob&&rob.people[e.id]){if(E.isCrew(src)||!src)rob.kills++}},onDown(id){if(E.auth()&&rob&&rob.bags[id])dropBag(id)},onRespawn(){if(rob&&E.auth()&&!Object.keys(rob.bags).some(k=>{const e=ctx.entities.get(k);return e&&!e.data?.down}))finish(false)}};
 function ahead(me,pn,pl){const y=pl.cameraRig?.yaw??me.heading;for(const e of places.people(pn,12)){const[dx,dz,d]=dirTo(me.pos,e.pos);if(d<10&&Math.sin(y)*dx+Math.cos(y)*dz>.9)return true}return false}
 function slow(hard){const s=rob?.safe;if(!s||s.state!=='locked')return;doWork({label:'Working the dial',secs:5+hard*3.4-Math.min(4,E.stat('stealth')*.4),pos:P.safe.clone(),r:2.4,every:.7,tick:()=>E.sfx('safe_dial',{pos:P?.safe}),done:()=>cmd('safe',{how:'crack'})})}
 function freeHostages(){for(let i=hostages.length;i--;){const h=ctx.entities.get(hostages[i].id);if(!h||h.removed){hostages.splice(i,1);continue}if(!h.alive){E.sympathy(-12);hostages.splice(i,1);continue}}}
 api.release=(id,fare)=>{const i=hostages.findIndex(h=>h.id===id),e=ctx.entities.get(id);if(!e)return;if(i>=0)hostages.splice(i,1);if(rob?.hostage===id){rob.hostage=null;rob.people[id]&&(rob.people[id].st='gone')}e.data.hostage=false;const paid=fare&&E.spend(5,'Bus fare for a hostage');E.sympathy(paid?6:3);places.say(e,paid?'Five dollars? Well. Thank you, I suppose.':'You are letting me go?');places.behave(e,'flee');E.count('hostages_freed');ctx.bus.emit('economy:hostage',{pedId:id,paid:!!paid})};
 return api}
