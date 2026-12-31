// Newspaper stories, radio news, rumors, songs, posters, police files, letters: nobody has written these whole. The game puts them together from pieces.
// This puts them together in the same way for made-up courses of the game, looks for what is no English sentence, and prints them for reading.
//   node tools/pressroom.mjs                      check 120 courses; exit code 1 when something is wrong
//   node tools/pressroom.mjs --read=40 [--from=0] [--kind=paper]   print that many texts, spread over all courses
// The rules are those of BCLifeTypes.cpp (Speak, PutWord, PlaceText), BCLifePress.cpp, BCLegendStateComponent.cpp, BCLegend.cpp, BCWord.cpp. Change one there and here. The two tables of forms are read out of BCLifePress.cpp.
import fs from 'fs';import path from 'path';
const ROOT=path.join(import.meta.dirname,'..'),DATA=path.join(ROOT,'unreal/BonnieClyde/Content/Data'),arg=(k,d)=>process.argv.find(a=>a.startsWith(`--${k}=`))?.split('=')[1]??d;
const load=n=>Object.values(JSON.parse(fs.readFileSync(path.join(DATA,n+'.json'),'utf8')));
const LEGEND=load('legend'),NEWS=load('news'),PLACES=Object.fromEntries(load('locations').map(l=>[l.id,l])),CAST=Object.fromEntries(load('cast').map(c=>[c.id,c.name])),PEOPLE=load('residents'),ITEMS=load('items');
const RULES=LEGEND.find(r=>r.kind==='rules'),SAID=Object.fromEntries(LEGEND.filter(r=>r.kind==='said').map(r=>[r.id.slice(5),r.text])),DEAD=LEGEND.filter(r=>r.kind==='dead').map(r=>r.name),NODES=Object.fromEntries(LEGEND.filter(r=>r.kind==='node').map(n=>[n.id.slice(5),n]));
// ---- BCLife
const hash=(a,b=0x9E3779B9)=>{let h=(Math.imul(a,0x85EBCA6B)^(b+0x9E3779B9+(a<<6)+(a>>>2)))>>>0;h^=h>>>15;h=Math.imul(h,0x2C1B3C6D);h^=h>>>12;h=Math.imul(h,0x297A2D39);h^=h>>>15;return h>>>0},hash01=(a,b)=>(hash(a,b)&0xFFFFFF)/16777216;
const WOMEN=['bonnie','blanche','ma_barker','st_clair'],HE=0,SHE=1,SEVERAL=2,SOMEBODY=3;
const voiceOf=n=>n.length!==1?(n.length?SEVERAL:SOMEBODY):WOMEN.includes(n[0])?SHE:HE,voiceOfName=n=>PEOPLE.find(p=>p.name===n)?.gender==='f'?SHE:HE;
const speak=(t,doers,victim=HE)=>{const go=(re,v)=>t=t.replace(re,(_,s)=>{const w=s.split('|');return w[w.length===2?+(v===SEVERAL):v===HE?0:v===SHE?1:2]??''});go(/\[([^\]]*)\]/g,doers);go(/<([^>]*)>/g,victim);return t};
const put=(t,token,word,head=false)=>{if(head)word=word.replace(/^the /,'').toUpperCase();let at=0;while((at=t.indexOf(token,at))>=0){let one=word,before=t.slice(0,at);const last=before.trimEnd().slice(-1);
 if(one&&(!last||before.endsWith('\n')||before.endsWith(' "')||before.endsWith(' ')&&'.!?'.includes(last)))one=one[0].toUpperCase()+one.slice(1);if(one&&before.endsWith(' a ')&&/^[aeiou]/i.test(one))before=before.slice(0,-1)+'n ';t=before+one+t.slice(at+token.length);at=before.length+one.length}return t};
const fill=(t,words,head)=>Object.entries(words).reduce((s,[k,w])=>put(s,`{${k}}`,w,head),t),high=t=>t&&t[0].toUpperCase()+t.slice(1);
const placeName=id=>PLACES[id]?.name??'',placeText=id=>!PLACES[id]?'':SAID[id]??(PLACES[id].radius>0?PLACES[id].name:'the '+PLACES[id].name);
const money=c=>`$${Math.floor(c/100).toLocaleString('en-US')}`+(c%100?'.'+String(c%100).padStart(2,'0'):'');
const date=day=>new Date(Date.UTC(1932,2,1)+day*864e5),dayOf=(iso,none)=>iso?Math.round((Date.parse(iso.length===7?iso+'-01':iso)-Date.UTC(1932,2,1))/864e5):none,WEEK='Sunday Monday Tuesday Wednesday Thursday Friday Saturday'.split(' ');
const timeText=h=>{const d=date(Math.floor(h/24)),m=Math.floor((h%1+1)%1*60),x=Math.floor((h%24+24)%24);return`${x%12||12}:${String(m).padStart(2,'0')} ${x<12?'a.m.':'p.m.'}, ${d.getUTCMonth()+1}/${d.getUTCDate()}`};
// ---- the book of the legend
const BOOK={};const add=(k,t)=>(BOOK[k]??=[]).push(t);
for(const r of LEGEND)switch(r.kind){case'rumour':add(`rumour/${r.group}/${r.stage}/${r.twist}`,r.text);break;case'how':add(`how/${r.how}/${r.told}`,r.text);break;case'who':add('who/'+r.group,r.text);break;
 case'verse':add(r.part==='deed'?`verse/${r.group}/${r.twist}`:`verse/${r.part}/${r.mood}`,r.lines.join('\n'));break;case'headline':add(`headline/${r.group}/${r.twist}`,r.headline+'\n'+r.body);break;case'away':add('away/'+r.what,r.headline+'\n'+r.body);break;case'letter':add('letter/'+r.what,[r.label,r.headline,r.body].join('\n'));break;
 default:{const k=r.mood??r.topic??r.clue??r.channel??r.what??r.part;if(k&&r.text)add(`${r.kind}/${k}`,r.text)}}
const pick=(key,seed)=>{const l=BOOK[key];if(!l){fault('pieces','no text for '+key);return''}return l[hash(seed,41)%l.length]};
const NUMBERS='one two three four five six seven eight nine ten eleven'.split(' ').concat('a dozen'),TWIST=['plain','kind','cruel'];
const gangText=(n,rivals)=>!n.length?(rivals?'the Satterlees':'somebody'):n.length===1?CAST[n[0]]:n.length===2?`${CAST[n[0]]} and ${CAST[n[1]]}`:['clyde','buck','bonnie','blanche'].some(b=>n.includes(b))?'the Barrow gang':n[0]==='st_clair'?'the St. Clair gang':`the ${CAST[n[0]].split(' ').at(-1)} gang`;
const tell=(t,T,head)=>{const other=!T.names.length&&!T.rivals&&T.suspect,v=t.includes('{n} of them')?SEVERAL:other?voiceOfName(T.suspect):!T.names.length?(T.rivals?SEVERAL:SOMEBODY):T.names.length>2?SOMEBODY:voiceOf(T.names);
 return high(fill(speak(t,v,voiceOfName(T.victim)),{o:other?T.suspect:gangText(T.names,T.rivals),one:T.names.length?CAST[T.names[0]]:other?T.suspect:'one of them',place:placeText(T.place)||'a place out on the road',town:placeName(T.town)||'the next county',amount:T.amount>0?money(T.amount):T.group==='gift'?'some money':'everything',n:NUMBERS[Math.min(12,Math.max(1,T.count))-1],victim:T.victim||'a man'},head))};
// ---- BCLifePress: the tables of the source
const CPP=fs.readFileSync(path.join(ROOT,'unreal/BonnieClyde/Source/BCLife/Private/BCLifePress.cpp'),'utf8'),snake=s=>s.replace(/(?<!^)([A-Z])/g,'_$1').toLowerCase();
const table=(name,n)=>[...CPP.slice(CPP.indexOf(name+'[] = {')).split('\n\t};')[0].matchAll(/\{ EBCDeed::(\w+), (\d), (.*) \}/g)].map(m=>({deed:snake(m[1]),known:+m[2],texts:[...m[3].matchAll(/TEXT\("((?:[^"\\]|\\.)*)"\)/g)].map(x=>x[1].replace(/\\"/g,'"'))})).filter(f=>f.texts.length===n||fault('forms','unreadable form '+f.deed));
const pressWho=F=>F.names.length?F.names.map(n=>CAST[n]).reduce((s,n,i,a)=>s+(!i?'':i===a.length-1?' and ':', ')+n,''):F.doers===1?'a stranger':F.doers===2?'two strangers':'a gang of strangers',pressVoice=F=>F.names.length?voiceOf(F.names):F.doers>1?SEVERAL:SOMEBODY;
const COUNTS=['murder','officer_killed','run_over'];
function fromBook(F,event,paper,here){const L=PLACES[F.place],known=F.names.length>0,victim=F.victim;
 const fits=NEWS.filter(s=>{if(s.kind!=='story'||s.event!==event||s.paper!==paper)return false;const w=s.when??{},both=s.headline+s.body;return!(w.known!==undefined&&w.known!==known||both.includes('{o}')&&!known||F.doers<(w.min??0)||w.town&&w.town!==F.town||w.place_type&&L?.type!==w.place_type||w.weather&&!F.dust||F.day<dayOf(w.from,-1e9)||F.day>=dayOf(w.before,1e9)||w.after||both.includes('{place}')&&(!L||L.radius>0)||both.includes('{amount}')&&(F.amount<=0||COUNTS.includes(F.deed))||both.includes('{victim}')&&!victim||!here&&s.body.includes(' here'))});
 if(!fits.length)return null;let p=hash01(F.id,hash(paper.length*7919+paper.charCodeAt(0)))*fits.reduce((a,s)=>a+s.weight,0);const S=fits.find(s=>(p-=s.weight)<=0)??fits.at(-1);
 return['headline','body'].map((k,i)=>fill(speak(S[k],pressVoice(F),voiceOfName(victim)),{o:pressWho(F),place:placeText(F.place),town:placeName(F.town||'dallas'),amount:money(F.amount),victim:victim||'',robbers:F.doers>1?'robbers':'a robber',n:NUMBERS[Math.min(6,F.doers)-1],day:WEEK[date(F.day).getUTCDay()]},!i)).join('\n')}
const formWords=F=>{const P=placeText(F.place),h=F.hour;return{who:pressWho(F),where:P?'at '+P:'on the open road',place:P||'a roadside store',victim:F.victim||'a man',day:`on ${WEEK[date(F.day).getUTCDay()]} ${h<5?'before dawn':h<12?'morning':h<18?'afternoon':'night'}`}};
const forms=(F,list)=>list.filter(f=>f.deed===F.deed&&(!f.known||(f.known===1)===F.names.length>0));
// ---- made-up courses
let seed=1;const rnd=()=>{seed=seed+0x6d2b79f5|0;let t=Math.imul(seed^seed>>>15,1|seed);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296},one=a=>a[Math.floor(rnd()*a.length)];
const TOWN=Object.values(PLACES).filter(p=>p.radius>0),townAt=p=>TOWN.map(t=>[Math.hypot(t.x-p.x,t.z-p.z),t.id]).sort((a,b)=>a[0]-b[0])[0][1];
const of=(...t)=>Object.values(PLACES).filter(p=>t.includes(p.type)).map(p=>p.id),SHOPS=of('store','cafe','garage','clothing','gunsmith','jewelry','doctor','hotel','speakeasy'),BANKS=of('bank'),ANY=[...SHOPS,...of('house','roadside','bridge','camp','market','docks','train_station','town'),null];
const DAY={1930:[-790,-60],1932:[0,300],1934:[671,811]},CARS=['ford_v8_b400','ford_model_a','buick_roadster','plymouth'],COATS=[...new Set(ITEMS.map(i=>i.effect?.outfit).filter(Boolean))];
const carText=m=>!m?'car':/v8/.test(m)?'Ford V-8':m.split('_').map(high).join(' '),coatText=o=>{if(!o)return'a plain coat';const n=ITEMS.find(i=>i.effect?.outfit===o)?.name;return n?.length>1?(n.startsWith('National')?n:n[0].toLowerCase()+n.slice(1)):o.replace(/_/g,' ')};
const KINDS=[['one robbery',1],['ten robberies',10],['a killing',2,'murder'],['an officer killed',2,'officer_killed'],['somebody else is blamed',2,,true],['everything',14]],CREWS=[['clyde'],['bonnie'],['clyde','bonnie'],['bonnie','clyde'],['buck','blanche','clyde'],['st_clair'],['dillinger','nelson'],['ma_barker','kelly','floyd']];
const DEEDS=['robbery','bank_robbery','mugging','assault','murder','officer_killed','arson','explosion','run_over','hostage_taken','hostage_freed','kindness','threat','escape','arrest','betrayal','car_theft','vault_blown','mortgages_burned','place_shut'];
const pages=[],faults=[];function fault(where,what,text=''){faults.push(`${where}: ${what}${text?`\n      ${text.replace(/\n/g,' / ')}`:''}`)}
const print=(kind,course,text)=>{if(text)pages.push({kind,course,text})};
const STORY=table('StoryForms',2),RADIO=table('RadioForms',1);
function course(n){seed=n*7919+17;const [what,many,must,wrong]=KINDS[n%KINDS.length],crew=CREWS[Math.floor(n/3)%CREWS.length],year=[1930,1932,1934][n%3===0?n/3%3:Math.floor(n/5)%3],label=`${n} ${year}, ${crew.map(c=>CAST[c].split(' ')[0]).join('+')}, ${what}`,mood=one(['hero','butcher','famous','ghost']);
 const start=DAY[year][0]+Math.floor(rnd()*(DAY[year][1]-DAY[year][0]-many*4)),sung=[],used=[],town=one(TOWN).id;
 for(let i=0;i<many;i++){const deed=i===0&&must?must:what==='ten robberies'?one(['robbery','robbery','bank_robbery']):what==='one robbery'?one(['robbery','bank_robbery']):one(DEEDS);
  const base=['vault_blown','mortgages_burned'].includes(deed)?'bank_robbery':deed==='car_theft'?'robbery':deed==='place_shut'?'arson':deed,place=base==='bank_robbery'?one(BANKS):base==='robbery'||base==='arson'?one(SHOPS):one(ANY),at=PLACES[place],hour=Math.floor(rnd()*24),known=!wrong&&rnd()<.65;
  const person=one(PEOPLE).name,killed=['murder','officer_killed'].includes(base),needs=['run_over','hostage_taken','hostage_freed','kindness','mugging','threat','assault'].includes(base);
  const F={id:n*50+i+1,deed:base,place,town:at?(at.radius>0?place:townAt(at)):one([town,'']),day:start+i*4,hour,doers:crew.length,names:known?crew:[],victim:killed?(rnd()<.7?one(DEAD):person):needs?person:'',amount:killed?1:['robbery','bank_robbery','mugging','kindness'].includes(base)?Math.max(100,Math.round(rnd()**2*(base==='bank_robbery'?9e5:9e3))*(rnd()<.5?100:1)%2000000):0,dust:rnd()<.2};
  // each paper of the country, as if the news had reached it
  for(const p of NEWS.filter(x=>x.kind==='paper')){const s=(base!==deed&&fromBook(F,deed,p.id,p.town===F.town))||fromBook(F,F.deed,p.id,p.town===F.town);print('paper',label,s&&p.name+': '+s)}
  const f=forms(F,STORY),w=formWords(F),vv=voiceOfName(F.victim);if(!f.length&&(F.names.length||!['arrest','betrayal'].includes(F.deed)))fault('forms','no form for '+F.deed+(known?' known':' unknown'));
  if(f.length&&!(F.deed==='murder'&&!F.victim)){const c=f[hash(F.id,77)%f.length];print('paper',label,c.texts.map((t,j)=>fill(speak(t,pressVoice(F),vv),{...w,amount:F.amount>0&&!killed?money(F.amount):!j?'cash':'an unknown amount'},!j)).join('\n'))}
  const r=forms(F,RADIO)[0];if(r)print('radio',label,fill(speak(r.texts[0],pressVoice(F),vv),{...w,amount:F.amount>0?money(F.amount):'an unknown amount'}));
  // the tale
  const rule=RULES.deeds[F.deed];if(rule){const T={id:F.id,group:rule.group,place,town:F.town,names:known?crew:[],suspect:wrong&&rnd()<.6?one(PEOPLE).name:'',victim:killed?F.victim:'',how:rule.group==='bank'?one(['door','con','dark','wages','notes']):rule.group==='store'?one(['door','dark','']):'' ,twist:0};
   for(const stage of [0,1,2,3]){T.twist=stage<2?0:Math.floor(rnd()*3);if(T.group==='killing'&&T.twist===1)T.twist=2;T.amount=['bank','store','gift'].includes(T.group)?Math.round(F.amount*RULES.amount[stage]/(stage>1?1e4:1))*(stage>1?1e4:1)||F.amount:0;T.count=Math.min(12,crew.length+RULES.more[stage]);
    const dice=hash(n*31+i*7+stage,5);let t=pick(`rumour/${T.group}/${stage}/${stage<2?'plain':TWIST[T.twist]}`,dice);if(T.how&&hash01(dice,11)<.55)t+=' '+pick(`how/${T.how}/${stage<2||rnd()<.7}`,dice);if(T.names.length>1&&hash01(dice,12)<.6)t+=' '+pick('who/'+T.group,dice);print('rumor',label,tell(t,T));
    if(stage>1){const[h,b]=pick(`headline/${T.group}/${TWIST[T.twist]}`,F.id).split('\n');if(T.names.length||!/\{o\}/.test(h+b))print('paper',label,tell(h,T,true)+'\n'+tell(b,T))}}
   T.count=Math.min(12,crew.length+RULES.more[4]);if(!sung.some(x=>x.group===T.group)&&!T.suspect)sung.push({...T})}
  // posters and the police file
  const look={plate:rnd()<.4?'TX 12-345':'',car:rnd()<.7?one(CARS):'',colour:one(['black','gray','tan','blue']),coat:rnd()<.5?one(COATS):'',mask:rnd()<.4},who=one([person,'the desk sergeant','a deputy','a caller','the clerk','']),time=timeText(F.day*24+hour),P=placeText(place);
  const bw={place:P||'a county road',time,car:look.colour+' '+carText(look.car),plate:look.plate,coat:coatText(look.coat),who:who||'a citizen'},lines=['where',...(look.plate?['plate']:look.car?['car']:[]),...(look.coat?['coat']:[]),look.mask?'mask':known?'face':'noface'].map(b=>high(fill(pick('bill/'+b,F.id),bw)));
  if(known&&RULES.deeds[F.deed]&&F.deed!=='kindness')lines.push(speak(pick('bill/'+mood,F.id),voiceOf(crew)));if(rnd()<.5)print('poster',label,(known?crew.map(c=>CAST[c].toUpperCase()).join(' and '):'NAME NOT KNOWN')+'\n'+lines.join('\n'));
  const node=one(Object.values(NODES).filter(x=>x.use==='office')),suspect=wrong?one([one(DEAD),one(PEOPLE).name]):'',form=suspect?(DEAD.includes(suspect)?'wrong':'suspect'):one(['report','bulletin','sighting','tip','question','missing','photograph','prints','statement','exposed']);let note=pick('desk/'+form,F.id);
  if(form==='report')note+=` "${pick('look/'+(look.plate?'plate':look.car?'car':known?'face':look.mask?'mask':look.coat?'coat':'nothing'),F.id)}"`;const nn=['photograph','prints','statement'].includes(form)&&!known?[crew[0]]:known?crew:[];
  print('file',label,high(fill(speak(note,suspect?voiceOfName(suspect):nn.length>2||!nn.length?SOMEBODY:voiceOf(nn)),{o:suspect||(nn.length?gangText(nn):form==='bulletin'?'name not known':'somebody'),who:who||'a citizen',place:P||'the road',town:P,time,from:node.name,car:look.car?carText(look.car):'No car seen',plate:look.plate||'not read',coat:coatText(look.coat)})));
  const channel=one(Object.keys(BOOK).filter(k=>k.startsWith('why/'))),to=one(Object.values(NODES).filter(x=>x.name));print('how they knew',label,`${P?placeName(place):'On the road'}, ${time}. `+fill(pick(channel,F.id),{who:who||'Somebody',from:node.name,to:(to===node?NODES.radio:to).name,time}));used.push(F)}
 if(sung.length){const S=sung.slice(-3);print('song',label,[tell(pick('verse/open/'+mood,S[0].id),S.at(-1)),...S.map(T=>tell(pick(`verse/${T.group}/${TWIST[T.twist]}`,S[0].id),T)),tell(pick('verse/close/'+mood,S[0].id),S.at(-1))].join('\n\n'))}
 // Hamer writes from the day he is hired
 if(year===1934)for(const k of Object.keys(BOOK).filter(k=>k.startsWith('note/')&&rnd()<.4))print('Hamer',label,fill(speak(pick(k,n),voiceOf(crew)),{town:placeName(town),place:placeText(one(of('camp','house','safehouse'))),car:carText(one(CARS)),part:one(['in the morning','in the afternoon','in the evening','at night'])}));
 const me=crew[0],L=one(['verse','deny','claim','widow','farewell']),v=one([...DEAD,one(PEOPLE).name]),[,h,b]=pick('letter/'+L,n).split('\n'),lw={o:CAST[me],place:placeText(one([...BANKS,...SHOPS])),town:placeName(town),victim:v};print('letter',label,[h,b].map((t,i)=>fill(speak(t,voiceOf([me]),voiceOfName(v)),lw,!i)).join('\n'));
 print('greeting',label,high(put(pick('greet/'+mood,n),'{o}',CAST[me])));if(mood!=='ghost')print('poster',label,fill(speak(pick('poster/'+mood,n),voiceOf([me])),{o:CAST[me].toUpperCase(),bounty:money(250000)}));
 const p=one(PEOPLE),[ah,ab]=pick('away/'+one(['jail','crook','left','visit','released','back']),n).split('\n'),pv=p.gender==='f'?SHE:HE;print('paper',label,put(speak(ah,pv),'{who}',p.name.toUpperCase())+'\n'+fill(speak(ab,pv),{who:p.name,place:placeText(p.work||p.home||'')||'this town'}))}
const COURSES=+arg('courses',120);for(let n=0;n<COURSES;n++)course(n);
// ---- what a machine can see
const HAS=/\b(?:Clyde Barrow|Bonnie Parker|Pretty Boy Floyd|Ma Barker) (?:are|were|have|take|get) /;
for(const {kind,course:c,text} of pages){const bad=(m)=>fault(`${kind}, ${c}`,m,text),body=kind==='paper'&&text.includes('\n')?text.slice(text.indexOf('\n')+1):text,head=body===text?'':text.split('\n')[0].replace(/^.*?: (?=[A-Z"$0-9])/,'');
 if(/[{}[\]<>|]|undefined|NaN|_/.test(text))bad('something was not filled in');if(/ {2}|\.\.| [,.;?](?!\d)|\(\)/.test(text))bad('an empty place');if(kind!=='song'&&/\b(\w+) \1\b/i.test(text.replace(/\bthat that\b/,'')))bad('the same word twice');
 if(/\bthe (the|The|a|an|Dallas Union|Marco|Rosa|Brown|Slim|Pearl|Emma|John)\b/i.test(text))bad('two articles');if(/\b(a [aeio]\w|an [bcdfgjklmnpqrstvwxz])/.test(body)&&!/\ba (one|once)\b/.test(body))bad('a or an');
 if(kind!=='song'&&kind!=='poster'&&/(?<!\b(?:Mr|Mrs|Dr|St|No|Co|a\.m|p\.m|[A-Z]))[.?!]"? [a-z]/.test(body))bad('a sentence begins small');if(HAS.test(body.replace(/[A-Z]\w+(?: \w+)* and (?=[A-Z])/g,'X and ').replace(/X and [A-Z]\w+(?: [A-Z]\w+)*/g,'they')))bad('one person, verb for several');
 if(/\bone (robbers|police cars|men|sticks|of them robbed)\b/i.test(text))bad('one, and then several');if(/\bonly (everything|\$\d+,)/.test(text))bad('only so much');if(/\b(near|at|in|robbed|from) (Miners State|Home Bank|Cimarron State|Joplin Depot|Hotel)\b/.test(body))bad('a place without its article');
 if(kind!=='poster'&&!/[.?!"):]$/.test(text.trimEnd())&&kind!=='song')bad('no end');if(head&&head!==head.toUpperCase())bad('a headline in small letters');if(/ THE THE /.test(head))bad('two articles');if(/19(3[5-9]|[4-9]\d)/.test(text))bad('after the end of the story');
 // four words in a row, three times on one page
 const w=body.toLowerCase().match(/[a-z']+/g)??[],four={};if(kind!=='song')for(let i=0;i+4<=w.length;i++){const k=w.slice(i,i+4).join(' ');four[k]=(four[k]||0)+1;if(four[k]===3)bad('three times: '+k)}
 if(kind==='paper'){const s=body.split(/(?<=[.?!]) /);for(let i=1;i<s.length;i++)if(s[i]===s[i-1])bad('the same sentence twice')}}
const count={};for(const p of pages)count[p.kind]=(count[p.kind]||0)+1;
const read=+arg('read',0),kind=arg('kind',''),seen=new Set(),list=pages.filter(p=>(!kind||p.kind===kind)&&!seen.has(p.text)&&seen.add(p.text));if(read){const step=Math.max(1,list.length/read),from=+arg('from',0);for(let i=0;i<read;i++){const p=list[Math.floor(i*step)+from];if(p)console.log(`-- ${p.kind} (${p.course})\n${p.text}\n`)}}
const once=[...new Set(faults)];for(const f of once.slice(0,40))console.log('ERR '+f);console.log(`pressroom: ${COURSES} courses, ${pages.length} texts (${Object.entries(count).map(([k,v])=>`${v} ${k}`).join(', ')}), ${once.length} faults`);process.exit(once.length?1:0);
