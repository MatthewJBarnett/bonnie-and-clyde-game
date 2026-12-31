// The minds, without a game around them. Private/BCMindCore.cpp is the same thing in C++, function by function and roll by roll: change both, then run tools/minds-check.sh.
// Only + - * / floor min max on numbers, so that both give the same answer. Explained in docs/MINDS.md.
const T={nerve:0,greed:1,conscience:2,warmth:3,pride:4,patience:5,talk:6},S={hands:0,guns:1,wheels:2,charm:3};
export const HAVE=['gun','car','motor','truck','still','tools','ring','stall','store','land'];
export const FREE=0,JAIL=1,DEAD=2,GONE=3,WAITING=4;
export const hash=(a,b=0x9E3779B9)=>{let h=(Math.imul(a,0x85EBCA6B)^((b+0x9E3779B9+(a<<6)+(a>>>2))>>>0))>>>0;h^=h>>>15;h=Math.imul(h,0x2C1B3C6D)>>>0;h^=h>>>12;h=Math.imul(h,0x297A2D39)>>>0;h^=h>>>15;return h>>>0};
export const name32=s=>{let h=0x811C9DC5;for(const c of s.toLowerCase())h=Math.imul(h^c.charCodeAt(0),0x01000193)>>>0;return h};
export const h01=(a,b)=>(hash(a,b)&0xFFFFFF)/16777216;
const clamp=(x,a,b)=>Math.min(b,Math.max(a,x)),fl=Math.floor;
const FIRSTM='Clell Virgil Harlan Dewey Lester Orrie Milo Emmett Rufus Alvin Perry Thurman'.split(' '),FIRSTF='Velma Lula Inez Myrtle Edna Thelma Beulah Leona Estelle Jewel Ora Nettie'.split(' '),LAST='Suggs Crowder Mayfield Odom Ledbetter Stroud Renfro Pickett Gentry Vickers Tillman Easley Purcell Yates Akers Fenner'.split(' ');
// cents in the drawer or the box, what comes in a day, how well it is watched
const TILL={store:[5200,900,.2],cafe:[4200,800,.3],garage:[4800,800,.2],gunsmith:[5200,500,.8],clothing:[4600,500,.2],speakeasy:[9000,1800,.9],jewelry:[52000,2500,.8],hotel:[24000,2200,.6],mill:[21000,1500,.5],bank:[330000,16000,1.4]};
const TOWNS=['dallas','west_dallas','joplin','gibsland','boise_city'];

export const plain=data=>data.map(r=>r.key?{...r,id:r.key}:r);
export class Minds{
 // data: records of the bucket "minds"; places: locations.json entries {id,name,type,x,z,radius}; residents: residents.json. host: what only the game knows, all optional:
 //  held(placeId) a mission or a player's plan needs it; meet(mind,what,who) a player is there: true, false, or null when that cannot happen now
 constructor({data,places,residents=[],seed=1,host={}}){
  Object.assign(this,{seed:seed>>>0,now:8,host,strays:0,minds:[],byId:{},news:[],nextNews:1,lastBank:-1e9,lastBlood:-1e9,lastTurn:-1e9,lastNew:-1e9,lastLeft:-1e9,lastTruck:-1e9,townRob:{},watch:{},day:-1,made:0,fame:{},tills:0,election:75});
  this.places=places.map((p,i)=>{const t=TILL[p.type];return{i,id:p.id,name:p.name,said:p.said||p.name,type:p.type,x:p.x,z:p.z,town:'',cash:t?t[0]:0,cap:t?t[0]:0,fill:t?t[1]:0,guard:t?t[2]:0,guardUntil:-1,shutUntil:-1,last:-1e9,lastBy:'',times:0,here:[]}});
  this.pl={};for(const p of this.places)this.pl[p.id]=p;
  const towns=places.filter(p=>p.type==='town');for(const p of this.places){let best='',d=1e18;for(const t of towns){const q=(p.x-t.x)**2+(p.z-t.z)**2;if(q<d){d=q;best=t.id}}p.town=best}
  data=plain(data);const k=x=>data.filter(r=>r.kind===x);this.methods=k('method');this.methods.forEach((m,i)=>{m.i=i;m.h=name32(m.id);m.types=m.at.replace(/^(target|scout):/,'').split(',');m.aim=m.at.startsWith('target:')?1:m.at.startsWith('scout:')?2:0;m.places=this.places.filter(p=>m.at==='away'?['hotel','motel','camp'].includes(p.type):m.types.includes(p.type))});
  this.ambs=k('ambition');this.amb={};this.ambs.forEach((a,i)=>{a.i=i;this.amb[a.id]=a});this.chapters={};for(const c of k('chapter'))this.chapters[c.id]=c.pool;this.tales={};for(const t of k('tale'))this.tales[t.id]=t;
  const lifeOf={};for(const l of k('life'))lifeOf[l.resident]=l;
  this.seeds=[];for(const p of k('person'))this.add({...p});
  for(const r of residents){const l=lifeOf[r.id]||{};this.add(this.fromResident(r,l))}
  for(const m of this.minds)if(m.lost){const wings=this.minds.filter(x=>x.wing&&x.st!==WAITING),kill=wings[fl(h01(this.seed,77)*wings.length)],other=wings[(wings.indexOf(kill)+1)%wings.length];
   let n=0;for(let j=0;j<this.minds.length&&n<7;j++){const w=this.minds[(j*17+fl(h01(this.seed,78)*this.minds.length))%this.minds.length];if(w===m||w===kill||w===other||w.st!==FREE||w.town!==m.town)continue;n++;this.know(w,'killer',m.lost,n%4===3?other.id:kill.id,0,.6,'')}m.killer=kill.id;kill.killed=1}
  this.seedCount=this.seeds.length
 }
 fromResident(r,l){const t=[.45,.4,.6,.5,.45,.5,.45],has=w=>r.traits.includes(w),up=(k,v)=>t[T[k]]=clamp(t[T[k]]+v,.05,.95);
  if(has('brave'))up('nerve',.25);if(has('timid')||has('coward'))up('nerve',-.25);if(has('greedy'))up('greed',.3);if(has('honest'))up('conscience',.25);if(has('lawful'))up('conscience',.2);if(has('crooked'))up('conscience',-.3);if(has('kind'))up('warmth',.25);if(has('bitter'))up('warmth',-.25);if(has('proud'))up('pride',.3);
  if(has('cautious')||has('stubborn'))up('patience',.2);if(has('drunk'))up('patience',-.25);if(has('gossip')||has('talkative'))up('talk',.3);if(has('secretive'))up('talk',-.3);if(has('pious'))up('conscience',.1);
  const h=name32(r.id),sk=[.1+.3*h01(h,1),.1+.3*h01(h,2),.2+.4*h01(h,3),.3+.3*h01(h,4)+(has('kind')?.15:0)];
  // Somebody with a town for a job walks it; a home of their own stays the data's business.
  const place=q=>this.pl[q]&&this.pl[q].type!=='town'?q:'';
  const amb=l.ambition||(has('greedy')?'keep_house':has('pious')||has('kind')?'feed_street':'content');
  const evening=r.routine.filter(x=>x.from>=17&&x.from<22&&x.at!=='home'&&x.at!=='work'&&place(x.at));
  const feel={};for(const x in r.relations)feel[x]=r.relations[x].feel;
  return{id:r.id,name:r.name,age:r.age,gender:r.gender,homeAt:r.homeAt,haunt:evening.length?evening[0].at:place(r.work)||place(r.home)||'dallas_cafe',side:r.preset==='deputy'||r.preset==='ranger'||r.preset==='hamer'?'law':'citizen',traits:Object.fromEntries(Object.keys(T).map(k=>[k,t[T[k]]])),skills:{hands:sk[0],guns:sk[1],wheels:sk[2],charm:sk[3]},cash:l.cash??Math.round((has('poor')?4:20)*100),ambition:amb,job:place(r.work),crew:[],feel,love:l.love||'',lost:r.id==='della_bright'?'':'',mouths:l.mouths||0,has:l.has||[],tally:l.tally||{},bound:!!l.bound||!!r.essential||!l.resident,needed:!!this.host.needs?.has(r.id),resident:true}}
 add(p){this.seeds?.push(p);const i=this.minds.length,h=(this.seed^name32(p.id))>>>0,home=this.pl[p.homeAt.loc],ho=p.haunt&&this.pl[p.haunt];
  const m={i,id:p.id,name:p.name,g:p.gender,age:p.age,seed:h,rolls:0,side:p.side,x:home.x+p.homeAt.dx,z:home.z+p.homeAt.dz,home:home.i,town:home.town||home.id,haunt:ho?ho.i:-1,job:p.job?this.pl[p.job].i:-1,
   t:Object.keys(T).map(k=>clamp(p.traits[k]+(h01(h,20+T[k])-.5)*.16,.03,.97)),s:Object.keys(S).map(k=>clamp(p.skills[k]+(h01(h,30+S[k])-.5)*.1,.02,.98)),
   cash:fl(p.cash*(.6+.8*h01(h,40))),has:0,tally:[],feel:Object.entries(p.feel||{}).map(([id,v])=>({id,v})),known:[],exp:[],crew:[...(p.crew||[])],urges:[],owes:[],plan:[],
   amb:this.amb[p.ambition].i,step:0,stall:0,love:p.love||'',spouse:'',lost:(p.lost||'').replace(/_/g,' '),killer:'',killed:0,ally:'',allyUntil:0,foe:'',blood:0,mouths:p.mouths||0,wing:p.wing?1:0,bound:p.bound?1:0,needed:p.needed?1:0,back:0,resident:p.resident?1:0,made:+p.made||0,
   heat:0,named:0,st:p.day&&p.day>0?WAITING:FREE,from:p.day||0,jail:0,at:-1,px:0,pz:0,start:this.now,arrive:this.now,until:0,go:0,lead:'',day:fl(this.now/24),flags:0,gain:0,nplan:0,want:null,why:'',cost:0,alt:'',quiet:0,log:[],since:this.now,did:[],mood:'',rest:0,poor:0,born:hash(h,44)%365};
  m.px=m.x;m.pz=m.z;for(const k of p.has||[])m.has|=1<<HAVE.indexOf(k);for(const k in p.tally||{})m.tally.push({k,n:p.tally[k]});
  // Not everybody starts the story at page one.
  const a=this.ambs[m.amb].steps[0].want;if(a.t==='tally'&&a.n>2&&h01(h,41)<.5)this.count(m,a.k,fl(h01(h,42)*a.n*.5));
  m.until=this.now+h01(h,43)*6;m.crook0=p.side==='crook'?1:0;this.minds.push(m);this.byId[m.id]=m;for(const x of this.places)if(TILL[x.type]&&x.town===m.town&&h01(h,x.i+50)<.5)this.know(m,'till',x.id,'',fl(x.cap*(.4+.9*h01(h,x.i+90))),.25,'');
  if(m.st===FREE)this.tell(m,'start',{x:this.ambs[m.amb].id});return m}
 // ---- small things
 roll(m){return h01(m.seed,1000+m.rolls++)}
 get(m,k){const x=m.tally.find(x=>x.k===k);return x?x.n:0}
 count(m,k,n){const x=m.tally.find(x=>x.k===k);if(x)x.n+=n;else m.tally.push({k,n})}
 owns(m,k){return(m.has>>HAVE.indexOf(k)&1)===1||(k==='car'&&(m.has>>2&1||m.has>>3&1)===1)}
 feel(m,id){const x=m.feel.find(x=>x.id===id);return x?x.v:0}
 like(m,id,d){if(!id||id===m.id||d===0)return;const x=m.feel.find(x=>x.id===id);if(x)x.v=clamp(x.v+d,-100,100);else{if(m.feel.length>=24){let w=0;for(let i=1;i<m.feel.length;i++)if(Math.abs(m.feel[i].v)<Math.abs(m.feel[w].v))w=i;m.feel.splice(w,1)}m.feel.push({id,v:clamp(d,-100,100)})}}
 drift(m,k,d){m.t[T[k]]=clamp(m.t[T[k]]+d,.03,.97)}
 tell(m,id,o={}){const w=this.tales[id]?.weight??10;if(w<=20&&m.log.some(e=>e.id===id&&this.now-e.h<360))return;const e={h:this.now,id,a:o.a||'',p:o.p||'',m:o.m||0,w,x:o.x||''};m.log.push(e);if(m.log.length>24){let j=-1;for(let i=1;i<m.log.length-2;i++)if(j<0||m.log[i].w<m.log[j].w)j=i;m.log.splice(j,1)}this.onTale?.(m,e)}
 know(m,k,about,who,val,sure,from,at=this.now){let b=m.known.find(b=>b.k===k&&b.about===about&&(k!=='killer'||b.who===who));if(b){if(k==='killer'){b.sure=Math.min(1,b.sure+sure*.5);b.at=at;return b}if(at<b.at||k==='job'&&b.who==='me'&&at-b.at<48||(sure<b.sure*.6&&at-b.at<72))return null;Object.assign(b,{who,val,sure,from,at});return b}
  if(m.known.length>=14){let w=0;for(let i=1;i<m.known.length;i++){const s=x=>x.at+x.sure*200+(x.k==='killer'?1e6:0);if(s(m.known[i])<s(m.known[w]))w=i}m.known.splice(w,1)}
  b={k,about,who,val,sure,from,at};m.known.push(b);return b}
 belief(m,k,about){return m.known.find(b=>b.k===k&&b.about===about)}
 urge(m,k,who,worth,days){const u=m.urges.find(u=>u.k===k&&u.who===who);if(u){u.worth=Math.max(u.worth,worth);return}if(m.urges.length>=3)return;m.urges.push({k,who,worth,until:this.now+days*24});m.plan.length&&!m.go&&(m.plan=[])}
 tryHard(m){return clamp((400-m.cash)/2200,0,1)+(m.cash<100?.12*m.mouths:0)} // how desperate
 free(m){return m&&m.st===FREE}
 far(m,p){const x=p.x-m.px,z=p.z-m.pz,d=Math.sqrt(x*x+z*z)*1.25,car=this.owns(m,'car');return d<400?d/81:car?d/660+.1:d/420+1} // hours at 60 game seconds a second: 1.35, 11 and 7 m/s
 where(m){return m.at>=0?this.places[m.at]:null}
 townOf(m){return m.at>=0?this.places[m.at].town:m.town}
 // ---- choosing
 fitsWho(m,d){const w=d.who;if(d.risk>0&&d.wrong>.5&&(m.bound||m.needed))return false;if(w==='all')return true;if(w==='job')return m.job>=0;if(w==='crook')return m.side==='crook'||m.side==='fence'&&d.wrong<1.2||(!m.bound&&m.side==='citizen'&&!m.needed&&this.mayTurn()&&(!m.resident||this.strays<4));if(w==='law'||w==='fence')return m.side===w;if(w==='gambler')return m.t[5]<.42&&m.t[1]>.5&&!m.bound;if(w==='killer')return m.blood===1&&m.t[0]>.5&&!m.bound&&!m.needed;if(w==='corn')return this.ambs[m.amb].id==='county'||this.owns(m,'still');if(w==='forger')return this.ambs[m.amb].id==='presses';if(w==='numbers')return this.ambs[m.amb].id==='numbers'||this.get(m,'runners')>0;return false}
 // What they expect to go wrong: what the trade says, what happened to them, what they think they know about the place.
 risk(m,d,p){if(!d.risk)return 0;const e=m.exp.find(e=>e.i===d.i),n=e?e.n:0,b=e?e.bad:0;let r=(d.risk*4+b)/(4+n);if(d.skill)r*=1.3-.7*m.s[S[d.skill]];if(p&&d.aim===1){const k=this.belief(m,'job',p.id);r*=1+.35*p.guard+(k&&this.now-k.at<240?.8:0)}return Math.min(.9,r*(1+.12*m.heat))}
 limit(m){return Math.max(0,(1-m.t[2])*2.9+this.tryHard(m)*(1.25-m.t[2])+(m.side==='citizen'?-.55:0))} // how wrong a thing may be
 pick(m,d,sure=true){if(sure||!this.memo)return this.search(m,d,sure);if(this.memo[d.i]===undefined)this.memo[d.i]=this.search(m,d,sure);return this.memo[d.i]}
 search(m,d,sure){ // the best place for it that this person knows of
  if(d.at==='work')return m.job;if(d.at==='haunt')return m.haunt;if(d.at==='home')return-1;if(d.at==='town'||d.at==='who'||d.at==='love')return m.haunt;
  let best=-2,score=-1e18;for(const p of d.places){if(d.at==='away'&&p.town===m.town)continue;if(p.i===m.job&&d.aim&&d.wrong>1)continue;
   let s=-this.far(m,p)*3+h01(m.seed,p.i*7+d.h%1000+m.nplan)*4;
   if(d.aim){const j=this.belief(m,'job',p.id),b=this.belief(m,'till',p.id);if(j&&this.now-j.at<(p.type==='bank'?720:336))continue;const fresh=b&&b.sure>=.6&&this.now-b.at<=480;if(d.aim===1&&sure&&!fresh)continue;if(d.aim===1&&fresh)s+=6;if(this.belief(m,'shut',p.id)&&this.now-this.belief(m,'shut',p.id).at<48)continue;s+=(b?b.val*Math.max(.4,b.sure):p.cap*.3)/(p.type==='bank'?9000:500)}
   if(s>score){score=s;best=p.i}}return best}
 met(m,w){switch(w.t){case'cash':return m.cash>=w.n;case'have':return this.owns(m,w.k);case'tally':return this.get(m,w.k)>=w.n;case'crew':return 1+this.mates(m).length+(m.ally&&this.now<m.allyUntil?1:0)>=w.n;case'cool':return m.heat<w.n;
   case'case':return m.known.some(b=>b.k==='till'&&b.sure>=.6&&this.now-b.at<=480&&this.okCase(w.k,this.pl[b.about].type)&&!(this.belief(m,'job',b.about)&&this.now-this.belief(m,'job',b.about).at<336));case'gone':return m.st===GONE;case'even':case'took':case'sold':case'warned':case'paid':return!m.urges.some(u=>u.k===w.t&&u.who===w.who)&&!(w.t==='even'&&w.who&&m.foe===w.who)}return false}
 okCase(k,type){return k==='bank'?type==='bank':k==='safe'?type==='jewelry'||type==='hotel'||type==='mill'||type==='speakeasy':type==='store'||type==='cafe'||type==='garage'||type==='gunsmith'||type==='clothing'}
 gives(d,w){const g=d.gives;return g.t===w.t&&(g.k===w.k||w.t==='cash'||w.t==='cool'||(w.t==='have'&&w.k==='car'&&g.k==='motor'))}
 // Backwards from what is wanted: every way to get it, and for every way what it needs first. Cost is a bad feeling: hours, fear, shame. Returns null when there is no way.
 solve(m,w,deep,cash){if(this.met(m,w))return{cost:0,steps:[]};if(deep>5)return null;if(w.t==='tally'&&w.k==='seat')w={t:'tally',k:'votes',n:this.get(m,'votes')+15};
  let best=null,lim=this.limit(m);const fear=.2+1.6*(1-m.t[0]);
  for(const d of this.methods){if(!this.gives(d,w)||!this.fitsWho(m,d))continue;if(d.min&&m.s[S[d.skill]]<d.min)continue;if(cash&&w.t==='cash'&&d.needs.length)continue;
   if(d.do==='leave'&&(this.now-this.lastLeft<600||m.needed||m.resident&&this.away()>=4||m.spouse&&(this.byId[m.spouse].bound||this.byId[m.spouse].needed)))continue;if(m.bound&&(d.do==='leave'||d.cost>9500||d.id==='buy_ring'))continue;if(d.id==='shoot_him'&&this.now-this.lastBlood<240||m.blood&&w.t==='even'&&w.who===m.foe&&(d.do==='peace'||d.do==='beat'))continue;
   const p=this.pick(m,d,false);if(p===-2)continue;const place=p>=0?this.places[p]:null;this.looked++;
   if(d.wrong>lim){if(!m.bound&&d.wrong<lim+.7&&m.side==='citizen')this.lure=d.i;continue}
   let y=(d.yield[0]+d.yield[1])*.5;if(d.do==='rob'&&w.t==='cash'){const b=place&&this.belief(m,'till',place.id);y=(b?b.val:place?place.cap*.4:1000)*y*.01/(d.crew?2:1)}else if(d.do==='route')y*=Math.max(1,this.get(m,'route'));else if(d.do==='book'&&w.t==='cash')y*=Math.max(1,this.get(m,'runners'));else if(d.do==='dice')y*=.5+m.t[1]*.5;else if(d.crew)y*=.5;
   if(d.skill&&w.t==='cash'&&d.do!=='rob')y*=.6+.8*m.s[S[d.skill]];
   const miss=w.t==='cash'?w.n-m.cash:w.t==='tally'?w.n-this.get(m,w.k):w.t==='cool'?m.heat-w.n:1;let n=Math.ceil(miss/(w.t==='cool'?.7:Math.max(1,y)));n=clamp(n,1,40);if(d.times)n=1;
   const r=this.risk(m,d,place),each=d.hours*(.35+.7*(1-m.t[5]))+r*d.bad*fear+d.wrong*m.t[2]*9+d.low*m.t[4]*5+(place?this.far(m,place)*.6:0);
   if(d.do==='borrow'&&(m.why!=='need'||m.owes.length||!this.lender(m)))continue;if(d.do==='shoot'&&!m.foe)continue;
   let cost=each*(n>10?10+(n-10)*.6:n)*(.85+.3*h01(m.seed,d.h^(m.nplan>>1))),steps=[],ok=true;
   for(const q of d.needs){const s=this.solve(m,q,deep+1,cash||w.t==='cash');if(!s){ok=false;break}cost+=s.cost;steps.push(...s.steps)}
   if(!ok)continue;if(!best||cost<best.cost){if(best)this.second=best.steps[best.steps.length-1].d;best={cost,steps:[...steps,{d:d.i,p,n,who:w.who||'',w}]}}else this.second=d.i}
  return best}
 lender(m){for(const f of m.feel)if(f.v>25){const o=this.byId[f.id];if(this.free(o)&&o.cash>3000&&o.t[3]>.4)return o}return null}
 // What matters most now?
 choose(m){const a=this.ambs[m.amb],s=a.steps[m.step];let w={...s.want},pr=a.drive;if(w.t==='even')w.who=m.foe;m.why='ambition';
  if(m.cash<150){const q=m.cash<0?1.4:.95;if(q>pr){pr=q;w={t:'cash',k:'',n:900+500*m.mouths};m.why='need'}}
  if(m.heat>1.1){const q=m.heat*.34*(.5+m.t[5]);if(q>pr){pr=q;w={t:'cool',k:'',n:1};m.why='heat'}}
  for(const u of m.urges)if(u.worth>pr){pr=u.worth;w={t:u.k,k:'',n:1,who:u.who};m.why=u.k}m.want=w;return pr}
 think(m){m.nplan++;const pr=this.choose(m);this.lure=-1;this.second=-1;this.looked=0;this.memo=[];const s=this.solve(m,m.want,0,false);this.memo=null;m.cost=s?s.cost:-1;m.alt=this.second;
  const cap=(400+900*pr)*(.7+.6*m.t[5]);if(s&&s.steps.length&&s.cost<cap){m.plan=s.steps.map(x=>({...x}));m.stall=0;
   if(this.lure>=0&&this.roll(m)<(m.why==='ambition'?.04:.35)){const d=this.methods[this.lure],p=this.pick(m,d);if(p>=0)this.tell(m,'tempted',{p:this.places[p].id});this.drift(m,'conscience',.01)}return}
  if(m.why!=='ambition'){m.urges=m.urges.filter(u=>!(u.k===m.want.t&&u.who===m.want.who));if(m.why==='need')this.plain(m,3);else this.plain(m,1);return}
  // No way that they can see, or dare. Work, and look again in some days; after a while let it go.
  this.plain(m,4);if(!m.bound&&this.ambs[m.amb].id!=='content'&&++m.stall>=5&&!this.mates(m).some(o=>o.amb===m.amb&&o.stall<5))this.giveUp(m)}
 idle(m){const id=m.job>=0?'work':'odd_jobs';return this.methods.findIndex(x=>x.id===id)}
 plain(m,n){const d=this.methods[this.idle(m)],p=this.pick(m,d);m.plan=[{d:d.i,p,n,who:'',w:{t:'cash',k:'',n:1e9}}]}
 fits(m,id){const c=m.side==='crook'||m.side==='fence';switch(id){case'straight':return c&&(m.t[2]>.3||m.jail>0);case'big_job':return c&&m.t[0]>.52;case'west':return!m.bound&&!m.needed&&m.t[3]>.2;case'content':return m.t[1]<.75||m.bound===1;case'watch':return m.t[0]>.45&&!c;case'office':case'choir':return m.s[3]>.5&&!c;case'sweetheart':return!m.spouse&&!!this.sweet(m);case'column_man':return m.t[6]>.5;case'wheels':return!this.owns(m,'motor');case'shopkeeper':case'respectable':return!this.owns(m,'store');case'flash':return m.t[4]>.45;case'boss':case'dallas_box':case'river_run':case'presses':case'old_song':case'headlines2':case'cell_debt':return c&&(id!=='dallas_box'||m.s[0]>=.6)&&(id!=='cell_debt'||m.jail>0)&&(id!=='old_song'&&id!=='headlines2'||m.age>=33||m.jail>0);case'house':case'cradle':return!!m.spouse&&(id==='house'||m.age<44);case'headstone':return m.mood==='grief';case'far_town':return!m.bound&&!m.needed;case'hand_over':case'memoir':return m.age>=38;case'homestead':return!this.owns(m,'land');case'radio_voice':case'band':return m.s[3]>.4}return true}
 sweet(m){if(m.love&&this.free(this.byId[m.love])&&this.feel(m,m.love)>-20)return m.love;let best='',s=0;for(const o of this.minds){if(o===m||o.st!==FREE||o.bound||o.spouse||o.g===m.g||o.town!==m.town||Math.abs(o.age-m.age)>13)continue;const v=h01(m.seed,o.seed%9973)+this.feel(m,o.id)*.01;if(v>s){s=v;best=o.id}}return best}
 // What happened to somebody changes what they want: at once when it was bad enough, else when the present goal is over.
 chapter(m,k){const rank=['poor','rich','age','jail','wed','fright','grief'];if(m.st!==FREE||m.bound&&k!=='grief'&&k!=='wed')return;if(m.mood&&rank.indexOf(k)<rank.indexOf(m.mood))return;m.mood=k;if(m.bound)return;if(this.ambs[m.amb].id==='content')m.rest=Math.min(m.rest,this.now+72);else if((k==='grief'||k==='fright')&&this.roll(m)<.55-.35*m.t[5]){this.tell(m,'changed');this.drift(m,'nerve',-.02);this.next(m,m.amb,true)}}
 // The next thing somebody wants: out of what has happened first, then what follows from the last goal. Not the same again, unless it is long ago. Between two of them most people have a quiet season.
 next(m,from,now=false){const a=this.ambs[from],long=id=>m.did.some(d=>d.i===this.amb[id].i&&this.now-d.h<24*540);m.did.push({i:from,h:this.now});if(m.did.length>14)m.did.shift();let id='';
  if(a.id!=='content'&&!now&&h01(m.seed,3000+m.did.length)<(m.step<a.steps.length?.75:m.side==='crook'?.4:.62)){this.take(m,'content');m.rest=this.now+24*(12+80*h01(m.seed,3100+m.did.length)*(.5+m.t[5]));return}
  let best=-1;const look=(list,w)=>{for(const t of list){if(t===a.id||t==='content'||long(t)||!this.fits(m,t))continue;const v=w+h01(m.seed,name32(t)+m.did.length*7)+this.leaning(m,this.amb[t].sort);if(v>best){best=v;id=t}}};
  if(m.mood)look(this.chapters[m.mood],1);if(!id){look(a.then,.3);look(this.amb.content.then,0);look(this.ambs.filter(x=>!x.late).map(x=>x.id),-.4)}
  if(!id){this.take(m,'content');m.rest=this.now+24*60;return}
  const why=m.mood&&this.chapters[m.mood].includes(id)?m.mood:'';this.take(m,id);if(why)m.mood='';this.tell(m,why?'next_'+why:'next',{x:id})}
 // Which kind of wish is like them. A crook goes on wanting what crooks want until something stops it.
 leaning(m,k){const t=m.t,c=m.side==='crook'||m.side==='fence';switch(k){case'money':return.9*(t[1]-.5)+(c?.3:0);case'give':return.9*((t[3]+t[2])*.5-.5)-(c?.7:0);case'stage':return.9*((t[4]+t[6])*.5-.5)-(c?.3:0);case'crook':return c?1.1:-9}return.9*(t[5]-.5)-(c?.4:0)}
 take(m,id){m.amb=this.amb[id].i;m.step=0;m.stall=0;m.since=this.now;if(id==='straight'||id==='content')this.quit(m);m.plan=[];for(const s of this.amb[id].steps)if(s.want.t==='tally')m.tally=m.tally.filter(x=>x.k!==s.want.k);if(id==='sweetheart'){m.love=this.sweet(m);if(this.feel(m,m.love)<20)this.like(m,m.love,25)}}
 giveUp(m){const from=m.amb;this.tell(m,'gave_up',{x:this.ambs[from].id});this.drift(m,'pride',-.05);this.next(m,from)}
 advance(m){const a=this.ambs[m.amb];if(a.id==='content'&&!m.bound){if(this.now>=m.rest)this.next(m,m.amb);return}while(m.step<a.steps.length&&this.metStep(m,a.steps[m.step].want)){m.step++;m.plan=[];m.stall=0;m.since=this.now}if(m.step>=a.steps.length){if(m.bound){m.step=a.steps.length-1;if(a.steps[m.step].want.t==='tally')this.count(m,a.steps[m.step].want.k,-this.get(m,a.steps[m.step].want.k));return}if(a.id!=='content'&&a.id!=='sweetheart'){this.tell(m,'won',{x:a.id,m:m.cash});if(m.cash>30000&&!m.mood&&!m.log.some(e=>e.id==='next_rich'))m.mood='rich'}this.next(m,m.amb)}}
 metStep(m,w){if(w.t==='even')return m.foe==='done';return this.met(m,w)}
 // ---- doing
 window(d){return d.when==='day'?[8,17]:d.when==='evening'?[18,22]:d.when==='night'?[22,28]:[0,24]}
 begin(m){const day=fl(this.now/24),hour=this.now-day*24;
  if(!m.plan.length)this.think(m);const s=m.plan[0];if(!s){this.rest(m,this.now+8);return}
  const d=this.methods[s.d],e=m.exp.find(e=>e.i===d.i);if(d.gap&&e&&this.now-e.last<d.gap){const w=this.methods[this.idle(m)];if(this.owns(m,'stall')&&m.job<0||m.cash>6000&&m.job<0){this.rest(m,Math.min(this.now+10,e.last+d.gap));return}m.plan.unshift({d:w.i,p:this.pick(m,w),n:1,who:'',w:{t:'cash',k:'',n:1e9}});this.begin(m);return}
  if(d.aim===1){s.p=this.pick(m,d);if(s.p===-2){m.plan=[];this.rest(m,this.now+4);return}}
  const[a,b]=this.window(d);let t=hour;if(d.when==='night'&&hour<4)t+=24;
  if(t<a||t>=b){const at=day*24+a+(t>=b?24:0)+h01(m.seed,day*13+s.d)*1.2;
   // Until then: an evening among people, or bed.
   if(hour>=16&&hour<21&&m.haunt>=0&&at-this.now>2){m.go=2;this.walk(m,this.places[m.haunt]);m.until=Math.min(at,Math.max(m.arrive+1.5,this.now+3))}else this.rest(m,Math.min(at,this.now+(hour<7||hour>=21?10:5)));return}
  if(d.do==='rob'||d.crew){for(const c of m.crew){const o=this.byId[c];if(!this.free(o)||o.go&&o.lead)continue;o.lead=m.id}}
  m.go=1;if(d.at==='home'){m.at=-1;this.walkTo(m,m.x,m.z)}else if(d.at==='who'||d.at==='love'){const o=this.byId[d.at==='love'?m.love:s.who],q=o?this.where(o):null;q?this.walk(m,q):this.walk(m,this.places[m.haunt])}else this.walk(m,this.places[s.p]);m.until=m.arrive+d.hours}
 walk(m,p){this.walkTo(m,p.x,p.z);m.at=p.i}
 walkTo(m,x,z){m.start=this.now;m.arrive=this.now+this.far(m,{x,z});m.fx=m.px;m.fz=m.pz;m.px=x;m.pz=z}
 rest(m,until){m.go=0;m.at=-1;this.walkTo(m,m.x,m.z);m.until=Math.max(until,this.now+1)}
 finish(m){const s=m.plan[0];if(!s){m.go=0;return}const d=this.methods[s.d],p=m.at>=0?this.places[m.at]:null;m.go=0;if(p)this.crowd(m,p);
  const r=this.act(m,s,d,p);let e=m.exp.find(e=>e.i===d.i);if(d.risk>0||d.gap){if(!e){e={i:d.i,n:0,bad:0,last:0};m.exp.push(e)}e.last=this.now;e.n+=1;if(r===2)e.bad+=1;if(e.n>30){e.n=15;e.bad*=.5}}
  if(m.st!==FREE)return;if(r===0)s.n--;if(r!==0||s.n<=0||(s.w.t!=='cash'||s.w.n<1e8)&&this.met(m,s.w)){if(r===0)m.plan.shift();else m.plan=[]}
  if(m.why==='need'&&m.cash>=900)m.plan=[];this.advance(m)}
 // 0 done, 1 not this time, 2 went badly
 act(m,s,d,p){const y=()=>d.yield[0]+fl(this.roll(m)*(d.yield[1]-d.yield[0]+1)),sk=d.skill?m.s[S[d.skill]]:.5;
  if(d.who==='crook'&&d.wrong>=.5&&m.side==='citizen')this.cross(m,p);if(d.skill)m.s[S[d.skill]]=clamp(sk+.006,0,.98);if(d.cost&&d.do!=='buy'){if(m.cash<d.cost)return 1;m.cash-=d.cost}
  const bad=d.risk>0&&d.do!=='rob'&&d.do!=='hijack'&&this.roll(m)<d.risk*(1.3-.7*sk)*(1+.12*m.heat)*(1+(this.watch[p?p.town:m.town]||0)*.12);
  if(bad&&!['beat','shoot','ambush','dice','clue'].includes(d.do)){this.drift(m,'nerve',-.02);if(d.do==='scout'){m.heat+=.3;return 1}this.caught(m,p,d);return 2}
  switch(d.do){
  case'gain':case'straight':case'shift':if(d.gives.t==='cash')m.cash+=y();else this.count(m,d.gives.k,1);if(d.do==='shift')m.cash+=260;if(d.do==='straight'){m.cash+=160;if(this.get(m,'straight')===1)this.tell(m,'first_day');if(this.roll(m)<.02&&m.t[2]<.4){this.tell(m,'relapsed',{m:this.get(m,'straight')});this.count(m,'straight',-this.get(m,'straight'));this.drift(m,'conscience',-.03)}else this.drift(m,'conscience',.004)}if(d.tale)this.tell(m,d.tale,{p:p?p.id:'',m:d.cost});return 0;
  case'contest':{const won=this.roll(m)<.12+.45*sk+.03*this.get(m,d.needs.length?d.needs[0].k:'');if(won){const c=y();m.cash+=c;this.count(m,d.gives.k,1);this.tell(m,d.tale,{p:p.id,m:c});this.drift(m,'pride',.03);return 0}this.tell(m,d.tale+'_lost',{p:p.id});return 1}
  case'lift':case'con':{const c=fl(y()*(.6+.8*sk));m.cash+=c;m.gain+=c;m.heat+=d.do==='con'?.22:.07;if(d.gives.t==='tally')this.count(m,d.gives.k,1);if(d.tale)this.tell(m,d.tale,{p:p.id});if(d.do==='con'||m.gain>1500){this.tell(m,d.do,{p:p.id,m:m.gain});m.gain=0}this.drift(m,'conscience',-.004);return 0}
  case'strip':{const c=fl(y()*(.6+.8*sk));m.cash+=c;m.heat+=.2;this.count(m,'cars',d.gives.t==='tally'||1?1:0);this.tell(m,'strip',{p:p.id,m:c});return 0}
  case'dice':{const c=this.roll(m)<.42?y():-Math.min(m.cash,y());m.cash+=c;if(c<-900)this.drift(m,'patience',.01);return 0}
  case'borrow':{const o=this.lender(m);if(!o)return 1;const c=Math.min(y(),fl(o.cash/3));o.cash-=c;m.cash+=c;m.owes.push({who:o.id,c,due:this.now+240});this.tell(m,'borrowed',{a:o.id,m:c});return 0}
  case'route':{const c=y()*this.get(m,'route');m.cash+=c;m.heat+=.04;m.gain+=c;return 0}
  case'book':if(d.gives.t==='cash')m.cash+=y()*Math.max(1,this.get(m,'runners'));else{this.count(m,'book',1);m.cash+=y()*Math.max(1,this.get(m,'runners'))*60}m.heat+=.03;return 0;
  case'envelope':{const c=400+fl(this.roll(m)*700);if(p.cash<c)return 1;p.cash-=c;m.cash+=c;this.count(m,'envelopes',1);this.tell(m,'envelope',{p:p.id,m:c});m.heat+=.12;return 0}
  case'trade':{const c=y()+fl(this.tills*.04);this.tills=fl(this.tills*.8);m.cash+=c;return 0}
  case'buy':{if(m.cash<d.cost)return 1;m.cash-=d.cost;m.has|=1<<HAVE.indexOf(d.gives.k);const k={gun:'bought_gun',tools:'bought_tools',car:'bought_car',motor:'bought_motor',truck:'bought_truck',still:'bought_still',ring:'bought_ring',stall:'bought_stall',store:'bought_store',land:'bought_land'}[d.gives.k];this.tell(m,k,{p:p.id,m:d.cost});if(d.gives.k==='store')this.count(m,'shop',1);return 0}
  case'steal':m.has|=2;m.heat+=.35;this.tell(m,'stole_car',{p:p.id});return 0;
  case'scout':{if(this.now-p.last<336){this.know(m,'job',p.id,p.lastBy,0,1,'',p.last);this.tell(m,p.lastBy?'beaten':'beaten_unknown',{p:p.id,a:p.lastBy});if(p.lastBy)this.like(m,p.lastBy,-12*m.t[4]);return 1}
   this.know(m,'till',p.id,'',fl(p.cash*(1+(this.roll(m)-.5)*(.7-.5*m.t[5]))),.7+.3*m.t[5],'');this.tell(m,'cased',{p:p.id});return 0}
  case'recruit':return this.recruit(m,p);
  case'hide':m.heat=Math.max(0,m.heat-(d.at==='away'?1.1:.7));m.quiet=this.now+20;this.tell(m,d.at==='away'?'moved':'hid');return 0;
  case'court':return this.court(m);
  case'person':{const o=this.someone(m);if(d.id==='find_customer'){if(!p||this.get(m,'at:'+p.id)||this.roll(m)>.35+.5*sk)return 1;this.count(m,'at:'+p.id,1);this.count(m,'route',1);this.tell(m,'customer',{p:p.id});return 0}if(!o||this.roll(m)>.3+.6*sk)return 1;this.count(m,d.gives.k,1);this.like(o,m.id,6);this.like(m,o.id,6);this.tell(m,d.tale||{singers:'singer',runners:'hired',watchmen:'watchman'}[d.gives.k],{a:o.id,p:p?p.id:''});return 0}
  case'votes':{const n=fl(y()*(.5+sk));this.count(m,'votes',n);this.tell(m,d.cost?'supper':'votes',{p:p.id});return 0}
  case'ink':{this.count(m,'ink',1);m.heat+=.5;m.named=1;this.tell(m,this.roll(m)<.5?'ink_print':'ink',{});this.print('letter',m.id,p.id,0);return 0}
  case'clue':return this.clue(m);
  case'patrol':{this.count(m,'patrol',1);this.watch[m.town]=Math.min(4,(this.watch[m.town]||0)+.5);this.tell(m,'patrol');return 0}
  case'column':{const n=this.news.filter(n=>this.now-n.at<240&&n.id>this.get(m,'read')&&n.kind!=='letter').pop();if(!n){this.count(m,'column',this.roll(m)<.4?1:0);return 0}this.count(m,'read',n.id-this.get(m,'read'));this.count(m,'column',1);m.cash+=200;const o=n.who&&this.byId[n.who];if(o&&this.belief(m,'crook',o.id)){o.named=1;o.heat+=.5;this.tell(m,'column_named',{p:n.p,a:o.id})}else this.tell(m,'column',{p:n.p});return 0}
  case'feed':{this.count(m,'fed',1);this.tell(m,'fed');const o=this.poorest(m);if(o){o.cash+=150;this.like(o,m.id,12);this.like(m,o.id,4);if(o.side==='citizen')this.drift(o,'conscience',.01)}return 0}
  case'peace':{const o=this.byId[s.who];this.done(m,s.w.t,s.who);if(!this.free(o))return 0;const good=this.roll(m)<.35+.5*m.t[3];if(good){this.like(m,o.id,35);this.like(o,m.id,30);this.tell(m,'peace',{a:o.id});this.tell(o,'peace',{a:m.id})}else this.like(o,m.id,-10);return 0}
  case'beat':{const o=this.byId[s.who];if(!o){if(this.outside(m,'beat',s.who)===null)return 1;this.done(m,s.w.t,s.who);return 0}this.done(m,s.w.t,s.who);if(!this.free(o))return 0;const q=this.where(o)||p;if(this.roll(m)<.5+.4*(m.s[1]-o.s[1])){this.tell(m,'beat',{a:o.id,p:q.id});this.tell(o,'beaten_up',{a:m.id});this.drift(o,'nerve',-.03);this.like(o,m.id,-30);this.like(m,o.id,25)}else{this.tell(o,'beat',{a:m.id,p:q.id});this.tell(m,'beaten_up',{a:o.id});this.drift(m,'nerve',-.04)}return 0}
  case'shoot':return this.shoot(m,s,p);
  case'inform':return this.inform(m,s);
  case'warn':{const o=this.byId[s.who];if(!o){const r=this.outside(m,'warn',s.who);if(r===null)return 1;this.done(m,'warned',s.who);return 0}this.done(m,'warned',s.who);if(this.free(o)){o.quiet=this.now+48;o.heat*=.7;this.like(o,m.id,25);this.tell(m,'warned',{a:o.id});this.tell(o,'warned_by',{a:m.id})}return 0}
  case'repay':{const i=m.owes.findIndex(x=>x.who===s.who);this.done(m,'paid',s.who);if(i<0)return 0;const o=this.byId[s.who],x=m.owes[i];if(m.cash<x.c)return 1;m.cash-=x.c;m.owes.splice(i,1);if(o){o.cash+=x.c;this.like(o,m.id,12)}this.like(m,s.who,8);this.tell(m,'repaid',{a:s.who,m:x.c});return 0}
  case'ambush':{const o=this.byId[s.who];if(!o){const r=this.outside(m,'ambush',s.who);if(r===null)return 1;this.done(m,'took',s.who);return 0}this.done(m,'took',s.who);if(!this.free(o)||o.cash<800)return 1;if(this.roll(m)<.55+.3*(m.s[1]-o.t[0])){const c=fl(o.cash*.7);o.cash-=c;m.cash+=c;m.heat+=.2;this.tell(m,'held_up',{a:o.id,m:c});this.tell(o,'robbed_self',{a:m.id,m:c});this.like(o,m.id,-55);this.know(o,'crook',m.id,'',2,1,'');this.urge(o,'even',m.id,.75+.5*o.t[4],20)}else{this.tell(m,'held_up_bad',{a:o.id});this.drift(m,'nerve',-.05);this.like(o,m.id,-40)}return 0}
  case'leave':{if(this.now-this.lastLeft<600||m.needed||m.resident&&this.away()>=4)return 1;this.lastLeft=this.now;m.st=GONE;m.plan=[];const o=m.spouse&&this.byId[m.spouse];if(m.resident||o&&o.resident)m.back=m.until=this.now+24*(45+75*h01(m.seed,4000+m.did.length));if(this.free(o)&&!o.bound&&!o.needed){o.st=GONE;o.plan=[];o.go=0;o.back=o.until=m.back;this.tell(o,'west',{m:o.cash})}this.tell(m,'west',{m:m.cash});this.inherit(m);return 0}
  case'rob':return this.rob(m,s,d,p);
  case'hijack':return this.hijack(m,d,p)}
  return 0}
 done(m,k,who){m.urges=m.urges.filter(u=>!(u.k===k&&u.who===who));if(k==='even'&&m.foe===who)m.foe='done'}
 outside(m,what,who){return this.host.meet?this.host.meet(m,what,who):null}
 cross(m,p){m.side='crook';if(m.resident)this.strays++;this.lastTurn=this.now;this.tell(m,'first_crime',{p:p?p.id:'',m:0,x:String(Math.max(0,m.cash))})}
 someone(m){let best=null,s=-1e9;const p=m.at;for(let j=0;j<8;j++){const o=this.minds[fl(this.roll(m)*this.minds.length)];if(o===m||o.st!==FREE||o.town!==m.town)continue;const v=this.feel(m,o.id)+(o.at===p?40:0)+this.roll(m)*30;if(v>s){s=v;best=o}}return best}
 poorest(m){let b=null;for(const o of this.minds)if(o!==m&&o.st===FREE&&o.town===m.town&&o.cash<300&&(!b||o.cash<b.cash))b=o;return b}
 mates(m){return m.crew.map(c=>this.byId[c]).filter(o=>this.free(o))}
 quit(m){for(const c of [...m.crew]){const o=this.byId[c];if(o)this.part(m,o)}}
 recruit(m,p){let best=null,s=-1e9;if(this.host.meet){const w=m.known.find(b=>b.k==='seen'&&this.now-b.at<6);if(w&&this.feel(m,w.about)>=0&&this.roll(m)<.5){const r=this.outside(m,'propose',w.about);if(r!==null){this.tell(m,'proposal',{a:w.about});if(r){this.join(m,w.about);return 0}}}}
  for(const o of this.minds){if(o===m||o.st!==FREE||o.bound||o.needed||m.crew.includes(o.id)||o.crew.length>1||o.town!==m.town&&this.feel(m,o.id)<30||o.side==='law')continue;if(o.side==='citizen'&&(o.resident&&this.strays>=4||this.tryHard(o)<.2)||['straight','content','west'].includes(this.ambs[o.amb].id))continue;const v=this.feel(m,o.id)+o.s[1]*20+o.s[2]*20+(o.town===m.town?25:0)+this.roll(m)*30;if(v>s){s=v;best=o}}
  if(!best)return 1;const yes=.25+.3*best.t[1]+.4*this.tryHard(best)+this.feel(best,m.id)*.005-(best.heat>1?.2:0)-(best.t[2]>.6?.35:0);
  if(this.roll(m)<yes&&(best.side!=='citizen'||this.mayTurn())){if(best.side==='citizen')this.cross(best,p);m.crew.push(best.id);best.crew.push(m.id);this.like(m,best.id,20);this.like(best,m.id,20);this.tell(m,'partner',{a:best.id,p:p.id});this.tell(best,'partner',{a:m.id,p:p.id});return 0}
  this.tell(m,'refused',{a:best.id});if(best.side==='citizen')this.tell(best,'stayed',{a:m.id});this.know(best,'crook',m.id,'',1,1,'');this.like(m,best.id,-6);return 1}
 join(m,who){m.ally=who;m.allyUntil=this.now+96;this.like(m,who,8);if(!m.go)m.plan=[]}
 // The mission people of a town are needed as they are. When their last mission is over, their life is their own.
 setNeeded(id,on){const m=this.byId[id];if(!m||!!m.needed===on)return;m.needed=on?1:0;if(!on&&m.bound){m.bound=0;m.rest=0;m.since=this.now;m.plan=[]}}
 away(){let n=0;for(const m of this.minds)if(m.resident&&(m.st===JAIL||m.st===GONE))n++;return n}
 comeBack(m){m.st=FREE;m.back=0;m.at=-1;m.go=0;m.lead="";m.px=m.x;m.pz=m.z;m.arrive=this.now;m.day=fl(this.now/24);m.cash=fl(Math.max(0,m.cash)*.4)+200;m.heat=0;m.named=0;m.urges=[];this.take(m,'content');m.rest=this.now+24*14;m.until=this.now+1;this.tell(m,'came_back')}
 // Why somebody did it, or went: what those who know them would say. Out of what has happened to them, nothing is made up.
 reason(m){const last=ks=>m.log.filter(e=>ks.includes(e.id)).pop();if(m.st===GONE){const e=last(['widowed','friend_dead','jilted','robbed_self','beaten_up','hurt']);return e?{why:['widowed','friend_dead'].includes(e.id)?'grief':e.id==='jilted'?'love':'fright',who:e.a}:{why:'dream',who:''}}
  const c=last(['first_crime']);if(!c)return{why:m.side==='crook'?'greed':'mistake',who:''};const p=m.log.find(e=>e.id==='partner'&&Math.abs(e.h-c.h)<2);return p?{why:'crew',who:p.a}:{why:+c.x<200?'poor':'greed',who:''}}
 mayTurn(){return this.now-this.lastTurn>240}
 // Nobody can go too far: these limits are what a town on its guard looks like.
 mayRob(p){if(this.host.held&&this.host.held(p.id))return 0;if(p.shutUntil>this.now)return 0;if(this.now-p.last<(p.type==='bank'?960:336*(1+.6*Math.min(3,p.times))))return 0;if(p.type==='bank'&&this.now-this.lastBank<360)return 0;const t=this.townRob[p.town]||[];if(t.filter(h=>this.now-h<96).length>=(p.town==='dallas'?2:1))return 0;return p.cash>=p.cap*.3?1:2}
 rob(m,s,d,p){const with_=d.crew?this.mates(m).slice(0,3):this.mates(m).filter(o=>o.town===m.town).slice(0,1);if(d.crew&&!with_.length){if(m.ally&&this.now>=m.allyUntil-24){this.tell(m,'stood_up',{a:m.ally,p:p.id});this.like(m,m.ally,-15);m.ally=''}return 1}
  const ok=this.mayRob(p);if(this.now-p.last<336&&p.last>-1e8){this.know(m,'job',p.id,p.lastBy,0,1,'',p.last);this.tell(m,p.lastBy?'beaten':'beaten_unknown',{p:p.id,a:p.lastBy});if(p.lastBy){this.like(m,p.lastBy,-15*m.t[4])}return 1}
  if(ok!==1){this.tell(m,ok?'empty':'called_off',{p:p.id});this.know(m,'shut',p.id,'',0,1,'');return 1}
  const guns=d.skill==='guns',sk=m.s[S[d.skill]],n=1+with_.length;for(const o of with_)if(o.side==='citizen')this.cross(o,p);
  let r=d.risk*(1.3-.7*sk)*(1+.35*p.guard+(p.guardUntil>this.now?.9:0)+(this.watch[p.town]||0)*.15)*(1+.12*m.heat)*(guns&&n>1?.85:1);(this.townRob[p.town]||=[]).push(this.now);if(this.townRob[p.town].length>6)this.townRob[p.town].shift();if(p.type==='bank')this.lastBank=this.now;
  if(this.roll(m)<r){const w=(this.watch[p.town]||0)>1&&!guns?this.minds.find(o=>o.st===FREE&&o.town===p.town&&this.ambs[o.amb].id==='watch'):null;if(w){this.tell(w,'caught_him',{a:m.id,p:p.id});this.arrest(m,p,20+fl(this.roll(m)*15));return 2}
   const q=this.roll(m);p.last=this.now;p.lastBy=m.id;p.guardUntil=this.now+120;this.print(guns?'robbery_failed':'burglary_failed',m.id,p.id,0);
   if(guns&&q<.28){this.kill(m,p,'');for(const o of with_){o.heat+=1.5;this.urge(o,'cool','',1,6)}return 2}
   if(q<.55){this.arrest(m,p,p.type==='bank'?400:guns?30+fl(this.roll(m)*35):12+fl(this.roll(m)*18));for(const o of with_)if(this.roll(o)<.35)this.arrest(o,p,p.type==='bank'?400:25+fl(this.roll(o)*30));else o.heat+=1;return 2}
   if(guns&&q<.75){m.heat+=1.2;this.tell(m,'hurt',{p:p.id});this.drift(m,'nerve',-.08);this.chapter(m,'fright');m.until+=60;m.quiet=this.now+72;return 2}
   m.heat+=.8;this.tell(m,'slipped',{p:p.id});this.drift(m,'nerve',-.04);return 2}
  const y=(d.yield[0]===d.yield[1]?(guns?45+fl(this.roll(m)*26):30+fl(this.roll(m)*21)):d.yield[0]+fl(this.roll(m)*(d.yield[1]-d.yield[0]+1)));
  const pct=p.type==='bank'?14+fl(this.roll(m)*17):y,take=fl(p.cash*pct/100);p.cash-=take;p.last=this.now;p.lastBy='';p.times++;p.guardUntil=this.now+(guns?120:60);if(guns)p.shutUntil=this.now+(p.type==='bank'?24:6);this.tills+=take;
  // Shares. Somebody greedy counts them alone.
  let mine=fl(take/n);const cheat=with_.length&&m.t[1]>.68&&this.roll(m)<m.t[1]*.5;if(cheat)mine=fl(take/n*1.5);const theirs=with_.length?fl((take-mine)/with_.length):0;m.cash+=mine+(take-mine-theirs*with_.length);
  const id=p.type==='bank'?(with_.length?'bank':'bank_player'):!guns?(p.cap>15000?'safe':'burgled'):with_.length?'rob_store_with':'rob_store';this.tell(m,id,{p:p.id,m:take,a:with_.length?with_[0].id:''});
  for(const o of with_){o.cash+=theirs;this.tell(o,id,{p:p.id,m:take,a:m.id});this.after(o,d,p,true);if(cheat){this.tell(o,'cheated',{a:m.id,m:fl(take/2)});this.like(o,m.id,-45);if(o.t[4]>.45||o.t[1]>.6)this.urge(o,'even',m.id,.7+.5*o.t[4],15);if(this.feel(o,m.id)<0)this.part(o,m)}else{this.like(o,m.id,8);this.like(m,o.id,8)}}
  this.after(m,d,p,false);if(d.gives.t==='tally')this.count(m,d.gives.k,1);for(const o of with_){const a=this.ambs[o.amb].steps[o.step];if(a&&a.want.t==='tally'&&(a.want.k==='banks'&&p.type==='bank'||a.want.k==='stickups'&&guns))this.count(o,a.want.k,1)}
  if(guns&&this.roll(m)<.05*(1.4-m.t[2])&&this.now-this.lastBlood>288){this.lastBlood=this.now;const who=this.invent(m,m.rolls);this.tell(m,'bystander',{p:p.id,a:'~'+who});m.heat+=2;m.named=1;this.drift(m,'conscience',m.t[2]>.4?.08:-.05);this.print('killing',m.id,p.id,0,who);for(const o of with_){o.heat+=1;if(o.t[2]>.45)this.part(o,m)}}
  const seen=this.roll(m)<.22+.35*(1-m.t[5])+(guns?.12:-.1);if(seen){p.lastBy=m.id;m.heat+=guns?1:.5;m.named=1;this.tell(m,'seen',{p:p.id})}else m.heat+=.35;
  let who=seen?m.id:'';if(!seen){const f=this.scape(m,p);if(f){who=f;const o=this.byId[f];if(o){o.heat+=.9;o.named=1;this.tell(o,'blamed',{p:p.id});if(o.t[4]>.5)this.like(o,m.id,0)}else this.tell(m,'blamed_you',{p:p.id,a:f})}}
  this.print(p.type==='bank'?'bank':guns?'robbery':'burglary',who,p.id,take);this.victims(m,p,seen);return 0}
 scape(m,p){const h=this.roll(m);let best='',s=.45;for(const id in this.fame)if(this.fame[id]*.8>s&&h<.4){s=this.fame[id]*.8;best=id}if(!best&&h>.8)for(const o of this.minds)if(o!==m&&!m.crew.includes(o.id)&&o.st===FREE&&o.named&&o.town===p.town){best=o.id;break}return best}
 victims(m,p,seen){for(const o of this.minds)if(o.st===FREE&&o.job===p.i&&o!==m){if(!o.bound||seen)this.tell(o,'robbed_by',{a:seen?m.id:'',p:p.id});if(seen){this.know(o,'crook',m.id,'',2,1,'');this.like(o,m.id,-35)}this.know(o,'job',p.id,seen?m.id:'',0,1,'')}}
 after(m,d,p,second){this.know(m,'job',p.id,'me',0,1,'');this.drift(m,'nerve',.02);this.drift(m,'conscience',-.012);m.heat+=second?.3:0;m.gain=0;if(m.t[4]*(1.15-m.t[5])>.34)m.flags|=1}
 part(a,b){a.crew=a.crew.filter(x=>x!==b.id);b.crew=b.crew.filter(x=>x!==a.id);if(a.lead===b.id)a.lead='';this.tell(a,'left_crew',{a:b.id})}
 hijack(m,d,p){if(this.now-this.lastTruck<288)return 1;const o=this.minds.filter(o=>o!==m&&this.free(o)&&this.owns(o,'truck')&&!m.crew.includes(o.id)&&this.get(o,'route')>0&&this.ambs[o.amb].id!=='straight')[0];if(!o)return 1;const sk=m.s[1];if(this.roll(m)<d.risk*(1.3-.7*sk)){this.tell(m,'hurt',{p:p.id});m.heat+=.4;this.drift(m,'nerve',-.06);this.chapter(m,'fright');this.like(o,m.id,-40);return 2}const c=d.yield[0]+fl(this.roll(m)*(d.yield[1]-d.yield[0])),w=this.mates(m)[0];m.cash+=fl(c/(w?2:1));if(w){w.cash+=fl(c/2);this.tell(w,'hijack',{a:o.id,p:p.id,m:c})}o.cash-=fl(c/2);this.lastTruck=this.now;this.tell(m,'hijack',{a:o.id,p:p.id,m:c});
  const known=this.roll(m)<.5;this.tell(o,'hijacked',{p:p.id,m:c});if(known){this.like(o,m.id,-60);this.know(o,'crook',m.id,'',2,1,'');this.urge(o,'even',m.id,.75+.5*o.t[4],20)}m.heat+=.2;return 0}
 invent(m,n){const h=hash(m.seed,n+5000),f=h&1;return(f?FIRSTF[hash(h,1)%FIRSTF.length]:FIRSTM[hash(h,1)%FIRSTM.length])+' '+LAST[hash(h,2)%LAST.length]}
 kill(m,p,by,hand=false){if(m.resident&&!hand){ // residents die only by a player's hand: BCLife buries them. Here they are hit, and taken.
   this.tell(m,'hurt',{p:p?p.id:''});this.drift(m,'nerve',-.08);this.chapter(m,'fright');if(m.side==='crook')this.arrest(m,p,60);return}
  m.st=DEAD;m.plan=[];this.lastBlood=this.now;const last=this.ambs[m.amb];this.tell(m,'killed',{p:p?p.id:'',a:by,x:last.id});for(const o of this.minds){if(o.st!==FREE)continue;o.crew=o.crew.filter(c=>c!==m.id);const f=this.feel(o,m.id);if(o.spouse===m.id){o.spouse='';o.love='';this.tell(o,'widowed',{a:m.id});this.chapter(o,'grief');continue}if(f>35){this.tell(o,'friend_dead',{a:m.id});if(f>55)this.chapter(o,o.side==='crook'?'fright':'grief');if(by&&by!==o.id&&o.t[0]>.6&&this.feel(o,m.id)>60)this.urge(o,'even',by,1.2,30);else if(o.side==='crook')this.drift(o,'conscience',.06)}}this.print('shot',m.id,p?p.id:'',0,m.name);this.inherit(m)}
 // What somebody leaves behind is not left lying: the route, the runners, the gang, the shop.
 inherit(m){const r=this.get(m,'route'),n=this.get(m,'runners');if(r||n){let b=null,s=.9;for(const o of this.minds){if(o===m||o.st!==FREE||o.side!=='crook'||['straight','content','west'].includes(this.ambs[o.amb].id)||o.town!==m.town&&!m.crew.includes(o.id))continue;const v=o.t[1]+o.t[0]+(m.crew.includes(o.id)?1:0)+this.feel(o,m.id)*.003;if(v>s){s=v;b=o}}
   if(b){if(r)this.count(b,'route',Math.max(1,fl(r*.6)));if(n)this.count(b,'runners',Math.max(1,fl(n*.6)));b.has|=m.has&24;b.amb=this.amb[r?'county':'numbers'].i;b.step=0;b.stall=0;b.since=this.now;b.plan=b.go?b.plan:[];this.tell(b,'took_over',{a:m.id});for(const c of m.crew){const o=this.byId[c];if(o!==b&&this.free(o)&&!b.crew.includes(c)&&b.crew.length<3&&this.feel(o,b.id)>=0){b.crew.push(c);o.crew.push(b.id)}}m.tally=m.tally.filter(x=>x.k!=='route'&&x.k!=='runners')}}
  if(this.owns(m,'store')){let b=null;for(const o of this.minds)if(o!==m&&o.st===FREE&&!o.bound&&o.town===m.town&&this.ambs[o.amb].id==='shopkeeper'&&o.cash>=9000&&(!b||o.cash>b.cash))b=o;if(b){b.cash-=9000;b.has|=256;m.has&=~256;this.count(b,'shop',1);this.tell(b,'took_shop',{a:m.id})}}}
 // Somebody else stands where a dead resident stood. The game has named them; from now on they want something too.
 standIn(old,id,name,g,age){const o=this.byId[old];if(this.byId[id]||!o)return;const h=hash(this.seed,name32(id)),t={},s={},A=['keep_house','settle_up','shopkeeper','feed_street'];if(o.st!==DEAD&&o.st!==GONE)this.playerKills('',old,false);Object.keys(T).forEach((k,i)=>t[k]=.25+.5*h01(h,i+3));t.conscience=.4+.5*t.conscience;Object.keys(S).forEach((k,i)=>s[k]=.15+.5*h01(h,i+13));
  const p=this.places[Math.max(0,o.job>=0?o.job:o.haunt)].id;this.add({id,name,age,gender:g,homeAt:{loc:p,dx:0,dz:0},haunt:p,job:o.job>=0?p:'',side:'citizen',traits:t,skills:s,cash:800+hash(h,6)%2000,ambition:A[hash(h,7)%4],feel:{},has:[],tally:{},bound:!!o.bound,needed:!!o.needed,resident:true,made:3})}
 caught(m,p,d){if(d.wrong<=0){this.tell(m,'beaten_up',{a:''});this.drift(m,'nerve',-.03);return}if(d.bad>=90||this.roll(m)<.4)this.arrest(m,p,d.bad>=90?10+fl(this.roll(m)*20):3+fl(this.roll(m)*6));else{m.heat+=.6;this.tell(m,'slipped',{p:p?p.id:''});}}
 arrest(m,p,days){if(m.bound||m.needed||m.st!==FREE)return;if(m.resident){if(this.away()>=4){const c=Math.min(Math.max(0,m.cash),1500);m.cash-=c;m.heat=0;m.named=0;this.tell(m,'fined',{m:c});return}days=Math.min(days,90)}m.st=JAIL;m.plan=[];m.go=0;m.jail=this.now+days*24;m.until=m.jail;m.lead='';this.tell(m,days>150?'arrested_long':'arrested',{p:p?p.id:'',m:days});this.print('arrest',m.id,p?p.id:'',days);
  for(const c of m.crew){const o=this.byId[c];if(!this.free(o))continue;if(m.t[6]*.6+(this.feel(m,c)<10?.35:0)-this.feel(m,c)*.004>this.roll(m)){o.heat+=1.4;o.named=1;this.tell(m,'talked_self',{a:c});this.tell(o,'talked',{a:m.id});this.like(o,m.id,-45);m.jail-=days*24*.3;m.until=m.jail}}
  for(const o of this.minds)if(this.free(o)&&o.love===m.id&&this.ambs[o.amb].id==='sweetheart'){this.tell(o,'love_jailed',{a:m.id});this.like(o,m.id,-40)}
  if(days>150)this.inherit(m)}
 release(m){m.st=FREE;m.heat=0;m.named=0;m.at=-1;m.cash=fl(Math.max(0,m.cash)*.5)+300;m.urges=[];this.tell(m,'released',{m:m.cash});this.chapter(m,'jail');const r=.2+.4*m.t[2]+.3*m.t[3]-.25*m.t[1];if(this.ambs[m.amb].id!=='straight'&&m.side==='crook'&&this.roll(m)<r){this.tell(m,'reformed');this.drift(m,'conscience',.25);m.mood='';this.quit(m);m.amb=this.amb.straight.i;m.step=0;m.tally=m.tally.filter(x=>x.k!=='straight')}else{this.drift(m,'nerve',.04);this.drift(m,'conscience',-.05)}m.plan=[];m.stall=0;m.since=this.now;m.until=this.now+1}
 court(m){if(!m.love||!this.free(this.byId[m.love])){m.love='';this.giveUp(m);return 1}const o=this.byId[m.love];if(o.spouse||this.feel(o,m.id)<-15){this.tell(m,'jilted',{a:o.id});m.love='';this.giveUp(m);return 1}
  const c=.35+.35*m.s[3]+.2*m.t[3]+this.feel(o,m.id)*.003-(this.belief(o,'crook',m.id)?.35:0);if(this.roll(m)>c){this.like(o,m.id,-4);return 1}this.like(o,m.id,9);this.like(m,o.id,5);this.count(m,'court',1);if(this.get(m,'court')===2)this.tell(m,'met_love',{a:o.id});
  if(this.owns(m,'ring')&&this.get(m,'court')>=7){if(o.bound)return 1;m.has&=~64;m.spouse=o.id;o.spouse=m.id;this.like(o,m.id,40);this.like(m,o.id,30);this.tell(m,'engaged',{a:o.id});this.tell(o,'married',{a:m.id,p:this.churchIn(o.town)});this.chapter(m,'wed');this.chapter(o,'wed');for(const r of this.minds)if(r!==m&&r.love===o.id&&this.free(r)){r.love='';this.tell(r,'jilted',{a:o.id});this.like(r,m.id,-30);if(this.ambs[r.amb].id==='sweetheart')this.giveUp(r)}}return 0}
 churchIn(t){const c=this.places.find(p=>p.type==='church'&&p.town===t);return c?c.id:'dallas_court'}
 clue(m){if(!m.lost){this.count(m,'clue',1);return 0}const o=this.minds.filter(o=>o!==m&&o.st===FREE&&o.known.some(b=>b.k==='killer'&&b.about===m.lost));if(!o.length||this.roll(m)>.5)return 1;const w=o[fl(this.roll(m)*o.length)],b=w.known.find(b=>b.k==='killer'&&b.about===m.lost);if(this.feel(w,m.id)<-10||w.t[6]+.4*w.t[2]<this.roll(m)*.9)return 1;
  this.know(m,'killer',m.lost,b.who,0,b.sure,w.id);this.count(m,'clue',1);this.tell(m,'clue',{a:w.id});if(this.get(m,'clue')>=4){let k=null;for(const x of m.known)if(x.k==='killer'&&(!k||x.sure>k.sure))k=x;if(k){m.foe=k.who;m.blood=1}}return 0}
 shoot(m,s,p){const o=this.byId[s.who];if(!this.free(o)){this.done(m,'even',s.who);return 0}const q=this.where(o)||this.places[m.haunt];if(this.roll(m)<.45+.4*(m.s[1]-o.s[1])+.1){this.tell(m,o.resident?'beat':'shot_man',{a:o.id,p:q.id});this.kill(o,q,m.id);if(m.killer&&o.id!==m.killer)this.tell(m,'wrong_man',{a:o.id});this.arrest(m,q,400)}else{this.tell(m,'hurt',{p:q.id});m.quiet=this.now+96;m.until+=48;this.drift(m,'nerve',-.1);this.urge(o,'cool','',1,4)}this.done(m,'even',s.who);return 0}
 inform(m,s){const o=this.byId[s.who];if(!o){const r=this.outside(m,'inform',s.who);this.done(m,s.w.t,s.who);if(r)this.tell(m,'sold',{a:s.who});return 0}
  if(m.blood&&m.foe===o.id){const right=!m.killer||m.killer===o.id;this.done(m,'even',o.id);this.tell(m,right?'right_man':'wrong_man',{a:o.id});if(this.free(o)){if(right)this.arrest(o,this.where(o),400);else{this.arrest(o,this.where(o),6);this.like(o,m.id,-70);this.drift(m,'pride',-.15)}}return 0}
  this.done(m,s.w.t,s.who);if(!this.free(o))return 0;this.tell(m,'sold',{a:o.id});m.cash+=s.w.t==='sold'?1000:0;o.named=1;o.heat+=1.6;const known=this.roll(m)<.45;if(known){this.tell(o,'sold_by',{a:m.id});this.like(o,m.id,-60);if(o.t[4]>.4)this.urge(o,'even',m.id,.7+.5*o.t[4],20)}if(this.roll(m)<.45&&o.quiet<this.now)this.arrest(o,this.where(o),14+fl(this.roll(m)*25));return 0}
 // ---- hearing things
 print(kind,who,p,m,dead=''){this.news.push({id:this.nextNews++,at:this.now,kind,who,p,m,dead,out:0});if(this.news.length>40)this.news.shift();this.onNews?.(this.news[this.news.length-1])}
 hear(m,b,from,loose){ // one thing passed on; it does not get better on the way
  let v=b.val,who=b.who;if(b.k==='till')v=fl(v*(1+(this.roll(m)-.5)*.5));if((b.k==='job')&&b.sure<.5&&this.roll(m)<.2)who='';const n=this.know(m,b.k,b.about,who,v,Math.min(b.sure*.7,.55),from,b.at);if(n)this.react(m,n)}
 react(m,b){if(b.k==='job'&&m.plan.length&&!m.go){const s=m.plan.find(s=>s.p>=0&&this.places[s.p].id===b.about&&this.methods[s.d].aim);if(s){m.plan=[];this.tell(m,b.who&&b.who!=='me'?'beaten':'beaten_unknown',{p:b.about,a:b.who});if(b.who)this.like(m,b.who,-10*m.t[4])}}
  if(b.k==='rich'&&(m.side==='crook')&&m.t[1]>.55&&m.t[0]>.55&&this.feel(m,b.about)<15&&!m.crew.includes(b.about)&&b.val>2500&&this.now-b.at<72)this.urge(m,'took',b.about,.75+.35*m.t[1],4);
  if(b.k==='sought'&&this.now-b.at<120){const f=this.feel(m,b.about),o=this.byId[b.about];if(f>40&&m.t[3]>.4&&this.roll(m)<.35)this.urge(m,'warned',b.about,1.1,4);else if(f<5&&o!==m&&!m.crew.includes(b.about)&&(m.side!=='crook'?m.t[2]>.7&&m.t[0]>.4:m.t[2]<.35&&m.t[1]>.7)&&this.roll(m)<.2)this.urge(m,'sold',b.about,1,5)}}
 crowd(m,p){const now=this.now;p.here=p.here.filter(x=>now-x.h<4&&x.i!==m.i);let n=0;for(let j=p.here.length-1;j>=0&&n<2;j--){const o=this.minds[p.here[j].i];if(o.st!==FREE)continue;n++;this.gossip(m,o,p)}p.here.push({i:m.i,h:now});if(p.here.length>8)p.here.shift()}
 gossip(a,b,p){const f=(this.feel(a,b.id)+this.feel(b,a.id))*.5;this.like(a,b.id,f<-30?-1:this.feel(a,b.id)<45?2:0);this.like(b,a.id,f<-30?-1:this.feel(b,a.id)<45?2:0);for(const[x,y]of[[a,b],[b,a]]){if(this.feel(x,y.id)<-25||this.roll(x)>.25+.6*x.t[6]||!x.known.length)continue;let k=null,s=-1;for(const c of x.known){if(c.about===y.id||c.k==='seen')continue;if((c.k==='crook'||c.k==='sought')&&this.feel(x,c.about)>25)continue;if(c.who==='me'||x.crew.includes(c.who))continue;if(c.k==='till'&&x.side==='crook'&&!x.crew.includes(y.id))continue;if(c.k==='killer'&&this.roll(x)<.7)continue;const v=(c.k==='till'?20:60)*c.sure-(this.now-c.at)*.2+this.roll(x)*40;if(v>s){s=v;k=c}}if(k)this.hear(y,k,x.id)}
  this.onTalk?.(a,b,p)}
 evening(m,p){ // somebody with money in their pocket and no patience is seen by all
  if(m.flags&1){m.flags&=~1;const c=fl(m.cash*(.15+.35*m.t[4]*(1.1-m.t[5])));if(c>600){m.cash-=c;m.heat+=.2;this.tell(m,c>6000?'spree':'suit',{p:p.id,m:c});for(const h of p.here){const o=this.minds[h.i];if(o!==m&&o.st===FREE){const b=this.know(o,'rich',m.id,'',m.cash,.8,'');if(b)this.react(o,b)}}}}
  for(const c of m.crew){const o=this.byId[c];if(o&&o.st===FREE&&this.feel(m,c)<70)this.like(m,c,1)}}
 // ---- days
 morning(m){const d=fl(this.now/24);const n=Math.min(5,d-m.day);m.day=d;m.cash-=n*(85+45*m.mouths+(m.t[4]>.6?25:0))-(m.job>=0||m.bound?n*70:0);if(m.bound&&m.cash<200)m.cash+=400;if(this.get(m,'shop')>0||this.owns(m,'store'))m.cash+=n*150;else if(this.owns(m,'stall'))m.cash+=n*(m.job<0?190:70);if(m.cash<-800)m.cash=-800;
  const y=d-n;for(let i=1;i<=n;i++)if((y+i)%365===m.born){m.age++;if(m.age>=46)this.chapter(m,'age')}if(m.cash<100)m.poor+=n;else m.poor=Math.max(0,m.poor-n);if(m.poor>30){m.poor=0;this.chapter(m,'poor')}
  m.urges=m.urges.filter(u=>u.until>this.now);for(let i=0;i<n;i++)m.heat*=.87;if(m.heat<.25){m.heat=0;m.named=0}
  for(const o of m.owes)if(m.cash>o.c+400&&this.now>o.due-120)this.urge(m,'paid',o.who,.9,6);else if(this.now>o.due+72){const l=this.byId[o.who];this.tell(m,'unpaid',{a:o.who});if(l){this.like(l,m.id,-35);if(l.t[4]>.6)this.urge(l,'even',m.id,.5+.3*l.t[4],10)}m.owes=m.owes.filter(x=>x!==o);break}
  // The law looks for whoever it knows by name, and for whoever has been too busy.
  if(!m.bound&&m.heat>.5){const c=.028*m.heat*(m.named?1.7:.6)*(m.quiet>this.now?.2:1)*(1+.15*(this.watch[m.town]||0))*(m.side==='law'?.4:1);if(this.roll(m)<c*n){if(this.owns(m,'gun')&&m.t[0]>.6&&m.heat>1.2&&this.roll(m)<.45){this.kill(m,this.where(m)||this.places[Math.max(0,m.haunt)],'');return}this.arrest(m,this.where(m)||this.places[Math.max(0,m.haunt)],m.named?14+fl(this.roll(m)*30):5+fl(this.roll(m)*10));return}if(m.named&&m.heat>1.6)this.tell(m,'heat')}
  if(m.crew.length&&this.feel(m,m.crew[0])<-20){const o=this.byId[m.crew[0]];if(o)this.part(m,o)}
  // Being broke for long, with a family, wears a conscience down. Having enough lets it grow back.
  if(!m.bound&&m.side==='citizen')this.drift(m,'conscience',m.cash<0?-.012*(1+m.mouths):m.cash>1500?.003:0);if(!this.mayTurn()&&m.side==='citizen'&&m.t[2]<.3)m.t[2]=.3;
  if(m.side==='crook'&&this.ambs[m.amb].id==='straight'&&this.get(m,'straight')>=40)m.side='citizen';if(m.nplan%3===0&&!m.go)m.plan=[];
  // Weeks without getting anywhere: that was that.
  if(!m.bound&&!m.go&&this.now-m.since>24*(26+54*m.t[5])&&this.ambs[m.amb].id!=='content'&&m.step<this.ambs[m.amb].steps.length)this.giveUp(m)}
 world(d){ // once a day, before anybody is up
  // It was the Depression: every ten days it finds somebody.
  if(d%10===4){const c=this.minds.filter(m=>m.resident&&m.st===FREE&&!m.bound&&!m.needed&&!m.log.some(e=>e.id==='trouble'));if(c.length){const m=c[fl(h01(this.seed,7000+d)*c.length)];m.cash=Math.min(m.cash,-600-200*m.mouths);this.drift(m,'conscience',-.12);this.tell(m,'trouble');this.chapter(m,'poor');if(!m.go)m.plan=[]}}
  this.strays=this.minds.filter(m=>m.resident&&m.side==='crook'&&m.st!==DEAD).length;
  for(const p of this.places){if(p.cap){p.cash=Math.min(p.cap,p.cash+p.fill);if(this.now-p.last>1440)p.times=0}}
  for(const t of TOWNS)if(this.watch[t]>0){this.watch[t]=Math.max(0,this.watch[t]-.12)}
  for(const n of this.news)if(!n.out&&this.now-n.at>3){n.out=1;const w=n.who,p=this.pl[n.p],o=this.byId[w];for(const m of this.minds){if(m.st!==FREE)continue;const near=p&&p.town===m.town;if(this.roll(m)>(near?.75:.4))continue;if(p&&(n.kind==='bank'||n.kind==='robbery'||n.kind==='burglary')){const b=this.know(m,'job',n.p,w,n.m,.8,'paper',n.at);if(b)this.react(m,b)}if(w&&w!==m.id&&n.kind!=='letter'&&n.kind!=='arrest'&&n.kind!=='shot'){this.know(m,'crook',w,'',1,.6,'paper');if(o&&o.heat>1){const b=this.know(m,'sought',w,'',1,.6,'paper');if(b)this.react(m,b)}}
    if(w===m.id&&n.kind!=='letter'&&n.kind!=='arrest'&&m.t[4]>.7)this.count(m,'ink',1)}}
  if(d>=this.election){const c=this.minds.filter(m=>m.st===FREE&&this.ambs[m.amb].id==='office'&&this.get(m,'votes')>12&&!m.bound);if(c.length){let w=c[0];for(const m of c)if(this.get(m,'votes')>this.get(w,'votes'))w=m;let second=0;for(const m of c)if(m!==w)second=Math.max(second,this.get(m,'votes'));this.tell(w,'elected',{m:(this.get(w,'votes')-second)*7+3});w.plan=[];for(const m of c)if(m!==w){this.tell(m,'defeated',{a:w.id,m:(this.get(w,'votes')-this.get(m,'votes'))*7+3});this.next(m,m.amb)}this.next(w,w.amb)}this.election+=150}
  // Rooms that fall empty are let again, slowly.
  if(this.now-this.lastNew>=192){const busy=this.minds.filter(m=>(m.side==='crook'||m.side==='fence'||m.side==='law'&&!m.resident)&&(m.st===FREE||m.st===JAIL&&m.jail-this.now<2400)&&!['content','straight'].includes(this.ambs[m.amb].id)).length,fine=this.minds.filter(m=>m.side==='citizen'&&!m.bound&&m.st===FREE&&this.ambs[m.amb].id!=='content').length;
   if(busy<15&&this.minds.filter(m=>m.side==='crook'&&m.st===FREE).length<24){const w=this.minds.find(m=>m.st===WAITING&&m.from<=d)||this.stranger(d,'crook');this.arriveNew(w)}else if(fine<16)this.arriveNew(this.stranger(d,'citizen'))}}
 arriveNew(w){this.lastNew=this.now;w.st=FREE;w.since=this.now;w.until=this.now+9;w.day=fl(this.now/24);this.tell(w,'arrived');this.tell(w,'start',{x:this.ambs[w.amb].id})}
 stranger(d,side){const n=++this.made,h=hash(this.seed,9000+n),f=h&1,t={};Object.keys(T).forEach((k,i)=>t[k]=.2+.6*h01(h,i+3));if(side==='crook'){t.conscience*=.6;t.nerve=.4+.55*t.nerve}else t.conscience=.45+.5*t.conscience;const s={};Object.keys(S).forEach((k,i)=>s[k]=.15+.7*h01(h,i+13));
  const homes=['dallas_hotel','joplin_station','kilgore_field','hoover_camp','boise_hotel','relief_camp'],haunts=['dallas_station','joplin_saloon','kilgore_saloon','dallas_market','boise_store','relief_camp'],j=hash(h,21)%6,A=side==='crook'?['wheels','big_job','county','garage_king','flash','straight']:['shopkeeper','keep_house','west','settle_up','typist','choir'];
  const nm=(f?FIRSTF[hash(h,1)%12]:FIRSTM[hash(h,1)%12])+' '+LAST[hash(h,2)%16];
  return this.add({id:'new_'+n,name:nm,age:20+hash(h,5)%35,gender:f?'f':'m',homeAt:{loc:homes[j],dx:0,dz:0},haunt:haunts[j],side,traits:t,skills:s,cash:500+hash(h,6)%2500,ambition:A[hash(h,7)%6],feel:{},has:[],tally:{},day:d||1,made:1})}
 // ---- time
 due(){let b=null;for(const m of this.minds)if((m.st===FREE||m.st===JAIL||m.st===GONE&&m.back>0)&&(!b||m.until<b.until))b=m;return b}
 turn(m){if(m.st===JAIL){this.release(m);return}if(m.st===GONE){this.comeBack(m);return}if(fl(this.now/24)>m.day)this.morning(m);if(m.st!==FREE)return;
  if(m.lead){const l=this.byId[m.lead];if(this.free(l)&&l.go){m.go=0;m.at=l.at;m.until=l.until+.01;m.arrive=Math.min(l.arrive,l.until);m.px=l.px;m.pz=l.pz;m.lead='';return}m.lead=''}
  if(m.go===1)this.finish(m);else if(m.go===2){m.go=0;const p=this.places[m.at];this.crowd(m,p);this.evening(m,p)}
  if(m.st===FREE&&m.until<=this.now)this.begin(m);if(m.until<=this.now)m.until=this.now+1}
 run(to){for(;;){const m=this.due(),t=m?m.until:1e18,d=(this.day+1)*24+5;if(Math.min(t,d)>to)break;if(d<=t){this.now=Math.max(this.now,d);this.day++;this.world(this.day);continue}this.now=Math.max(this.now,t);this.turn(m)}this.now=to}
 // ---- what players do. who = cast id
 playerDeed(kind,who,placeId,cents,seen,dead=''){const p=this.pl[placeId];if(!p)return;this.fame[who]=clamp((this.fame[who]||0)+(kind==='bank'?.18:kind==='killing'?.12:.05),0,1);if(kind!=='killing'){p.cash=Math.max(0,p.cash-cents);p.last=this.now;p.lastBy=seen?who:'';p.by=who;p.times++;p.guardUntil=this.now+120;if(kind==='bank')this.lastBank=Math.max(this.lastBank,this.now-240)}
  let w=seen?who:'';if(!seen&&kind!=='killing')for(const o of this.minds)if(o.st===FREE&&o.named&&o.town===p.town&&!o.bound&&this.roll(o)<.25){w=o.id;o.heat+=.9;this.tell(o,'credit',{a:who,p:p.id});break}
  this.print(kind,w,placeId,cents,dead);for(const o of this.minds)if(o.st===FREE&&o.at===p.i&&this.now>=o.arrive&&seen){this.know(o,'crook',who,'',2,1,'');this.like(o,who,o.side==='crook'?6:-20-20*o.t[2])}
  for(const o of this.minds)if(o.st===FREE&&o.job===p.i&&kind!=='killing'){this.know(o,'job',p.id,w,0,1,'');if(!o.bound)this.tell(o,'robbed_by',{a:w,p:p.id});if(seen)this.like(o,who,-25)}}
 playerSeen(who,placeId,cents){const p=this.pl[placeId];if(p)for(const m of this.minds)if(m.st===FREE&&m.at===p.i&&this.now>=m.arrive){this.know(m,'seen',who,placeId,0,1,'');if(cents>4000&&this.belief(m,'crook',who)){const b=this.know(m,'rich',who,'',cents,.7,'');if(b)this.react(m,b)}}}
 playerGives(who,id,cents){const m=this.byId[id];if(!this.free(m))return;m.cash+=cents;this.like(m,who,20+Math.min(40,cents/60));this.tell(m,'kindness',{a:who,m:cents});if(m.side==='crook'&&(m.t[2]>.38||m.crook0===0)&&cents>=1500&&this.roll(m)<.25+.5*m.t[2]){this.drift(m,'conscience',.2);this.quit(m);m.amb=this.amb.straight.i;m.step=0;m.plan=[];m.tally=m.tally.filter(x=>x.k!=='straight');m.has&=~1;this.tell(m,'turned')}else this.drift(m,'conscience',.05);m.plan=[]}
 playerTips(who,id,placeId){const m=this.byId[id],p=this.pl[placeId];if(!this.free(m)||!p||!p.cap)return;this.know(m,'till',placeId,'',p.cash,.75,who);this.like(m,who,10);this.tell(m,'player_tip',{a:who,p:placeId});if(!m.go)m.plan=[]}
 // Word of them has reached this town: from now on some there would know the name, and whose work it was.
 playerKnown(who,town){for(const p of this.places)if(p.by===who&&p.town===town&&!p.lastBy)p.lastBy=who;for(const m of this.minds)if(m.st===FREE&&m.town===town&&!this.belief(m,'crook',who)&&this.roll(m)<.5)this.know(m,'crook',who,'',1,.6,'paper')}
 playerHarms(who,id,cents,weight,known){const m=this.byId[id];if(!this.free(m))return;const c=Math.min(Math.max(0,m.cash),cents);m.cash-=c;this.drift(m,'nerve',-.04*weight);if(cents>0)this.tell(m,'robbed_self',{a:known?who:'',m:c});else this.tell(m,'beaten_up',{a:known?who:''});if(!known)return;this.like(m,who,-60*weight);this.know(m,'crook',who,'',2,1,'');if(m.t[0]>.5&&m.t[4]>.45)this.urge(m,'even',who,.7+.5*m.t[4],10)}
 playerKills(who,id,known){const m=this.byId[id];if(m&&(m.st===FREE||m.st===JAIL))this.kill(m,this.where(m),known?who:'',true)}
 playerSells(who,id){const m=this.byId[id];if(!this.free(m)||m.bound)return;m.named=1;m.heat+=1.6;if(this.roll(m)<.35){this.tell(m,'sold_by',{a:who});this.like(m,who,-60);if(m.t[4]>.4)this.urge(m,'even',who,.7+.5*m.t[4],20)}if(this.roll(m)<.45&&m.quiet<this.now)this.arrest(m,this.where(m),14+fl(this.roll(m)*25))}
 // The job was done together, and the game has counted the money: a share for them.
 playerJob(who,id,placeId,cents){const m=this.byId[id],p=this.pl[placeId];if(!this.free(m)||!p)return;m.cash+=cents;m.heat+=.8;m.ally='';this.tell(m,'bank_player',{p:placeId,a:who,m:cents});this.like(m,who,20);const w=this.ambs[m.amb].steps[m.step].want;if(w.t==='tally'&&(w.k==='banks'&&p.type==='bank'||w.k==='stickups'))this.count(m,w.k,1);this.know(m,'job',placeId,'me',0,1,'');m.plan=[]}
 // Somebody out of the crowd whom a player has dealt with: from now on they are a person.
 meetStranger(id,name,g,age,placeId){if(this.byId[id])return this.byId[id];const p=this.pl[placeId],h=hash(this.seed,name32(id)),old=this.minds.filter(m=>m.made===2&&m.st===FREE);if(old.length>=40){let w=old[0];const v=m=>m.feel.reduce((a,f)=>Math.max(a,Math.abs(f.v)),0);for(const m of old)if(v(m)<v(w))w=m;w.st=GONE;w.plan=[]}
  const t={},s={},A=['shopkeeper','keep_house','west','settle_up','typist','send_home','racer','feed_street'];Object.keys(T).forEach((k,i)=>t[k]=.25+.5*h01(h,i+3));t.conscience=.4+.5*t.conscience;Object.keys(S).forEach((k,i)=>s[k]=.15+.5*h01(h,i+13));
  const m=this.add({id,name,age,gender:g,homeAt:{loc:placeId,dx:0,dz:0},haunt:placeId,side:'citizen',traits:t,skills:s,cash:200+hash(h,6)%2000,ambition:A[hash(h,7)%8],feel:{},has:[],tally:{},made:2});m.at=p.i;m.until=this.now+2;return m}
 // ---- reading
 text(m,e){const t=this.tales[e.id]?.text||e.id,nm=id=>!id?'Somebody':id[0]==='~'?id.slice(1):this.byId[id]?.name||id.split('_').map(w=>w[0].toUpperCase()+w.slice(1)).join(' '),he=m.g==='f'?['she','her','her']:['he','his','him'],a=this.byId[e.a],money=c=>{if(c<2000&&c%100)return'$'+(c/100).toFixed(2);const w=Math.round(c/100);return'$'+(w>=1000?`${Math.floor(w/1000)},${String(w%1000).padStart(3,'0')}`:w)},A=this.amb[e.x]||this.ambs[m.amb];
  const love=nm(m.love||m.spouse||'').replace('Somebody','someone'),fill=s=>s.replace(/\{(\w+)\}/g,(_,k)=>({n:m.name,a:nm(e.a),p:this.pl[e.p]?.said||'home',m:money(e.m),m2:e.m,he:he[0],his:he[1],him:he[2],He:he[0][0].toUpperCase()+he[0].slice(1),His:he[1][0].toUpperCase()+he[1].slice(1),him2:a?(a.g==='f'?'her':'him'):'them',he2:a?(a.g==='f'?'she':'he'):'they'}[k]??_));
  const v=t.split(' / ');let s=v[hash(m.seed,fl(e.h))%v.length].replace('{b}',e.id==='killed'?fill(A.lose[0]?`{He} never got what {he} was after`:''):+e.x>0?money(+e.x):'nothing');if(e.id==='won')s=s.replace('{w}',A.win);if(e.id==='gave_up')s=s.replace('{w}',A.lose);if(e.id==='start'||e.id.startsWith('next'))s=s.replace('{w}','"'+A.tell+'"');if(e.id==='won'||e.id==='gave_up'||e.id==='start'||e.id.startsWith('next'))s=s.replaceAll('{a}',m.lost||love);s=fill(s);return(s[0].toUpperCase()+s.slice(1)).replace(/([^.!?"])$/,'$1.')}
}
