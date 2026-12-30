// Turns the text blocks in this folder into plain records. Every field is explained in docs/unreal/content-items.md. A bad line never throws: it goes to `problems`.
//
// BLOCK, separated by blank lines
//  id | use | keeper (resident id or -) | open-close (or 'always') | closed days (or -) | price factor
//  $ what the keeper says when nobody better is talking                        (repeat for more)
//  + item*count item*count=price ...            stock after a delivery. '=price' beats price x factor. 'item*count@1933-04-07' only from that day
//  < kind,tag,... rate cash [hot]               buys these from the player at `sell` x rate until `cash` dollars a day are gone. 'hot' also takes traceable goods
//  * service=price ...                          things done for you (records service:<id>)
//  ! key=value ...                              robbery. Amounts in dollars are totals for the place, shared out evenly over its marks of that kind
//  ? id | low-high | when | how | secret or - | text      money or goods that are somewhere only a friend, or a search, would tell you
//  ~ note for whoever builds or scripts the place
export const problems=[];
const num=s=>{const n=Number(s);if(!Number.isFinite(n))throw Error('number '+s);return n};
const range=s=>{const m=/^(\d*\.?\d+)-(\d*\.?\d+)$/.exec(s);return m?[num(m[1]),num(m[2])]:null};
const val=s=>{const r=range(s);if(r)return r;if(s===undefined||s==='true')return true;const n=Number(s);return Number.isFinite(n)?n:s.includes(',')?s.split(','):s};
export const kv=t=>{const o={};for(const p of t.trim().split(/\s+/).filter(Boolean)){const i=p.indexOf('=');i<0?o[p]=true:o[p.slice(0,i)]=val(p.slice(i+1))}return o};
const LIST=new Set(['arms','tips']);
const robbery=t=>{const o=kv(t);for(const k of LIST)if(typeof o[k]==='string')o[k]=[o[k]];if(typeof o.payday==='string'){const d=DAYS.indexOf(o.payday);if(d<0)throw Error('payday');o.payday=d}return o};
const stock=t=>t.trim().split(/\s+/).map(p=>{const m=/^([a-z0-9_]+)\*(\d+)(?:=([\d.]+))?(?:@(\d{4}-\d\d-\d\d))?$/.exec(p);if(!m)throw Error('stock '+p);return{item:m[1],count:num(m[2]),...(m[3]?{price:num(m[3])}:{}),...(m[4]?{from:m[4]}:{})}});
const services=t=>t.trim().split(/\s+/).map(p=>{const[id,x]=p.split('=');return{id,...(x!==undefined?{price:num(x)}:{})}});
// 'fri 20-24' | 'mon' | 'storm' | 'thu,fri' ...
const DAYS=['sun','mon','tue','wed','thu','fri','sat'];
const when=t=>{const o={};for(const w of t.split(/\s+/).filter(x=>x&&x!=='any')){const r=range(w);if(r)o.hours=r;else if(w.split(',').every(d=>DAYS.includes(d)))o.days=w.split(',').map(d=>DAYS.indexOf(d));else o[w]=true}return o};
export function shops(text,record='place'){const out=[];
 for(const block of text.split(/\n\s*\n/)){const L=block.split('\n').map(l=>l.trim()).filter(l=>l&&!l.startsWith('//'));if(!L.length)continue;
  try{const[id,use,keeper,hours,closed,factor,credit]=L[0].split('|').map(x=>x.trim());if(factor===undefined)throw Error('header');
   const r={id:record==='use'?'use:'+id:id,record,use:record==='use'?id:use,keeper:keeper==='-'?null:keeper,hours:hours==='always'?[0,24]:range(hours),closed:closed==='-'?[]:closed.split(',').map(d=>DAYS.indexOf(d)),factor:num(factor),...(credit?{credit:num(credit)}:{}),greet:[],stock:[],buys:[],services:[],robbery:null,hidden:[],notes:[]};
   if(!r.hours||r.closed.includes(-1))throw Error('hours or days');
   for(const l of L.slice(1)){const c=l[0],t=l.slice(1).trim();
    if(c==='$')r.greet.push(t);else if(c==='+')r.stock.push(...stock(t));else if(c==='*')r.services.push(...services(t));else if(c==='~')r.notes.push(t);
    else if(c==='<'){const[k,rate,cash,...f]=t.split(/\s+/);r.buys.push({what:k.split(','),rate:num(rate),cash:num(cash),hot:f.includes('hot')})}
    else if(c==='!')r.robbery={...(r.robbery||{}),...robbery(t)};
    else if(c==='?'){const[hid,amount,w,how,secret,...x]=t.split('|').map(q=>q.trim());if(!x.length)throw Error('hidden '+hid);const a=amount.split(/\s+/);r.hidden.push({id:hid,...(range(a[0])?{money:range(a[0])}:{}),...(a.slice(range(a[0])?1:0).length?{items:Object.fromEntries(a.slice(range(a[0])?1:0).map(q=>{const[i,n]=q.split('*');return[i,num(n||1)]}))}:{}),when:when(w),how:kv(how),secret:secret==='-'?null:secret,text:x.join('|')})}
    else throw Error('line '+l)}
   out.push(r)}catch(x){problems.push(`${L[0].slice(0,50)}: ${x.message}`)}}
 return out}
// LOOT ROW  id | rolls | chance of nothing, % | item*weight:low-high $low-high*weight ...
export function loot(text){const out=[];for(const raw of text.split('\n')){const l=raw.trim();if(!l||l.startsWith('//'))continue;
  try{const[id,rolls,none,rows,note]=l.split('|').map(x=>x.trim());out.push({id:'loot:'+id,record:'loot',rolls:range(rolls)||[num(rolls),num(rolls)],nothing:num(none)/100,rows:rows.split(/\s+/).map(p=>{
    if(p[0]==='$'){const[a,w]=p.slice(1).split('*');const r=range(a);if(!r)throw Error('money '+p);return{money:r,weight:num(w)}}
    const m=/^([a-z0-9_]+)\*([\d.]+)(?::(\d+)-(\d+))?$/.exec(p);if(!m)throw Error('row '+p);return{item:m[1],weight:num(m[2]),count:m[3]?[+m[3],+m[4]]:[1,1]}}),...(note?{note}:{})})
  }catch(x){problems.push('loot '+l.slice(0,40)+': '+x.message)}}
 return out}
// Plain table rows: fields separated by '|', names given once.
export function rows(record,prefix,fields,text){const out=[];for(const raw of text.split('\n')){const l=raw.trim();if(!l||l.startsWith('//'))continue;const c=l.split('|').map(x=>x.trim());
  try{if(c.length!==fields.length)throw Error(c.length+' columns, not '+fields.length);const o={record};fields.forEach((f,i)=>{const[n,t]=f.split(':');if(c[i]==='-'){return}o[n]=t==='text'?c[i]:t==='kv'?kv(c[i]):t==='list'?c[i].split(/\s+/):val(c[i])});o.id=prefix+c[0];out.push(o)}catch(x){problems.push(record+' '+l.slice(0,50)+': '+x.message)}}
 return out}
// ---------------------------------------------------------------- the test, called by ../items/_check.mjs
export function check({I,S,LOC,shops:R,items,missions,residents,wants,err,info,V}){
 for(const p of problems)err('shop row',p);const res=new Map(residents.map(r=>[r.id,r])),svc=id=>S.has('service:'+id),lootT=id=>S.has('loot:'+id);
 const P=R.filter(r=>r.record==='place'),U=R.filter(r=>r.record==='use'),SH=[...P,...U];
 for(const l of Object.values(LOC))if(l.type!=='town'&&!S.has(l.id))err('no record for place',l.id);
 const sellers=new Map(),buyers=[];
 for(const s of SH){if(s.record==='place'&&!LOC[s.id])err('unknown place',s.id);if(s.keeper&&!res.has(s.keeper))err('keeper',s.id,s.keeper);if((s.stock.length||s.services.length)&&!s.greet.length&&!s.keeper)err('says nothing',s.id);
  const seen=new Set();for(const k of s.stock){const i=I.get(k.item);if(!i){err('stock',s.id,k.item);continue}if(seen.has(k.item))err('stocked twice',s.id,k.item);seen.add(k.item);const p=k.price??i.price*s.factor;if(!(p>0))err('free stock',s.id,k.item);(sellers.get(k.item)||sellers.set(k.item,[]).get(k.item)).push([s,p,k])}
  for(const v of s.services)if(!svc(v.id))err('service',s.id,v.id);for(const b of s.buys)buyers.push([s,b]);
  for(const k of['table','shelf'])if(s.robbery?.[k]&&!lootT(s.robbery[k]))err('loot table',s.id,s.robbery[k]);for(const a of s.robbery?.arms||[])if(!I.has(a))err('arms',s.id,a);
  for(const h of s.hidden){if(h.items)for(const k in h.items)if(!I.has(k))err('hidden item',s.id,k);if(h.secret&&!residents.some(r=>r.secrets.some(x=>x.id===h.secret)))err('secret',s.id,h.secret)}}
 for(const r of residents)for(const x of r.secrets)if(x.kind==='robbery'&&!P.some(s=>s.hidden.some(h=>h.secret===x.id)||s.robbery?.tips?.includes(x.id)))err('nothing is there for the secret',x.id,'at',x.loc);
 for(const s of R.filter(r=>r.record==='loot'))for(const w of s.rows)if(w.item&&!I.has(w.item))err('loot',s.id,w.item);
 // what content asks for can be bought
 const canBuy=(id,at)=>(sellers.get(id)||[]).concat(...items.filter(i=>i.as===id).map(i=>sellers.get(i.id)||[])).filter(([s])=>!at||s.id===at);
 const looted=new Set();for(const s of R)if(s.record==='loot')for(const w of s.rows)looted.add(w.item);for(const s of P)for(const h of s.hidden)for(const k in h.items||{})looted.add(k);for(const m of missions)for(const k in m.rewards?.items||{})looted.add(k);for(const m of missions)for(const k of m.rewards?.unlock?.weapons||[])looted.add(k);for(const s of SH)for(const a of s.robbery?.arms||[])looted.add(a);
 for(const r of R){if(r.record==='recipe'){for(const k of Object.keys({...r.uses,...r.makes}))if(!I.has(k))err('recipe',r.id,k);for(const k in r.makes)looted.add(k)}if(r.record==='service'){const e=r.effect||{};for(const v of[e.mod,...String(e.swap||'').split(':'),...String(e.gives||'').split(':')])if(I.has(v))looted.add(v);if(e.car&&!S.has('car:'+e.car))err('car',r.id)}}
 for(const[id,at,n,m]of wants){const c=canBuy(id,typeof at==='string'?at:at?.loc);if(!c.length)err('nobody sells',id,'for',m.id,at||'');else if(m.stages&&Math.max(...c.map(x=>x[2].count))<n)err('too few',id,'for',m.id,at||'')}
 for(const i of items)if(!['quest','prop'].includes(i.kind)&&!sellers.has(i.id)&&!looted.has(i.id)&&!i.tags.some(t=>['fish','hide','meat','charity','family','numbered'].includes(t))&&i.id!=='fists')(err('no way to get',i.id));
 for(const i of items)if(i.sell>0&&!['quest','prop'].includes(i.kind)&&!buyers.some(([,b])=>takes(b,i)))err('nobody buys',i.id,i.kind,i.tags.join());
 // buying here and selling there must not be a living, except for goods that are meant to travel. Worst case: Ma Barker buys (0.8), St. Clair sells (1.35)
 const all=['1932-03-01','1933-04-08','1933-05-02','1933-08-02','1933-12-07','1934-02-02'];let loops=0;
 for(const day of all)for(const[id,L]of sellers){const i=at(I.get(id),day);let lo=Infinity,ls;for(const[s,p,k]of L){const x=(k.price??i.price*s.factor);if((!k.from||k.from<=day)&&x<lo){lo=x;ls=s.id}}for(const[s,b]of buyers)if(takes(b,i)){const pay=Math.min(i.sell*b.rate*1.35,i.tags.includes('trade')||i.kind==='trade'?1e9:i.price*.75);if(pay>lo*.8+.011&&!i.tags.includes('trade')&&i.kind!=='trade'){loops++;err('money machine',day,id,'from',ls,lo.toFixed(2),'to',s.id,pay.toFixed(2))}}}
 for(const h of R.filter(r=>r.record==='house'))if(!LOC[h.place])err('house',h.id);for(const c of R.filter(r=>r.record==='cause'))if(!LOC[c.place]||(c.who&&!res.has(c.who)))err('cause',c.id);
 const n={};for(const r of R)n[r.record]=(n[r.record]||0)+1;info('shops',R.length,JSON.stringify(n),'| lines of stock',SH.reduce((a,s)=>a+s.stock.length,0),'| hidden',P.reduce((a,s)=>a+s.hidden.length,0))}
export const at=(i,day)=>{let o=i;for(const l of i.later||[])if(l.from<=day)o={...o,...l};return o};
export const takes=(b,i)=>b.what.some(w=>w==='all'||w===i.kind||i.tags.includes(w)||w===i.id)&&(b.hot||!i.tags.includes('hot'))&&!i.tags.includes('spent');
