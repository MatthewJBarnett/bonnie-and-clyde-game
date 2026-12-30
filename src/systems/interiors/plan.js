// Rooms: splitting a floor into rooms, then drawing walls, floors, ceilings, doors and windows for each of them.
import {C,mul} from './kit.js';
const PI=Math.PI,TH=.12;
export const LOOK={floor:['wp',0xa98256],wall:['pl',0xd9cdb0],ceil:['pl',0xd8d0bc],trim:0x5b3a24};
class Room{
 constructor(P,L,B,R,F,lk,sides){Object.assign(this,{P,L,B,R,F,lk,sides});P.rooms.push(this)}
 get W(){return this.R-this.L}get D(){return this.F-this.B}get cx(){return(this.L+this.R)/2}get cz(){return(this.B+this.F)/2}get H(){return this.P.H}
 look(l){this.lk={...this.lk,...l};return this}
 on(s,t,fn){const[x,z,h]=s==='b'?[t,this.B,0]:s==='f'?[t,this.F,PI]:s==='l'?[this.L,t,PI/2]:[this.R,t,-PI/2];this.P.k.at(x,0,z,h,fn);return this}
 at(x,z,h,fn){this.P.k.at(x,0,z,h,fn);return this}
 split(ax,pos,o={}){const P=this.P,z=ax==='z',lim=z?[this.B,this.F]:[this.L,this.R];pos=Math.min(lim[1]-.9,Math.max(lim[0]+.9,pos));const a=z?this.L:this.B,b=z?this.R:this.F,p={z,pos,a,b,doors:[]};P.rooms.splice(P.rooms.indexOf(this),1);
  for(const d of o.doors||[]){const w=d.w||.95,at=Math.min(b-w/2-.12,Math.max(a+w/2+.12,d.at??(a+b)/2));p.doors.push({h:2.1,leaf:!d.open,...d,w,at,h:Math.min(d.h||2.1,P.H-.1)})}p.doors.sort((x,y)=>x.at-y.at);P.parts.push(p);
  const lo=z?new Room(P,this.L,this.B,this.R,pos-TH/2,this.lk,{...this.sides,f:p}):new Room(P,this.L,this.B,pos-TH/2,this.F,this.lk,{...this.sides,r:p}),hi=z?new Room(P,this.L,pos+TH/2,this.R,this.F,this.lk,{...this.sides,b:p}):new Room(P,pos+TH/2,this.B,this.R,this.F,this.lk,{...this.sides,l:p});
  let u=a;const seg=(q,e)=>{if(e-q<.02)return;const m=(q+e)/2;z?P.k.col(m,0,pos,e-q,P.H,TH,{tag:'wall',s:'plaster'}):P.k.col(pos,0,m,TH,P.H,e-q,{tag:'wall',s:'plaster'});P.segs.push(z?[q,pos,e,pos]:[pos,q,pos,e])};
  for(const d of p.doors){seg(u,d.at-d.w/2);u=d.at+d.w/2;P.gaps.push(z?{x:d.at,z:pos,nx:0,nz:1,w:d.w}:{x:pos,z:d.at,nx:1,nz:0,w:d.w})}seg(u,b);return[lo,hi]}
}
export class Plan{
 constructor(k,W,D,H,o){Object.assign(this,{k,W,D,H,o});this.rooms=[];this.parts=[];this.segs=[];this.gaps=[];this.open=o.openings||[];const e=o.pocket?0:.014;
  this.root=new Room(this,-W/2+e,-D/2+e,W/2-e,D/2-e,{...LOOK,...o.look},{l:'o',r:'o',b:'o',f:'o'});const d=this.open.find(q=>q.kind==='door'&&q.side==='f')||this.open.find(q=>q.kind==='door');this.root.door=d?{x:d.x,z:d.z,w:d.width,h:d.height}:{x:0,z:D/2,w:1,h:2.1};this.root.pocket=!!o.pocket;this.root.openings=this.open}
 windows(){const out=[];for(const q of this.open)if(q.kind!=='door'||q.glass){const s=q.side,nx=s==='l'?1:s==='r'?-1:0,nz=s==='b'?1:s==='f'?-1:0;out.push({x:s==='l'?-this.W/2:s==='r'?this.W/2:q.x,y:q.sill+q.height/2,z:s==='b'?-this.D/2:s==='f'?this.D/2:q.z,nx,nz,area:q.width*q.height*(q.kind==='door'?.3:1)})}return out}
 // ---- drawing
 finish(){const k=this.k,H=this.H;if(k.dry)return;const pk=this.root.pocket;
  for(const r of this.rooms){this.slab(r,0);if(!r.lk.open)this.slab(r,1);for(const s of'bflr')if(!(r.lk.open&&r.sides[s]==='o'))this.face(r,s)}
  for(const p of this.parts)for(const d of p.doors){const h=p.z?0:PI/2;k.at(p.z?d.at:p.pos,0,p.z?p.pos:d.at,h,k=>{const c=d.trim||this.root.lk.trim;for(const s of[-1,1])k.box('fn',c,s*(d.w/2+.02),0,0,.05,d.h,TH+.05,{j:.02});for(const z of[-1,1]){for(const s of[-1,1])k.box('fn',c,s*(d.w/2+.045),0,z*(TH/2+.012),.1,d.h+.04,.024,{j:.02,f:'fblrt'});k.box('fn',c,0,d.h+.03,z*(TH/2+.014),d.w+.24,.12,.03,{j:.02})}k.box('fn',c,0,d.h,0,d.w,.05,TH+.05,{j:.02});k.box('fn',mul(c,.8),0,.001,0,d.w,.018,TH+.02)})}
  if(pk&&!this.root.lk.open)for(const q of this.open)this.frame(q,true);else if(!pk)for(const q of this.open)this.frame(q,false)}
 doors(){const k=this.k;for(const p of this.parts)for(const d of p.doors)if(d.leaf){const L=d.w-.05;k.at(p.z?d.at:p.pos,0,p.z?p.pos:d.at,p.z?0:PI/2,k=>{k.node('door',-L/2,.02,0,0,k=>k.leaf(L,d.h-.03,d.col||this.root.lk.door||this.root.lk.trim,d),{id:d.id||'door'+Math.round(p.pos*10)+'_'+Math.round(d.at*10),w:L,lh:d.h,locked:d.locked,secret:d.secret,prompt:d.prompt})})}}
 slab(r,up){const k=this.k,l=up?r.lk.ceil:r.lk.floor,[m,col,pat]=l,y=up?this.H-.025:.012,W=r.W+(up?TH:TH),D=r.D+TH,x0=r.L-TH/2,z0=r.B-TH/2;const cell=pat==='checker'?.42:up?.95:.6,nx=Math.max(1,Math.round(W/cell)),nz=Math.max(1,Math.round(D/cell)),dx=W/nx,dz=D/nz;
  const base=k.tint(Array.isArray(col)?col[0]:col,0),alt=Array.isArray(col)?k.tint(col[1],0):base;for(let i=0;i<nx;i++)for(let j=0;j<nz;j++){const a=x0+i*dx,b=z0+j*dz,c=(i+j)&1&&pat==='checker'?alt:base;up?k.quad(m,c,[a,y,b],[a+dx,y,b],[a+dx,y,b+dz],[a,y,b+dz]):k.quad(m,c,[a,y,b+dz],[a+dx,y,b+dz],[a+dx,y,b],[a,y,b])}
  if(up&&pat==='beams')for(let z=r.B+.5;z<r.F;z+=1.1)k.box('fn',r.lk.trim,r.cx,this.H-.2,z,r.W,.18,.14);if(up&&pat==='tin'){const c=mul(col,.86);for(let x=r.L+.6;x<r.R;x+=.6)k.box('en',c,x,y-.012,r.cz,.02,.012,r.D,{ao:1,j:0});for(let z=r.B+.6;z<r.F;z+=.6)k.box('en',c,r.cx,y-.012,z,r.W,.012,.02,{ao:1,j:0})}}
 holes(r,s){const v=s==='l'||s==='r',lo=v?r.B:r.L,hi=v?r.F:r.R,q=r.sides[s],out=[];if(q==='o'){for(const w of this.open)if(w.side===s){const c=v?w.z:w.x;if(c+w.width/2>lo&&c-w.width/2<hi)out.push([c-w.width/2,c+w.width/2,w.sill,w.sill+w.height])}}else for(const d of q.doors)if(d.at>lo&&d.at<hi)out.push([d.at-d.w/2,d.at+d.w/2,0,d.h]);return out}
 face(r,s){const k=this.k,l=r.lk,H=this.H,v=s==='l'||s==='r',lo=v?r.B:r.L,hi=v?r.F:r.R,hs=this.holes(r,s),wh=l.wains?l.wains[2]||.95:0;const us=new Set([lo,hi]),vs=new Set([0,H]);for(const h of hs){if(h[0]>lo&&h[0]<hi)us.add(h[0]);if(h[1]>lo&&h[1]<hi)us.add(h[1]);if(h[2]>0)vs.add(h[2]);if(h[3]<H)vs.add(h[3])}if(wh)vs.add(wh);
  const fill=(S,st)=>{const a=[...S].sort((x,y)=>x-y),o=[a[0]];for(let i=1;i<a.length;i++){const d=a[i]-a[i-1];if(d<1e-4)continue;const n=Math.ceil(d/st);for(let j=1;j<=n;j++)o.push(a[i-1]+d*j/n)}return o};const A=fill(us,.8),B=fill(vs,.8);
  const P=(u,y,o=0)=>s==='b'?[u,y,r.B+o]:s==='f'?[u,y,r.F-o]:s==='l'?[r.L+o,y,u]:[r.R-o,y,u],flip=s==='f'||s==='l',Q=(m,c,u0,u1,y0,y1,o,uv)=>flip?k.quad(m,c,P(u1,y0,o),P(u0,y0,o),P(u0,y1,o),P(u1,y1,o),null,uv):k.quad(m,c,P(u0,y0,o),P(u1,y0,o),P(u1,y1,o),P(u0,y1,o),null,uv);
  const cw=k.tint(l.wall[1],0),cd=wh?k.tint(l.wains[1],0):null,pu=l.paper&&k.constructor&&k.artUV(l.paper);
  for(let i=1;i<A.length;i++)for(let j=1;j<B.length;j++){const u=(A[i]+A[i-1])/2,y=(B[j]+B[j-1])/2;if(hs.some(h=>u>h[0]&&u<h[1]&&y>h[2]&&y<h[3]))continue;if(y<wh)Q(l.wains[0],cd,A[i-1],A[i],B[j-1],B[j],0);else if(pu){const f=Math.min(1,(A[i]-A[i-1])/.8),e=Math.min(1,(B[j]-B[j-1])/.8);Q('art',[1,1,1],A[i-1],A[i],B[j-1],B[j],0,[pu[0],pu[1],pu[0]+(pu[2]-pu[0])*f,pu[1]+(pu[3]-pu[1])*e])}else Q(l.wall[0],cw,A[i-1],A[i],B[j-1],B[j],0)}
  const gaps=hs.filter(h=>h[2]<.05).sort((a,b)=>a[0]-b[0]),run=(y,h,d,c,g)=>{let u=lo;const S=(a,b)=>{if(b-a<.03)return;const t=k.tint(c,.02);Q('fn',t,a,b,y,y+h,d);const p0=P(a,y+h,d),p1=P(b,y+h,d),q0=P(a,y+h,0),q1=P(b,y+h,0);flip?k.quad('fn',t,p1,p0,q0,q1):k.quad('fn',t,p0,p1,q1,q0)};for(const q of g){S(u,q[0]-.09);u=q[1]+.09}S(u,hi)};
  if(l.trim!==0){run(.012,.14,.02,l.trim,gaps);if(wh)run(wh,.055,.035,l.trim,hs.filter(h=>h[2]<wh&&h[3]>wh).sort((a,b)=>a[0]-b[0]));if(l.rail)run(H-.42,.04,.025,l.trim,hs.filter(h=>h[3]>H-.44).sort((a,b)=>a[0]-b[0]))}if(l.crown!==0){const t=k.tint(l.crown||l.ceil[1],.02);Q('pl',t,lo,hi,H-.1,H-.02,.05)}
  if(wh&&l.wains[3]!==0)for(let u=lo+.35;u<hi;u+=.7)if(!hs.some(h=>u>h[0]-.05&&u<h[1]+.05&&h[2]<wh))Q('fn',k.tint(mul(l.wains[1],.72),.02),u-.012,u+.012,.15,wh,.006)}
 frame(q,pk){const k=this.k,s=q.side,h=s==='b'?0:s==='f'?PI:s==='l'?PI/2:-PI/2,x=s==='l'?-this.W/2:s==='r'?this.W/2:q.x,z=s==='b'?-this.D/2:s==='f'?this.D/2:q.z,room=this.rooms.find(r=>x>=r.L-.2&&x<=r.R+.2&&z>=r.B-.2&&z<=r.F+.2)||this.rooms[0],l=room.lk,c=l.trim||0x5b3a24,w=q.width,H=q.height,y=q.sill;
  k.at(x,0,z,h,k=>{for(const e of[-1,1])k.box('fn',c,e*(w/2+.05),Math.max(.0,y-.04),.022,.1,H+.08,.04,{j:.02});k.box('fn',c,0,y+H,.025,w+.24,.13,.05,{j:.02});
   if(q.kind!=='door'){k.box('fn',c,0,y-.06,.06,w+.26,.05,.14,{j:.02});
    if(pk){k.panes.push(1);const uv=k.artUV(['view',1.4,1,{v:l.view||'city'}]);k.quad('vw',[1,1,1],[-w/2,y,.004],[w/2,y,.004],[w/2,y+H,.004],[-w/2,y+H,.004],null,uv);k.box('fn',c,0,y+H/2-.02,.02,w,.045,.03,{j:0});k.box('fn',c,0,y,.018,.03,H,.025,{j:0});for(const e of[0,1])k.box('fn',c,0,y+e*(H-.04),.018,w,.04,.025,{j:0})}
    const cu=l.curtain;if(cu&&y>.3){k.bar('gd',C.brass,[-w/2-.18,y+H+.1,.12],[w/2+.18,y+H+.1,.12],.012);for(const e of[-1,1]){const n=5,W2=Math.min(.42,w*.3),b=Math.max(.12,l.curtainLong?.05:y-.22);for(let i=0;i<n;i++){const a=e*(w/2+.14-i*W2/n),d=e*(w/2+.14-(i+1)*W2/n),za=.09+(i%2)*.05,zd=.09+((i+1)%2)*.05,p=[a,za],r=[d,zd],[m,o]=e>0?[r,p]:[p,r];const t=k.tint(cu,.03);k.quad('cl',t,[m[0],b,m[1]],[o[0],b,o[1]],[o[0],y+H+.1,o[1]],[m[0],y+H+.1,m[1]],[.8,.8,1,1])}}}}
   else if(pk&&!q.nodoor){k.box('fn',c,0,0,.01,w,q.height,.03);k.push(-w/2,0,.03,0);k.leaf(w,q.height,l.door||c,{glass:l.doorGlass??true,flat:true});k.pop()}})}
}
