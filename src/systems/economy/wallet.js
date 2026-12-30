import {buildItems,WEIGHT,WEAPONS} from './items.js';
import {LOC,regionAt} from '../../data/locations.js';
// Money, inventory and the small helpers every other file uses. E is the shared economy object.
export const clamp=(v,a,b)=>v<a?a:v>b?b:v;
export const money=n=>{n=Math.round(n*100)/100;const s=Math.abs(n)>=100?Math.round(Math.abs(n)).toLocaleString('en-US'):Math.abs(n)%1?Math.abs(n).toFixed(2):String(Math.abs(n));return(n<0?'-$':'$')+s};
const d2=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
export const dist=d2;
export function createWallet(ctx){
 const E={ctx,items:buildItems(ctx.content.items)};
 const fresh=()=>({v:1,places:{},cased:{},outfits:['default','work'],houses:{},owned:{barrow_station:{up:[]}},stash:{money:0,items:{},valuables:{},weapons:{}},family:{barrow:10,parker:10},wants:{},stays:{},vest:0,rumours:0,robberies:0,known:0,manifests:{}});
 E.F=()=>{const f=ctx.state.flags;let e=f.economy;if(!e||!e.v)e=f.economy=Object.assign(fresh(),e||{});return e};
 E.fill=()=>{const e=E.F(),n=fresh();for(const k in n)if(e[k]===undefined)e[k]=n[k];for(const id of ctx.state.safehouses)e.owned[id]??={up:[]};ctx.state.inventory.items??={};ctx.state.inventory.valuables??={};ctx.state.inventory.weapons??={}};
 E.day=()=>ctx.sys.environment?.day??ctx.state.time.day;E.hour=()=>ctx.sys.environment?.hour??ctx.state.time.hour;
 E.now=()=>E.day()*24+E.hour(); // game hours
 E.weekday=()=>(2+E.day())%7; // 1 March 1932 was a Tuesday
 E.toast=(t,o)=>ctx.sys.hud?.toast?ctx.sys.hud.toast(t,{time:3.2,...o}):E.ui?.note(t);
 E.sfx=(n,o)=>ctx.sys.audio?.play?.(n,o);
 E.auth=()=>ctx.sys.multiplayer?.isAuthority!==false;
 E.heat=()=>ctx.sys.law?.heat||0;
 E.me=()=>ctx.sys.player?.entity||null;
 // Every human player, plus the AI companions who also hold guns.
 E.players=()=>{const p=ctx.sys.player;const l=ctx.sys.multiplayer?.players?.()??[p?.entity,p?.partner];return(Array.isArray(l)?l:[...l]).map(e=>e?.entity||e).filter(e=>e?.pos&&!e.removed)};
 E.crew=()=>{const s=new Set(E.players());const p=ctx.sys.player;for(const q of p?.partners||[p?.partner])if(q?.pos)s.add(q);for(const g of ctx.sys.npc?.gang?.members||[]){const e=typeof g==='string'?ctx.entities.get(g):g?.entity||g;if(e?.pos&&!e.removed)s.add(e)}return[...s].filter(e=>e.alive&&!e.data?.down)};
 E.isCrew=e=>!!e&&(e.faction==='player'||e.faction==='gang'||e.tags?.has('player')||e.tags?.has('partner'));
 E.stat=(k)=>{const p=ctx.sys.player,id=p?.active||ctx.state.player.active,s=ctx.sys.cast?.skills?.(id)||ctx.state.player.stats?.[id];return s?.[k]??ctx.state.player.stats?.[id]?.[k]??2};
 E.count=(k,n=1)=>ctx.sys.profile?.stat?.(k,n);
 E.unlock=id=>ctx.sys.profile?.unlock?.(id);
 E.sympathy=n=>{const s=ctx.state;s.sympathy=clamp((s.sympathy??50)+n,0,100)};
 E.region=id=>{const l=LOC[id];return l?regionAt(l.x,l.z).id:'texas'};
 E.crime=(type,o)=>{if(!E.auth())return;const l=ctx.sys.law;if(l?.crime)l.crime(type,o);else ctx.bus.emit('crime',{type,pos:o?.pos,severity:o?.severity||1})};
 E.drunk=0;
 // ---- money
 E.addMoney=(n,reason='')=>{n=Math.round((+n||0)*100)/100;if(!n)return ctx.state.money;const was=ctx.state.money;ctx.state.money=Math.max(0,Math.round((was+n)*100)/100);const d=Math.round((ctx.state.money-was)*100)/100;if(!d)return was;
  ctx.bus.emit('money',{delta:d,total:ctx.state.money,reason});if(d>0){E.count('earned',d);if(ctx.state.money>=1000)E.unlock('thousand_dollars')}else E.count('spent',-d);return ctx.state.money};
 E.spend=(n,reason='')=>{n=Math.round((+n||0)*100)/100;if(!(n>=0)||ctx.state.money+1e-6<n)return false;if(n)E.addMoney(-n,reason);return true};
 // ---- items. Valuables live in their own drawer so they can be fenced together.
 const bagOf=id=>E.items[id]?.kind==='valuable'?ctx.state.inventory.valuables:ctx.state.inventory.items;
 E.addItem=(id,n=1)=>{n=Math.floor(n);if(!(n>0))return 0;if(WEAPONS[id]){E.giveWeapon(id,WEAPONS[id].each?n:undefined);return n}if(!E.items[id])E.items[id]={id,name:String(id).replace(/_/g,' ').replace(/^./,c=>c.toUpperCase()),kind:'misc',price:1,sell:.5,desc:'',effect:null};
  const b=bagOf(id);b[id]=(b[id]||0)+n;ctx.bus.emit('item',{id,delta:n});return b[id]};
 E.hasItem=(id,n=1)=>(bagOf(id)?.[id]||0)>=n;E.itemCount=id=>bagOf(id)?.[id]||0;
 E.removeItem=(id,n=1)=>{const b=bagOf(id);if(!((b[id]||0)>=n)||n<=0)return false;b[id]-=n;if(b[id]<=0)delete b[id];ctx.bus.emit('item',{id,delta:-n});return true};
 E.hasTool=t=>{for(const id in ctx.state.inventory.items)if(ctx.state.inventory.items[id]>0&&E.items[id]?.effect?.tool===t)return id;return null};
 E.valuablesWorth=(rate=1)=>{let v=0;for(const id in ctx.state.inventory.valuables)v+=(E.items[id]?.sell||0)*ctx.state.inventory.valuables[id];return v*rate};
 E.sellValuables=(rate=1)=>{let v=E.valuablesWorth(rate);if(!v)return 0;const L=ctx.state.inventory.valuables;for(const id of Object.keys(L))E.removeItem(id,L[id]);v=E.addMoney(v,'Sold to the fence')&&Math.round(v*100)/100;E.sfx('cash_register');E.count('fenced',v);return v};
 E.weaponsOwned=()=>ctx.state.inventory.weapons;
 E.giveWeapon=(w,ammo)=>{const D=WEAPONS[w];if(!D)return;ammo??=D.ammo;if(ctx.sys.combat?.give){ctx.sys.combat.give(E.me()?.id||'player',w,ammo);if(E.weaponsOwned()[w])return}const W=E.weaponsOwned(),q=W[w]||(W[w]={ammo:0,mag:0});q.ammo=(q.ammo||0)+ammo};
 E.addAmmo=(w,n)=>{const q=E.weaponsOwned()[w];if(!q)return false;if(ctx.sys.combat?.give)ctx.sys.combat.give(E.me()?.id||'player',w,n);else q.ammo=(q.ammo||0)+n;return true};
 E.takeWeapon=w=>{if(ctx.state.equipped===w){const o=Object.keys(E.weaponsOwned()).find(k=>k!==w)||'fists';if(ctx.sys.combat?.equip)ctx.sys.combat.equip(E.me(),o);ctx.state.equipped=o}delete E.weaponsOwned()[w]};
 E.armed=()=>{const w=ctx.state.equipped;return!!w&&!['fists','none'].includes(w)};
 E.weight=id=>WEIGHT[id]??.5;E.capacity=()=>{let c=30;for(const id in ctx.state.inventory.items){const k=E.items[id]?.effect?.carry;if(k)c=Math.max(c,30+k)}return c};
 // ---- using things
 E.use=id=>{const it=E.items[id],e=it?.effect,P=ctx.sys.player,me=E.me();if(!it||!E.hasItem(id))return false;if(!e||e.gift||e.tool||e.carry)return false;
  if(e.fuel||e.tyres||e.plate){const v=P?.inVehicle||nearCar(3.5);if(!v){E.toast('Stand by a car to use that');return false}const D=v.data||(v.data={});
   if(e.fuel){if((D.fuel??1)>.95){E.toast('The tank is full');return false}D.fuel=Math.min(1,(D.fuel??0)+e.fuel);E.sfx('pour')}
   else if(e.tyres){const w=D.body?.wheels,i=w?.findIndex(q=>q.flat);if(!w||i<0){E.toast('Every tyre is sound');return false}E.fixTyre(v,i);E.sfx('wrench')}
   else E.swapPlates(v);E.removeItem(id);E.toast(it.name+' used');return true}
  if(e.armor){E.F().vest=e.armor;E.removeItem(id);E.sfx('cloth');E.toast('Vest strapped on under the coat');return true}
  if(e.mask){P?.setMask?.(!P.isMasked);return true}
  if(e.heal){if(me&&me.health>=me.maxHealth&&!e.focus&&!e.drunk){E.toast('You are in good shape already');return false}P?.heal?.(P.active,e.heal)}
  if(e.focus)P?.special?.add?.(P.active,e.focus);if(e.drunk)E.drunk=Math.min(1,E.drunk+e.drunk);
  E.removeItem(id);me?.data?.rig?.play?.(it.kind==='drink'||it.kind==='trade'?'drink':it.kind==='gift'?'smoke':'pickup',{upper:true});E.sfx(it.kind==='medical'?'cloth':it.kind==='food'?'eat':'drink');E.count('used_'+it.kind);return true};
 const nearCar=E.nearCar=r=>{const me=E.me();if(!me)return null;let b=null,bd=r*r;for(const v of ctx.entities.near(me.pos.x,me.pos.z,r+1,'vehicle')){const d=v.pos.distanceToSquared(me.pos);if(d<bd){bd=d;b=v}}return b};
 E.fixTyre=(v,i)=>{const w=v.data?.body?.wheels?.[i];if(w){w.flat=false;w.grip=1}if(ctx.sys.vehicles?.fixTyre)ctx.sys.vehicles.fixTyre(v,i)};
 const ST=['TX','LA','AR','OK','MO','KS','IA'];
 E.newPlate=()=>{const r=ctx.rng;return`${r.pick(ST)} ${r.int(100,999)}-${r.int(100,999)}`};
 E.swapPlates=v=>{const p=E.newPlate();if(ctx.sys.vehicles?.setPlate)ctx.sys.vehicles.setPlate(v,p);else v.data.plate=p;v.data.plateHot=false;v.data.wanted=false;E.sfx('wrench');E.count('plates');ctx.bus.emit('vehicle:disguised',{vehicleId:v.id,how:'plates'});return p};
 // A vest soaks part of what gets through until it is spent.
 ctx.bus.on('damage',({entity,amount,part,weapon})=>{const f=E.F();if(!(f.vest>0)||entity!==E.me()||!(amount>0)||part==='head'||part==='leg'||['fall','crash','drown','fire'].includes(weapon))return;if(!entity.alive||entity.health<=1)return;const k=Math.min(f.vest,amount*.5);f.vest=Math.max(0,f.vest-k*1.2);entity.health=Math.min(entity.maxHealth,entity.health+k);if(f.vest<=0){f.vest=0;E.toast('The vest is shot through')}});
 return E}
