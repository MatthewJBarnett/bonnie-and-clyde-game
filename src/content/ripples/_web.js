// The arithmetic of Ripples. BCRippleWeb.cpp does the same sums in the same order: change both, then run _sim.mjs --parity. Whole hours, plain numbers, no chance but the seed.
export const STAGES=['fine','short','owing','gone','settled','bereaved','kin','lifted'],[FINE,SHORT,OWING,GONE,SETTLED,BEREAVED,KIN,LIFTED]=[0,1,2,3,4,5,6,7];
export const hash=(a,b)=>{let h=(a^Math.imul(b+0x9E3779B9|0,0x85EBCA6B))>>>0;h=Math.imul(h^h>>>16,0x7FEB352D)>>>0;h=Math.imul(h^h>>>15,0x297A2D39)>>>0;return(h^h>>>15)>>>0};
export const unit=(a,b)=>hash(a,b)%10000/10000;
const clamp=(v,a,b)=>v<a?a:v>b?b:v;
export class Web{
 constructor(records,seed){const by=k=>records.filter(r=>r.record===k);this.T=by('tuning')[0];this.seed=seed>>>0;this.A=by('area');this.P=by('place');this.H=by('house');this.X=by('trace');this.R=by('return');this.N=by('situation');
  const at=(l,k)=>l.findIndex(x=>x.key===k),area=k=>at(this.A,k);
  this.place=k=>at(this.P,k);this.house=k=>at(this.H,k);
  this.p=this.P.map(r=>({area:area(r.area),cash:1,owner:0,low:0,due:0,cause:0,hit:-1000,refill:-1000}));
  this.h=this.H.map(r=>({area:area(r.area),work:at(this.P,r.work),credit:at(this.P,r.credit),bank:at(this.P,r.bank),purse:1,stage:FINE,since:-1000,cause:0,due:0}));
  this.x=this.X.map(()=>({cause:0,since:-1000}));
  this.a=this.A.map(()=>({fear:0,peak:0,robs:0,need:0}));
  this.s=this.N.map(()=>-10000);
  this.stands=[];     // {who, gen, due}: who takes over from the dead
  this.causes={};     // deed id -> {hour, kind, place, area}
  this.used={};       // return -> hour
  this.nextId=1;this.play=0;this.nextAt=this.T.firstMinutes;this.pending=-1;this.pendingSince=0;this.pendingCause=0;this.lastKind='';this.lastCause=0;this.lastTone='';
  this.news=[];       // what the outside has to do: {what, ...}, emptied by whoever asks
 }
 say(what,o){this.news.push({what,...o})}
 // ---- what was done. d = {kind, area, place, house, cents, hour, item, keeper, id?}
 deed(d){const T=this.T,id=d.id||this.nextId;this.nextId=Math.max(this.nextId,id+1);const now=d.hour,P=d.place>=0?this.p[d.place]:null,R=d.place>=0?this.P[d.place]:null,a=d.area>=0?this.a[d.area]:null;
  const good=['gift','free','books'].includes(d.kind);this.causes[id]={hour:now,kind:d.kind,place:d.place,area:d.area};
  if(d.kind==='rob'||d.kind==='bank'||d.kind==='fire'){
   if(a){a.fear=Math.min(1,a.fear+T.fearRob);a.robs++}
   if(P){const full=d.kind==='fire'?1:clamp(d.cents/100/Math.max(50,R.value),0.35,1),hit=full*(R.insured?T.hitInsured:T.hit);P.cash=Math.max(0,P.cash-hit);P.cause=id;P.hit=now;
    if(d.kind==='fire'&&!P.due)P.due=now+T.ownerMin+hash(this.seed,id)%(T.ownerMax-T.ownerMin);
    this.h.forEach((h,i)=>{if(h.stage===BEREAVED)return;const thin=this.H[i].thin?T.thin:1;
     if(h.work===d.place&&R.payroll)this.pinch(i,T.friday*full*thin,id);
     else if(h.bank===d.place&&R.bank&&now<T.insuredFrom)this.pinch(i,T.savings*full*thin,id)})}}
  else if(d.kind==='kill'){
   if(a)a.fear=Math.min(1,a.fear+T.fearKill);
   if(P&&d.keeper){P.cash=Math.max(0,P.cash-0.4);P.cause=id;P.hit=now;if(!P.due)P.due=now+T.ownerMin+hash(this.seed,id)%(T.ownerMax-T.ownerMin)}
   if(!d.named&&a&&this.count(d.area,h=>h.stage===BEREAVED)<T.deadMax){const free=[];this.h.forEach((h,i)=>{if(h.area===d.area&&h.stage!==BEREAVED&&h.stage!==KIN&&h.stage!==GONE)free.push(i)});
    if(free.length){const i=free[hash(this.seed,id*7+1)%free.length];this.turn(i,BEREAVED,now,id);this.h[i].due=now+T.kinMin+hash(this.seed,id*7+2)%(T.kinMax-T.kinMin)}}}
  else if(d.kind==='gift'||d.kind==='books'){
   if(d.kind==='books')this.h.forEach((h,i)=>{if(h.bank===d.place)this.help(i,0.5,id,now)});
   else{let i=d.house;if(!(i>=0)&&d.area>=0){let least=9;this.h.forEach((h,j)=>{if(h.area===d.area&&h.stage!==BEREAVED&&h.purse<least){least=h.purse;i=j}})}
    if(i>=0)this.help(i,clamp(d.cents/1500,0.12,0.8),id,now)}
   if(P){P.cash=Math.min(1,P.cash+0.3)}}
  // things that travel: one of each at a time
  const words=[d.kind,...(d.place>=0?[d.kind+':'+R.key]:[]),...(d.item?[d.kind+':'+d.item]:[])];
  this.X.forEach((r,i)=>{const x=this.x[i];if(r.on.some(w=>words.includes(w))&&(!x.cause||now-x.since>r.steps[r.steps.length-1]+T.quiet)){x.cause=id;x.since=now}});
  return id}
 pinch(i,amount,id){const h=this.h[i];h.purse=Math.max(0,h.purse-amount);if(h.stage!==GONE)h.cause=id}
 help(i,amount,id,now){const h=this.h[i];if(h.stage===BEREAVED)return;h.purse=Math.min(1.6,h.purse+amount);h.cause=id;if(h.stage===GONE)h.purse=Math.max(h.purse,0.8);if(h.purse>=this.T.lifted&&h.stage!==LIFTED)this.turn(i,LIFTED,now,id)}
 turn(i,stage,now,cause){const h=this.h[i];h.stage=stage;h.since=now;h.due=0;if(cause)h.cause=cause;if(stage===FINE)h.cause=0;this.say('house',{house:i,stage})}
 count(area,f){let n=0;for(const h of this.h)if(h.area===area&&f(h))n++;return n}
 // ---- one day, at four in the morning
 day(now){const T=this.T;
  this.p.forEach((p,i)=>{const R=this.P[i];p.cash+=(1-p.cash)*(R.insured?T.healInsured:T.heal);p.low=p.cash<T.low?p.low+1:0;
   if((p.due&&now>=p.due)||p.low>=T.lowDays){p.owner++;p.due=0;p.low=0;p.cash=Math.max(p.cash,T.fresh);this.say('owner',{place:i,owner:p.owner})}
   if(p.cash>0.98&&!p.due)p.cause=p.owner?p.cause:0});
  this.h.forEach((h,i)=>{
   if(h.stage===BEREAVED){if(now>=h.due){h.purse=Math.max(h.purse,0.78);this.turn(i,KIN,now,0)}return}
   const w=h.work>=0?Math.min(1,this.p[h.work].cash*T.wage):0.9;h.purse+=T.bread*w-T.bread;
   if(w<0.95&&!h.cause)h.cause=this.p[h.work].cause;
   if(h.purse<0.5&&h.credit>=0&&this.p[h.credit].cash>T.creditFrom){const c=this.p[h.credit];h.purse+=T.creditGives;c.cash-=T.creditCosts;if(!c.cause)c.cause=h.cause}
   if(h.purse<T.reliefBelow)h.purse+=T.relief;
   if(h.purse<1&&w>=0.95)h.purse+=T.mend;
   if(h.purse>1)h.purse=Math.max(1,h.purse-T.joy);
   h.purse=clamp(h.purse,0,1.6);
   const age=now-h.since;
   if(h.stage===GONE){if(!h.due)h.due=h.since+T.settleMin+hash(this.seed,h.cause*7+3+i)%(T.settleMax-T.settleMin);if(now>=h.due){h.purse=Math.max(h.purse,0.8);this.turn(i,SETTLED,now,0)}}
   else if(h.stage===SETTLED||h.stage===KIN){if(age>=T.quiet)this.turn(i,FINE,now,0)}
   else if(h.stage===LIFTED){if(h.purse<T.liftedEnds)this.turn(i,FINE,now,0)}
   else if(h.stage===OWING&&h.purse<T.gone&&age>=T.goneAfter&&h.cause&&this.count(h.area,q=>q.stage===GONE)<T.goneMax)this.turn(i,GONE,now,0);
   else if(h.stage!==OWING&&h.purse<T.owing)this.turn(i,OWING,now,0);
   else if(h.stage===FINE&&h.purse<T.short&&h.cause)this.turn(i,SHORT,now,0);
   else if(h.stage!==FINE&&h.purse>=T.well)this.turn(i,FINE,now,0)});
  this.a.forEach((a,i)=>{a.fear*=T.fearKeep;if(a.fear>=T.fearHigh&&!a.peak){a.peak=1;this.say('guards',{area:i,on:true})}
   else if(a.fear<T.fearLow&&a.peak){a.peak=0;this.say('guards',{area:i,on:false});this.deed({kind:'guard',area:i,place:-1,house:-1,cents:0,hour:now})}
   const need=this.count(i,h=>h.stage===OWING||h.stage===GONE||h.stage===BEREAVED);if(need>=T.needHigh&&!a.need){a.need=1;this.say('relief',{area:i,on:true})}else if(!need&&a.need){a.need=0;this.say('relief',{area:i,on:false})}});
  const held=new Set([this.pendingCause,...this.h.map(h=>h.cause),...this.x.map(x=>x.cause),...this.p.map(p=>p.cause)]);
  this.a.forEach((_,i)=>held.add(this.latest(i)));for(const id in this.causes)if(!held.has(+id))delete this.causes[id];
  this.N.forEach((n,i)=>{if(now-this.s[i]>=n.hours&&this.holds(n.when,now)){this.s[i]=now;this.say('news',{situation:i})}})}
 // ---- conditions, in words
 test(when){const[k,a,b]=when.split(':');const none={ok:false,cause:0,since:0};
  if(k==='house'){const h=this.h[this.house(a)];return h&&b.split('|').includes(STAGES[h.stage])&&h.cause?{ok:true,cause:h.cause,since:h.since}:none}
  if(k==='trace'){const i=this.X.findIndex(x=>x.key===a),x=this.x[i];return x&&x.cause?{ok:true,cause:x.cause,since:x.since+this.X[i].steps[+b-1]}:none}
  if(k==='owner'){let best=none;this.p.forEach((p,i)=>{if(p.owner&&p.cause&&(a==='any'||this.A[p.area].key===a)&&(!best.ok||p.hit>best.since))best={ok:true,cause:p.cause,since:p.hit}});return best}
  const i=this.A.findIndex(x=>x.key===a);
  const hit=(f)=>{let best=none;this.a.forEach((q,j)=>{if((a==='any'||j===i)&&f(q)&&!best.ok)best={ok:true,cause:this.latest(j),since:0}});return best};
  return k==='fear'?hit(q=>q.peak):k==='need'?hit(q=>q.need):none}
 holds(when,now){const t=this.test(when);return t.ok&&now>=t.since}
 latest(area){let best=0;for(const id in this.causes)if(this.causes[id].area===area&&this.causes[id].kind!=='guard'&&+id>best)best=+id;return best}
 // ---- face to face. near(i) = metres from the players to the closest of a return's places
 choose(now,near){const T=this.T;
  if(this.pending>=0){const r=this.R[this.pending];if(now-this.pendingSince>T.waitHours||!this.test(r.when).ok){this.say('drop',{ret:this.pending});this.pending=-1;this.nextAt=this.play+4}return}
  if(this.play<this.nextAt)return;
  let best=-1,top=0,why=0;
  this.R.forEach((r,i)=>{if(this.used[i]!==undefined||r.kind===this.lastKind)return;const t=this.test(r.when);if(!t.ok||now<t.since)return;const c=this.causes[t.cause];if(!c||now-c.hour<r.after||now-c.hour>T.linkHours)return;
   const far=near(i);if(far>1500)return;
   const kind=Object.keys(this.used).filter(j=>this.R[j].kind===r.kind).length;
   const v=1+r.link-0.9*kind+(r.when[0]==='h'?1.4:0)+(t.cause===this.lastCause?-1.5:0)+(r.tone===this.lastTone?-0.7:0)+(far<500?1:0)-(now-c.hour)/T.linkHours+0.6*unit(this.seed,i*31+now);
   if(best<0||v>top){top=v;best=i;why=t.cause}});
  if(best>=0){this.pending=best;this.pendingCause=why;this.pendingSince=now;this.say('raise',{ret:best})}else this.nextAt=this.play+3}
 // The scene is over. `met`: they stayed long enough to see what it was about.
 returned(i,now,met,mended,worse){const T=this.T,r=this.R[i],cause=this.pending===i?this.pendingCause:this.test(r.when).cause;this.say('drop',{ret:i});if(this.pending===i)this.pending=-1;
  if(!met){this.nextAt=this.play+20;return}
  this.used[i]=now;this.lastKind=r.kind;this.lastTone=r.tone;this.lastCause=cause;this.nextAt=this.play+T.pauseMin+hash(this.seed,i*13+now)%(T.pauseMax-T.pauseMin);
  const h=r.when.startsWith('house:')?this.house(r.when.split(':')[1]):-1;
  if(h>=0&&mended)this.help(h,0.5,cause,now);if(h>=0&&worse)this.pinch(h,0.3,cause)}
 // ---- the dead and who comes after them
 died(who,now,area,left){const old=this.stands.find(s=>s.who===who),T=this.T,due=now+(left<T.people?T.standFast:T.standMin+hash(this.seed,now*3+this.stands.length)%(T.standMax-T.standMin));
  if(old){old.gen++;old.due=due}else this.stands.push({who,area,gen:1,due})}
 // ---- the floors. view[i] = {shut, price, full: hour at which the economy fills the safe again}
 floors(now,view){const T=this.T;
  this.A.forEach((A,ai)=>{for(const n of ['food','fuel','doctor','guns']){const L=A.needs[n].map(k=>this.place(k)),cheap=n==='food'&&L.every(i=>view[i].shut||view[i].price>T.priceCap);
    if(!cheap&&!L.every(i=>view[i].shut))continue;
    let best=-1,old=-1;for(const i of L){const age=this.p[i].hit<0?T.floorHours:now-this.p[i].hit;if(age>=T.floorHours&&age>old){old=age;best=i}}
    if(best>=0){this.say('restore',{place:best});view[best].shut=false;view[best].price=100;if(this.p[best].cash<T.fresh)this.p[best].cash=T.fresh}}
   let value=0;const last=Math.max(...A.places.map(k=>this.p[this.place(k)].refill));let pick=-1,most=0;
   // Something modest: enough to be worth the trouble, never the big safe again.
   let dark=0,oldest=-1,age=-1;
   for(const k of A.places){const i=this.place(k),v=this.P[i].value;if(view[i].shut){dark++;if(this.p[i].hit>=0&&now-this.p[i].hit>age){age=now-this.p[i].hit;oldest=i}}
    if(!v)continue;if(!view[i].shut&&view[i].full<=now)value+=v;else if(v>=A.minRob&&now-this.p[i].hit>=T.robAfter){const s=unit(this.seed,i+now)-v/A.minRob/2;if(pick<0||s>most){most=s;pick=i}}}
   if(dark>A.places.length*T.darkMost&&age>=T.darkHours){this.say('restore',{place:oldest});view[oldest].shut=false}
   if(value<A.minRob&&pick>=0&&now-last>=T.robEvery){this.p[pick].refill=now;this.say('refill',{place:pick});view[pick].full=now;view[pick].shut=false}})}
}
