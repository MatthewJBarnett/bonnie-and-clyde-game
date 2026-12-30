// The host decides everything about the law. Guests receive heat, zones and officers' summary, and send what they did.
export function createNet(S){
 const {ctx}=S;let t=0,off=[],hooked=null;const mp=()=>ctx.sys.multiplayer,n=(v,a,b,d=0)=>Number.isFinite(+v)?Math.min(b,Math.max(a,+v)):d;
 S.send=(type,data)=>mp()?.send?.(type,data)||false;
 const ped=from=>{const id=typeof from==='string'?from:from?.id;const e=id&&ctx.entities.get(id);if(e&&S.isOurs(e))return e;return S.party().find(q=>q!==ctx.sys.player?.entity&&S.isHuman(q))||ctx.sys.player?.partner||S.primary()};
 const zones=()=>S.search?S.search.zones.map(z=>[Math.round(z.pos.x),Math.round(z.pos.z),Math.round(z.r)]):[];
 S.snapshot=()=>({heat:+S.heat.toFixed(2),lethal:S.lethal,region:S.jurisdiction,evading:!!S.search&&S.heat>=1,progress:S.search?+(S.search.t/(S.search.need||1)).toFixed(2):0,zones:zones(),blocks:S.director.blocks.map(b=>({x:+b.pos.x.toFixed(1),z:+b.pos.z.toFixed(1),h:+b.h.toFixed(2)})),
  units:S.units.map(u=>({id:u.id,kind:u.kind,state:u.st,car:u.car&&!u.car.removed?{id:u.car.id,model:u.car.data.model,x:+u.car.pos.x.toFixed(1),y:+u.car.pos.y.toFixed(1),z:+u.car.pos.z.toFixed(1),h:+u.car.heading.toFixed(2),siren:!!u.car.data.siren}:null,men:u.men.filter(q=>!q.gone).map(q=>({id:q.e.id,preset:q.e.data.preset,weapon:q.w,x:+q.e.pos.x.toFixed(1),y:+q.e.pos.y.toFixed(1),z:+q.e.pos.z.toFixed(1),h:+q.e.heading.toFixed(2),hp:Math.round(q.e.health),state:q.st}))})),hunter:{stage:S.f.hamer?.stage||0,closeness:Math.round(S.f.hamer?.closeness||0)}});
 function hook(){const m=mp();if(!m?.on||hooked===m)return;off.forEach(f=>f());hooked=m;off=[
  m.on('law.state',d=>{if(S.authority||!d)return;const prev=S.heat;S.heat=n(d.heat,0,5);S.f.heat=S.heat;S.lethal=!!d.lethal;if(typeof d.region==='string')S.jurisdiction=d.region;const Z=Array.isArray(d.zones)?d.zones.slice(0,6):[];S.search=d.evading&&Z.length?{t:n(d.progress,0,1),need:1,inside:false,zones:Z.map(z=>({pos:new ctx.THREE.Vector3(n(z[0],-4e3,4e3),0,n(z[1],-4e3,4e3)),r:n(z[2],0,800),max:0,d:9}))}:null;if(prev!==S.heat){S.emitHeat(prev);if(prev>0&&S.heat===0)ctx.bus.emit('heat:cleared',{evaded:true})}}),
  m.on('law.crime',(d,from)=>{if(!S.authority||!d||typeof d.type!=='string')return;S.crime(d.type.slice(0,30),{pos:{x:n(d.x,-4e3,4e3),y:n(d.y,-200,900),z:n(d.z,-4e3,4e3)},severity:n(d.severity,0,3,1),by:ped(from)})}),
  m.on('law.cut',(d)=>{if(S.authority&&d)S.cutPhone({x:n(d.x,-4e3,4e3),z:n(d.z,-4e3,4e3)})}),
  m.on('law.surrender',(d,from)=>{if(S.authority){const e=ped(from);e&&S.surrender(e)}}),
  m.on('law.bribe',d=>{if(S.authority&&d&&S.heat<3&&!S.lethal&&n(d.amount,0,1e5)>=S.bribePrice()&&Math.random()<.78)S.clearHeat()}),
  m.on('law.arrest',d=>{if(!S.authority&&d&&d.id===ctx.sys.player?.entity?.id)S.arrest.arrest(null)})]}
 return{update(dt){if((t-=dt)>0)return;t=.4;hook();if(S.authority&&mp()?.connected)S.send('law.state',{heat:+S.heat.toFixed(2),lethal:S.lethal,region:S.jurisdiction,evading:!!S.search&&S.heat>=1,progress:S.search?S.search.t/(S.search.need||1):0,zones:zones()})}}}
