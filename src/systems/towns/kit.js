// Architectural kit: walls with real openings, roofs, shopfronts, trim, porches and street props.
import {Writer,Both} from './builder.js';
import {LID,SIZE,GRID} from './textures.js';
import {hash} from '../../core/rng.js';
export class Null{xf(){return this}get n(){return 0}}
for(const k of['v','i','quad','poly','box','cyl','beam','ball','sign'])Null.prototype[k]=()=>0;
export const mul=(c,f)=>{const q=x=>Math.min(255,Math.max(0,x*f|0));return q(c>>16&255)<<16|q(c>>8&255)<<8|q(c&255)};
export const BRICK=[0x9a4a36,0x8a3f30,0xa65a40,0x7d3a2e,0xb07a52,0xc09a68,0x8f5a44,0x6e3a30,0xa8694a];
export const TRIM=[0xe8dfc8,0xd8cbb0,0xc9bfa6,0x3f5a46,0x5b2f24,0x2f4152,0x7b6a4e,0xf0e8d6];
export const HOUSE=[0xefe9da,0xf4efe2,0xd9d2b8,0xc7cdb4,0xb9c6c9,0xe6d5a6,0xcfb59a,0xdedacb,0xa9b59a];
export const ROOF=[0x5a5048,0x4c4a4a,0x6b4a3c,0x46504a,0x5c5a56,0x7a5a48];
export const WOOD=[0xa08a6e,0x8d7a62,0x7a6a56,0xa3967f,0x6e6253];
export const AWN=[0x2f5d43,0x9b2a20,0x29507a,0xb0762a,0x5a3a26,0x3f3f3c];
export const f3=(k,side,x0,z0,x1,z1)=>side==='f'?{o:[x0,z1],u:[1,0],n:[0,1],L:x1-x0,s:side}:side==='b'?{o:[x1,z0],u:[-1,0],n:[0,-1],L:x1-x0,s:side}:side==='r'?{o:[x1,z1],u:[0,-1],n:[1,0],L:z1-z0,s:side}:{o:[x0,z0],u:[0,1],n:[-1,0],L:z1-z0,s:side};
export const P=(f,u,v,n=0)=>[f.o[0]+f.u[0]*u+f.n[0]*n,v,f.o[1]+f.u[1]*u+f.n[1]*n];
export class Kit{
 constructor(signs){this.signs=signs;this.nul=new Null();this.first=false;this.cols=[];this.reset(null,null,null,null)}
 reset(d,s,g,l){this.escapes=[];this.inst=[];this.d=d||this.nul;this.s=s||this.nul;this.g=g||this.nul;this.l=l||this.nul;this.a=new Both(this.d,this.s);this.wins=[];this.lamps=[];this.wires=[];this.props=[];this.ranges=[];this.bid=0;this.bk=null;this.anims=[];this.detail=!!d}
 at(x,y,z,h){this.x=x;this.y=y;this.z=z;this.h=h;for(const w of[this.d,this.s,this.g,this.l])w.xf(x,y,z,h);this.c=Math.cos(h);this.sn=Math.sin(h);return this}
 lift(dy){return this.at(this.x,this.y+dy,this.z,this.h)}
 push(x,y,z,h=0){(this.st||=[]).push([this.x,this.y,this.z,this.h]);const p=this.W(x,y,z);return this.at(p.x,p.y,p.z,this.h+h)}
 pop(){return this.at(...this.st.pop())}
 // steps from a raised floor (y=0) down to the ground at -h
 stoop(x,z,w,h,tint=0xaaa294,layer='concrete'){const n=Math.max(1,Math.ceil(h/.19));for(let i=1;i<n;i++){const y=-h*i/n;this.a.box(x-w/2,-h-.4,z,x+w/2,y,z+.3*i,layer,tint,'flrt');this.col(x-w/2,-h-.4,z+.3*(i-1),x+w/2,y,z+.3*i,'concrete','step')}}
 W(x,y,z){return{x:this.x+x*this.c+z*this.sn,y:this.y+y,z:this.z-x*this.sn+z*this.c}}
 // Place one of our Blender models instead of the geometry fn() would write; fn still adds colliders, lamps and the far model.
 model(names,x,y,z,h,fn){const n=this.models?.pick(names);if(!n)return fn();const d=this.d,a=this.a;this.d=this.nul;this.a=new Both(this.nul,this.s);try{fn()}finally{this.d=d;this.a=a}if(this.detail){const p=this.W(x,y,z);this.inst.push({n,x:p.x,y:p.y,z:p.z,h:this.h+h,key:this.bk?this.site.id+':'+this.bk.id:null})}}
 // furniture and clutter with no hand-built twin of its own: fn is the fallback look, box the collider
 // breakable group: colliders and vertices made inside fn vanish together. frag: debris material
 brk(speed,frag,kind,fn){const id=this.bid++,o=this.bk,v0=this.d.n,l0=this.l.n,p=this.bk={id,speed,frag,kind};fn();this.bk=o;if(this.detail)this.ranges[id]=[v0,this.d.n,l0,this.l.n];return p}
 wireLine(x0,y0,z0,x1,y1,z1,sag=0){if(!this.detail)return;const a=this.W(x0,y0,z0),b=this.W(x1,y1,z1);this.wire(a,b,sag)}
 wire(a,b,sag){const n=sag?6:1;for(let i=0;i<n;i++)for(const t of[i/n,(i+1)/n])this.wires.push(a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t-sag*4*t*(1-t),a.z+(b.z-a.z)*t)}
 stoopRamp(x,z,w,h){this.a.poly([[x-w/2,-.02,z+1.6],[x+w/2,-.02,z+1.6],[x+w/2,h,z],[x-w/2,h,z]],0x8a7560,'plankh');for(let i=0;i<2;i++)this.col(x-w/2,-.3,z,x+w/2,h*(1-(i+1)/3),z+.8*(i+1),'wood','step')}
 // collider from local bounds
 col(x0,y0,z0,x1,y1,z1,surface='brick',tag='building',extra){if(!this.first)return;if(surface==='marble'||surface==='tile')surface='concrete';const p=this.W((x0+x1)/2,(y0+y1)/2,(z0+z1)/2);this.cols.push({type:'box',pos:p,half:{x:Math.abs(x1-x0)/2,y:Math.abs(y1-y0)/2,z:Math.abs(z1-z0)/2},heading:this.h,surface,tag,brk:this.bk,...extra})}
 colcyl(x,y,z,r,h,surface='metal',tag='building'){if(!this.first)return;const p=this.W(x,y,z);this.cols.push({type:'cylinder',pos:p,radius:r,height:h,surface,tag,brk:this.bk})}
 // ---- walls ----
 q(w,f,u0,u1,v0,v1,n,layer,tint,F){if(u1-u0<.004||v1-v0<.004)return;const S=SIZE[LID[layer]]||[1,1],o=f.off||0,V=S[1]?[v0/S[1],v1/S[1]]:[0,1];w.quad(P(f,u0,v0,n),P(f,u1,v0,n),P(f,u1,v1,n),P(f,u0,v1,n),tint,[LID[layer],0,0,0],[(u0+o)/S[0],V[0],(u1+o)/S[0],V[1]],F)}
 // full-quad panel (window, door): uv 0..1
 pane(w,f,u0,u1,v0,v1,n,layer,tint,F,seed){return w.quad(P(f,u0,v0,n),P(f,u1,v0,n),P(f,u1,v1,n),P(f,u0,v1,n),tint,[LID[layer],seed??(this.rv()*255|0),Math.min(255,(u1-u0)*10),Math.min(255,(v1-v0)*10)],[0,0,1,1],F)}
 // rectangular decomposition around openings
 cells(L,v0,v1,ops,cb){const vs=[...new Set([v0,v1,...ops.flatMap(o=>[o.v0,o.v1])])].filter(v=>v>=v0-1e-6&&v<=v1+1e-6).sort((a,b)=>a-b);
  for(let i=0;i<vs.length-1;i++){const a=vs[i],b=vs[i+1];if(b-a<.004)continue;let u=0;const row=ops.filter(o=>o.v0<b-1e-4&&o.v1>a+1e-4).sort((p,q)=>p.u0-q.u0);for(const o of row){if(o.u0>u)cb(u,o.u0,a,b);u=Math.max(u,o.u1)}if(u<L)cb(u,L,a,b)}}
 // st:{layer,tint,trim,dp}; ops: {u0,u1,v0,v1,t:'win'|'door'|'void'|'glass'|'blind',layer,tint,lintel,sill,arch}
 wall(f,v0,v1,st,ops=[]){if(!this.detail)return;const d=this.d,{layer,tint}=st;this.cells(f.L,v0,v1,ops,(a,b,c,e)=>this.q(d,f,a,b,c,e,0,layer,tint));for(const o of ops)this.opening(f,st,o)}
 opening(f,st,o){const d=this.d,{layer,tint}=st,dp=o.dp??st.dp??.16,{u0,u1,v0,v1}=o,trim=st.trim??0xd8cbb0,dk=mul(tint,.62),S=SIZE[LID[layer]],l=[LID[layer],0,0,0];
  if(dp>0&&o.rev!==false){const T=dp/S[0],H=(v1-v0)/(S[1]||1);d.quad(P(f,u0,v0,0),P(f,u0,v0,-dp),P(f,u0,v1,-dp),P(f,u0,v1,0),dk,l,[0,0,T,H]);d.quad(P(f,u1,v0,-dp),P(f,u1,v0,0),P(f,u1,v1,0),P(f,u1,v1,-dp),dk,l,[0,0,T,H]);
   d.quad(P(f,u0,v1,-dp),P(f,u1,v1,-dp),P(f,u1,v1,0),P(f,u0,v1,0),mul(tint,.4),l,[0,0,(u1-u0)/S[0],T]);if(!o.nosillrev)d.quad(P(f,u0,v0,0),P(f,u1,v0,0),P(f,u1,v0,-dp),P(f,u0,v0,-dp),trim,[LID.trim,0,0,0],[0,0,(u1-u0),dp])}
  if(o.arch){const h=o.arch,n=5,vs=v1-h,um=(u0+u1)/2,hw=(u1-u0)/2;for(const s of[-1,1]){const pts=[];for(let i=0;i<=n;i++){const a=i/n*Math.PI/2;pts.push([um+s*hw*Math.cos(a),vs+h*Math.sin(a)])}const cu=s<0?u0:u1;for(let i=0;i<n;i++){const A=pts[i],B=pts[i+1],t=[P(f,cu,v1,0),P(f,A[0],A[1],0),P(f,B[0],B[1],0)];d.poly(s<0?t:[t[0],t[2],t[1]],tint,layer)}
    if(st.archTrim!==0)for(let i=0;i<n;i++){const A=pts[i],B=pts[i+1],k=.16;const A2=[um+(A[0]-um)*(1+k/hw),vs+(A[1]-vs)*(1+k/h)],B2=[um+(B[0]-um)*(1+k/hw),vs+(B[1]-vs)*(1+k/h)];const t=[P(f,A[0],A[1],.04),P(f,B[0],B[1],.04),P(f,B2[0],B2[1],.04),P(f,A2[0],A2[1],.04)];d.poly(s<0?[t[0],t[1],t[2],t[3]]:[t[1],t[0],t[3],t[2]],st.archTint??trim,'trim')}}}
  if(o.lintel){const e=.12,h=o.lintel===2?.32:.2;this.slab(f,u0-e,u1+e,v1,v1+h,.05,'stone',trim)}
  if(o.sill!==0&&o.t!=='door'&&o.t!=='void'){this.slab(f,u0-.08,u1+.08,v0-.1,v0,.09,'trim',trim)}
  if(o.casing){const c=.13;for(const[a,b,x,y]of[[u0-c,u0,v0,v1],[u1,u1+c,v0,v1],[u0-c-.03,u1+c+.03,v1,v1+c+.03]])this.slab(f,a,b,x,y,.035,'trim',trim)}
  if(o.shut){const w=(u1-u0)*.5;for(const a of[u0-w-.16,u1+.16])this.pslab(f,a,a+w,v0,v1,.05,'louver',o.shut)}
  if(o.t==='void')return;
  if(o.t==='glass'){this.glassPane(f,o,-dp*.6,st);return}
  const lay=o.layer||(o.t==='door'?'door':'sash');const vs=this.pane(d,f,u0,u1,v0,v1,-dp,lay,o.tint??trim);if(LID[lay]>=LID.sash&&LID[lay]<=LID.door2)this.win(f,o,-dp,vs,0)}
 win(f,o,n,vs,glass,c){const p=P(f,(o.u0+o.u1)/2,(o.v0+o.v1)/2,n),w=this.W(...p);this.wins.push({x:w.x,y:w.y,z:w.z,nx:f.n[0]*this.c+f.n[1]*this.sn,nz:-f.n[0]*this.sn+f.n[1]*this.c,vs,w:o.u1-o.u0,h:o.v1-o.v0,glass,col:c})}
 glassPane(f,o,n,st){const d=this.d,{u0,u1,v0,v1}=o,t=o.tint??st.trim??0xd8cbb0,b=.055,bar=(a,c,x,y)=>{const e=.035;this.fbox(f,a,c,x,y,n-e,n+e,'trim',t)};bar(u0,u0+b,v0,v1);bar(u1-b,u1,v0,v1);bar(u0,u1,v0,v0+b);bar(u0,u1,v1-b,v1);const nx=o.nx||1,ny=o.ny||1;for(let i=1;i<nx;i++){const x=u0+(u1-u0)*i/nx;bar(x-.02,x+.02,v0,v1)}for(let i=1;i<ny;i++){const y=v0+(v1-v0)*i/ny;bar(u0,u1,y-.02,y+.02)}if(o.transom){const y=v1-o.transom;bar(u0,u1,y-.03,y+.03)}
  const seed=this.rv()*255|0,vs=this.g.quad(P(f,u0,v0,n),P(f,u1,v0,n),P(f,u1,v1,n),P(f,u0,v1,n),0xffffff,[0,seed,Math.min(255,(u1-u0)*10),Math.min(255,(v1-v0)*10)],[0,0,1,1]);
  this.win(f,o,n,vs,1)}
 glassCol(f,o,n){if(!this.first)return;const A=P(f,o.u0,o.v0,n-.02),B=P(f,o.u1,o.v1,n+.02);this.col(Math.min(A[0],B[0]),o.v0,Math.min(A[2],B[2]),Math.max(A[0],B[0]),o.v1,Math.max(A[2],B[2]),'glass','window',{isGlass:true})}
 // raised slab on a wall face
 slab(f,u0,u1,v0,v1,t,layer,tint,w=this.d,F){this.q(w,f,u0,u1,v0,v1,t,layer,tint,F);const id=[LID[layer],0,0,0],S=SIZE[LID[layer]][0]||1,z=(a,b,c,e,L)=>w.quad(a,b,c,e,tint,id,[0,0,L/S,t/S],F);
  z(P(f,u0,v1,t),P(f,u1,v1,t),P(f,u1,v1,0),P(f,u0,v1,0),u1-u0);z(P(f,u0,v0,0),P(f,u1,v0,0),P(f,u1,v0,t),P(f,u0,v0,t),u1-u0);w.quad(P(f,u0,v0,0),P(f,u0,v0,t),P(f,u0,v1,t),P(f,u0,v1,0),tint,id,[0,0,t/S,(v1-v0)/S],F);w.quad(P(f,u1,v0,t),P(f,u1,v0,0),P(f,u1,v1,0),P(f,u1,v1,t),tint,id,[0,0,t/S,(v1-v0)/S],F)}
 pslab(f,u0,u1,v0,v1,t,layer,tint){this.pane(this.d,f,u0,u1,v0,v1,t,layer,tint);const id=[LID.trim,0,0,0];this.d.quad(P(f,u0,v0,0),P(f,u0,v0,t),P(f,u0,v1,t),P(f,u0,v1,0),tint,id,[0,0,.05,1]);this.d.quad(P(f,u1,v0,t),P(f,u1,v0,0),P(f,u1,v1,0),P(f,u1,v1,t),tint,id,[0,0,.05,1])}
 // box in facade space
 fbox(f,u0,u1,v0,v1,n0,n1,layer,tint,w=this.d,faces='fblrt',F){const A=P(f,u0,v0,n0),B=P(f,u1,v1,n1);w.box(Math.min(A[0],B[0]),v0,Math.min(A[2],B[2]),Math.max(A[0],B[0]),v1,Math.max(A[2],B[2]),layer,tint,faces,F)}
 fcol(f,u0,u1,v0,v1,n0,n1,s,t,e){const A=P(f,u0,v0,n0),B=P(f,u1,v1,n1);this.col(Math.min(A[0],B[0]),v0,Math.min(A[2],B[2]),Math.max(A[0],B[0]),v1,Math.max(A[2],B[2]),s,t,e)}
 // distance facade: nU x nV window grid in one quad
 grid(f,u0,u1,v0,v1,nU,nV,wf,hf,layer,tint){this.s.quad(P(f,u0,v0,0),P(f,u1,v0,0),P(f,u1,v1,0),P(f,u0,v1,0),tint,[GRID,this.rv()*255|0,Math.min(255,wf*255),Math.min(255,hf*255)],[0,0,nU,nV],[0,0,0,LID[layer]])}
 plain(f,v0,v1,layer,tint){this.q(this.s,f,0,f.L,v0,v1,0,layer,tint)}
 // floors of evenly spaced windows. r:{n,w,h,sill,layer,lintel,arch,shut,pair,skip(i,j),casing}
 floors(f,v0,fh,nf,st,r){const L=f.L,n=r.n??Math.max(1,Math.round((L-1)/(r.pitch||2.6))),b=L/n,sill=r.sill??fh*.25,ops=[];const seedR=this.r;
  if(this.detail){for(let j=0;j<nf;j++)for(let i=0;i<n;i++){if(r.skip&&r.skip(i,j))continue;const c=b*(i+.5),y=v0+j*fh+sill,k=r.pair?2:1;for(let q=0;q<k;q++){const cc=c+(r.pair?(q-.5)*(r.w+.14):0);ops.push({u0:cc-r.w/2,u1:cc+r.w/2,v0:y,v1:y+r.h,t:'win',layer:r.layer,lintel:r.lintel,arch:r.arch&&(r.archTop?j===nf-1:true)?r.arch:0,shut:r.shut,casing:r.casing,sill:r.sills,tint:r.tint})}}this.wall(f,v0,v0+nf*fh,st,ops)}
  else{this.plainGrid(f,v0,fh,nf,st,r,n)}}
 plainGrid(f,v0,fh,nf,st,r,n){const h=nf*fh,sh=(r.sill??fh*.25)-fh*.25;const wf=(r.pair?r.w*2+.14:r.w)/(f.L/n);if(Math.abs(sh)<.05)this.grid(f,0,f.L,v0,v0+h,n,nf,wf,r.h/fh,st.layer,st.tint);else{this.grid(f,0,f.L,v0+Math.max(0,sh),v0+h,n,nf-(Math.max(0,sh)/fh),wf,r.h/fh,st.layer,st.tint);if(sh>0)this.q(this.s,f,0,f.L,v0,v0+sh,0,st.layer,st.tint)}}
 mass(x0,z0,x1,z1,v0,v1,st,sides='fblr'){for(const s of sides){const f=f3(this,s,x0,z0,x1,z1);if(this.detail)this.wall(f,v0,v1,st);else this.plain(f,v0,v1,st.layer,st.tint)}}
 foundation(x0,z0,x1,z1,layer='concrete',tint=0x9a9284,dep=1.6){dep=Math.max(dep,(this.dep||0)+.4);this.a.box(x0,-dep,z0,x1,0,z1,layer,tint,'fblr')}
 flatRoof(x0,z0,x1,z1,y,par,st,o={}){const a=this.a,t=.22,cap=o.cap??mul(st.trim??0xc9bfa6,.95);a.box(x0+t,y-.02,z0+t,x1-t,y,z1-t,'tar',o.roof??0x8a8278,'t');if(par>.05){const w=st.tint,L=st.layer;for(const[A,B,C,D,fs]of[[x0,z1-t,x1,z1,'b'],[x0,z0,x1,z0+t,'f'],[x0,z0+t,x0+t,z1-t,'r'],[x1-t,z0+t,x1,z1-t,'l']])a.box(A,y,B,C,y+par,D,L,mul(w,.8),fs);
   const e=.05;for(const[A,B,C,D]of[[x0-e,z1-t-e,x1+e,z1+e],[x0-e,z0-e,x1+e,z0+t+e],[x0-e,z0+t+e,x0+t+e,z1-t-e],[x1-t-e,z0+t+e,x1+e,z1-t-e]])a.box(A,y+par,B,C,y+par+.1,D,'stone',cap,'fblrtd')}
  if(par>.3){this.col(x0,y,z1-t,x1,y+par,z1);this.col(x0,y,z0,x1,y+par,z0+t);this.col(x0,y,z0,x0+t,y+par,z1);this.col(x1-t,y,z0,x1,y+par,z1)}}
 cornice(f,v,h=.9,out=.5,tint=0xd8cbb0,both=true){const w=both?this.a:this.d;this.fbox(f,-.02,f.L+.02,v,v+h,.002,out*.7,'cornice',tint,w,'fblrd');this.fbox(f,-.12,f.L+.12,v+h,v+h+.14,.002,out,'trim',tint,w,'fblrtd')}
 band(f,v,h,out,tint,layer='stone',both=false){this.fbox(f,-out*.5,f.L+out*.5,v,v+h,.002,out,layer,tint,both?this.a:this.d,'fblrtd')}
 // roofs ------------------------------------------------------------
 gable(x0,z0,x1,z1,y,h,axis,ov,layer,tint,st,o={}){const w=this.a,M=axis==='z'?p=>p:([a,b,c])=>[c,b,-a];let a0=x0,a1=x1,b0=z0,b1=z1;if(axis==='x'){a0=-z1;a1=-z0;b0=x0;b1=x1}const m=(a0+a1)/2,s=h/((a1-a0)/2),ye=y-s*ov,yr=y+h,e0=a0-ov,e1=a1+ov,g0=b0-(o.rake??ov),g1=b1+(o.rake??ov),t=.14;const pl=(pts,c,l)=>w.poly(pts.map(M),c,l);
  pl([[e0,ye,g0],[e0,ye,g1],[m,yr,g1],[m,yr,g0]],tint,layer);pl([[e1,ye,g1],[e1,ye,g0],[m,yr,g0],[m,yr,g1]],tint,layer);
  const T=o.trim??st.trim??0xe8dfc8,D=this.detail?this.d:this.s;const pd=(p,c,l)=>D.poly(p.map(M),c,l);const u=mul(T,.55);
  if(this.detail){pd([[e0,ye-t,g1],[e0,ye-t,g0],[m,yr-t,g0],[m,yr-t,g1]],u,'plankh');pd([[e1,ye-t,g0],[e1,ye-t,g1],[m,yr-t,g1],[m,yr-t,g0]],u,'plankh')}
  pd([[e0,ye-t,g1],[m,yr-t,g1],[m,yr,g1],[e0,ye,g1]],T,'trim');pd([[m,yr-t,g1],[e1,ye-t,g1],[e1,ye,g1],[m,yr,g1]],T,'trim');pd([[m,yr-t,g0],[e0,ye-t,g0],[e0,ye,g0],[m,yr,g0]],T,'trim');pd([[e1,ye-t,g0],[m,yr-t,g0],[m,yr,g0],[e1,ye,g0]],T,'trim');
  pd([[e0,ye-t,g0],[e0,ye-t,g1],[e0,ye,g1],[e0,ye,g0]],T,'trim');pd([[e1,ye-t,g1],[e1,ye-t,g0],[e1,ye,g0],[e1,ye,g1]],T,'trim');
  if(!o.open){pl([[a0,y,b1],[a1,y,b1],[m,yr-.02,b1]],st.tint,o.gl||st.layer);pl([[a1,y,b0],[a0,y,b0],[m,yr-.02,b0]],st.tint,o.gl||st.layer)}
  if(this.first&&!o.nocol)for(let i=0;i<3;i++){const q=(i+.5)/3,hw=(a1-a0)/2*(1-q)+.25;const c0=m-hw,c1=m+hw;if(axis==='z')this.col(c0,y+h*i/3,b0,c1,y+h*(i+1)/3,b1,'wood','roof');else this.col(b0,y+h*i/3,-c1,b1,y+h*(i+1)/3,-c0,'wood','roof')}}
 hip(x0,z0,x1,z1,y,h,ov,layer,tint,trim=0xe8dfc8){const w=this.a,X0=x0-ov,X1=x1+ov,Z0=z0-ov,Z1=z1+ov,W=X1-X0,D=Z1-Z0,i=Math.min(W,D)/2,yy=y+h,cx=(X0+X1)/2,cz=(Z0+Z1)/2;const A=W>D?[X0+i,yy,cz]:[cx,yy,Z0+i],B=W>D?[X1-i,yy,cz]:[cx,yy,Z1-i];const a=[X0,y,Z1],b=[X1,y,Z1],c=[X1,y,Z0],d=[X0,y,Z0];
  const P2=(p)=>w.poly(p.filter((q,i,s)=>i===0||Math.hypot(q[0]-s[i-1][0],q[2]-s[i-1][2])>.01),tint,layer);if(W>D){P2([a,b,B,A]);P2([c,d,A,B]);w.poly([b,c,B],tint,layer);w.poly([d,a,A],tint,layer)}else{w.poly([a,b,B],tint,layer);w.poly([c,d,A],tint,layer);P2([b,c,A,B]);P2([d,a,B,A])}
  w.box(X0,y-.16,Z0,X1,y,Z1,'trim',trim,'fblrd');if(this.first)for(let q=0;q<2;q++){const s=i*(q+.5)/2;this.col(X0+s,y+h*q/2,Z0+s,X1-s,y+h*(q+1)/2,Z1-s,'wood','roof')}}
 shed(x0,z0,x1,z1,yb,yf,layer,tint,o={}){ // slopes down toward +z
  const w=this.a,t=.1;w.poly([[x0,yf,z1],[x1,yf,z1],[x1,yb,z0],[x0,yb,z0]],tint,layer,o.F);w.poly([[x0,yb-t,z0],[x1,yb-t,z0],[x1,yf-t,z1],[x0,yf-t,z1]],mul(o.under??0x8d7a62,.6),'plankh');const T=o.trim??0xb8ab92;w.poly([[x0,yf-t,z1],[x1,yf-t,z1],[x1,yf,z1],[x0,yf,z1]],T,'trim');w.poly([[x1,yf-t,z1],[x1,yb-t,z0],[x1,yb,z0],[x1,yf,z1]],T,'trim');w.poly([[x0,yb-t,z0],[x0,yf-t,z1],[x0,yf,z1],[x0,yb,z0]],T,'trim')}
 chimney(x,z,y,h,w=.6,tint=0x8a4a38){this.a.box(x-w/2,y,z-w/2,x+w/2,y+h,z+w/2,'brick',tint,'fblr');this.a.box(x-w/2-.06,y+h,z-w/2-.06,x+w/2+.06,y+h+.14,z+w/2+.06,'stone',0x9a9284,'fblrtd');this.d.cyl(x,y+h+.14,z,.13,.11,.3,7,'rust',0xffffff)}
 stove(x,z,y,h){this.d.cyl(x,y,z,.08,.08,h,7,'rust',0xffffff,'');this.d.cyl(x,y+h,z,.17,.02,.16,7,'rust',0xffffff,'')}
 // trims ------------------------------------------------------------
 post(x,z,y0,y1,t,tint,layer='trim',w=this.d){w.box(x-t/2,y0,z-t/2,x+t/2,y1,z+t/2,layer,tint,'fblr')}
 column(x,z,y0,y1,r,tint,w=this.d){const h=y1-y0;w.box(x-r*1.35,y0,z-r*1.35,x+r*1.35,y0+r*.5,z+r*1.35,'stone',tint);w.cyl(x,y0+r*.5,z,r*1.02,r*.84,h-r*1.1,12,'stone',tint,'');w.cyl(x,y1-r*.6,z,r*.86,r*1.25,r*.3,12,'stone',tint,'');w.box(x-r*1.35,y1-r*.3,z-r*1.35,x+r*1.35,y1,z+r*1.35,'stone',tint,'fblrd');this.colcyl(x,y0,z,r,h,'rock')}
 steps(x0,x1,z,y,n,tint=0xaaa294,layer='concrete',run=.3){const h=y/n;for(let i=0;i<n;i++){this.a.box(x0,-.5,z,x1,y-h*i-.0,z+run*(i+1),layer,tint,'flrt');this.col(x0,-.5,z+run*i,x1,y-h*i,z+run*(i+1),'concrete','step')}}
 rail(x0,z0,x1,z1,y,h,tint,bal=true){const d=this.d;d.beam([x0,y+h,z0],[x1,y+h,z1],.07,'trim',tint);d.beam([x0,y+.12,z0],[x1,y+.12,z1],.05,'trim',tint);if(bal){const L=Math.hypot(x1-x0,z1-z0),n=Math.min(40,Math.round(L/.16));for(let i=1;i<n;i++){const t=i/n;const x=x0+(x1-x0)*t,z=z0+(z1-z0)*t;d.beam([x,y+.12,z],[x,y+h,z],.035,'trim',tint)}}const pad=.05;this.col(Math.min(x0,x1)-pad,y,Math.min(z0,z1)-pad,Math.max(x0,x1)+pad,y+h,Math.max(z0,z1)+pad,'wood','rail')}
 awning(f,u0,u1,v,out,drop,tint,striped=true){const l=striped?'awning':'canvas',F=[0,0,0,205],n=(u1-u0)/1,id=[LID[l],0,0,0],w=this.a;const T=this.detail?w:this.s;T.quad(P(f,u0,v-drop,out),P(f,u1,v-drop,out),P(f,u1,v,.03),P(f,u0,v,.03),tint,id,[0,0,n,1]);T.quad(P(f,u1,v-drop,out),P(f,u0,v-drop,out),P(f,u0,v,.03),P(f,u1,v,.03),mul(tint,.6),id,[0,0,n,1]);
  const vh=.24;T.quad(P(f,u0,v-drop-vh,out+.01),P(f,u1,v-drop-vh,out+.01),P(f,u1,v-drop,out+.01),P(f,u0,v-drop,out+.01),tint,id,[0,0,n,.3],[0,0,0,212]);T.quad(P(f,u1,v-drop-vh,out),P(f,u0,v-drop-vh,out),P(f,u0,v-drop,out),P(f,u1,v-drop,out),mul(tint,.6),id,[0,0,n,.3],[0,0,0,212]);
  for(const u of[u0,u1]){this.d.beam(P(f,u,v-drop,out),P(f,u,v-drop,.02),.03,'metal',0x3a3a36)}}
 // signs ------------------------------------------------------------
 sboard(f,u,v,w,h,o,t=.08,em=0,both=true,blink=0){const r=this.signs.get({w,h,...o});const W=both?this.a:this.d,F=em?[em,blink,0,0]:null;W.sign(P(f,u-w/2,v,t+.004),P(f,u+w/2,v,t+.004),P(f,u+w/2,v+h,t+.004),P(f,u-w/2,v+h,t+.004),r,F);const b=o.edge??0x2b241b;this.fbox(f,u-w/2,u+w/2,v,v+h,.004,t,'trim',b,this.d,f.s==='f'?'lrtd':f.s==='b'?'lrtd':'fbtd')}
 blade(f,u,v,w,h,o,em=0,out=.35){const r=this.signs.get({w,h,...o}),F=em?[em,0,0,0]:null,t=.07;const A=(n,y,s)=>P(f,u+s*t,y,n);this.a.sign(A(out,v,-1),A(out+w,v,-1),A(out+w,v+h,-1),A(out,v+h,-1).map(x=>x),r,F);this.a.sign(A(out+w,v,1),A(out,v,1),A(out,v+h,1),A(out+w,v+h,1),r,F);
  this.fbox(f,u-t+.004,u+t-.004,v,v+h,out,out+w,'trim',0x2b241b,this.d,'fblrtd');for(const y of h>2?[v+.3,v+h-.3]:[v+h*.85])this.d.beam(P(f,u,y,0),P(f,u,y,out+.02),.05,'metal',0x2a2a28)}
 ghost(f,u,v,w,h,o,brick='brick',base=0x9a4a36){const r=this.signs.get({w,h,style:'ghost',den:34,...o});this.a.quad(P(f,u-w/2,v,.012),P(f,u+w/2,v,.012),P(f,u+w/2,v+h,.012),P(f,u-w/2,v+h,.012),base,[250,LID[brick]+1,0,0],r)}
 // light on the ground / walls
 pool(x,z,r,c=0xffc070,s=200,y=.03){const vs=this.l.quad([x-r,y,z+r],[x+r,y,z+r],[x+r,y,z-r],[x-r,y,z-r],c,[0,0,0,0],[0,0,1,1],[s,0,0,0]);return vs}
 spill(f,u0,u1,len,s=130,y=.03,c=0xffb868){const e=(u1-u0)*.2;this.l.quad(P(f,u1+e,y,.05),P(f,u0-e,y,.05),P(f,u0-e,y,len),P(f,u1+e,y,len),c,[0,0,0,0],[0,0,1,1],[s,1,0,0])}
 lampAt(x,y,z,o={}){const p=this.W(x,y,z);this.lamps.push({x:p.x,y:p.y,z:p.z,c:o.c||0xffc27a,i:o.i||1,r:o.r||14})}
 barnLight(f,u,v,out=.7){this.d.beam(P(f,u,v,0),P(f,u,v+.25,out*.6),.03,'metal',0x26302a,4);this.d.beam(P(f,u,v+.25,out*.6),P(f,u,v+.05,out),.03,'metal',0x26302a,4);const p=P(f,u,v-.06,out);this.d.cyl(p[0],v-.08,p[2],.2,.05,.14,9,'metal',0x2c4437,'');this.d.ball(p[0],v-.08,p[2],.06,'plaster',0xffe2ae,[255,0,0,0],6,4)}
 // shopfront between u0..u1: display windows, recessed door, transom, bulkhead
 shopfront(f,u0,u1,h,st,o={}){const w=u1-u0,t=o.tint??TRIM[4],ch=Math.min(h-.55,3.3),dw=1.05,r=this.rv,uc=o.doorU??(u0+w*(o.off??.5)),bh=.55,R=this.r,GL=[0,1].map(i=>R.chance(.55)||(o.glassText&&i)?this.signs.get({w:1.7,h:.44,den:110,style:'cut',text:(i&&o.glassText)||R.pick(['OPEN','BARGAINS','CASH ONLY','EST. 1909','SERVICE','5¢ & UP','N.R.A. MEMBER','NO CREDIT']),fg:R.pick(['#e2c06a','#f2ead2','#c9402c'])}):null);let gi=0;if(!this.detail){const S=this.s;this.q(S,f,u0,u1,ch,h,0,st.layer,st.tint);const z=(a,b)=>{if(b-a<.3)return;this.q(S,f,a,b,0,bh,0,'trim',t);this.pane(S,f,a,b,bh,ch,0,'shop',t)};z(u0,uc-dw*.75);z(uc+dw*.75,u1);this.pane(S,f,uc-dw*.75,uc+dw*.75,0,ch,0,'door',t);return}
  const d=this.d,al=.95,a=uc-dw*.95,b=uc+dw*.95,ia=uc-dw/2,ib=uc+dw/2,dp=.12;this.q(d,f,u0,u1,ch,h,0,st.layer,st.tint);
  const win=(x0,x1)=>{if(x1-x0<.35){this.q(d,f,x0,x1,0,ch,-dp,'trim',t);return}this.q(d,f,x0,x1,0,bh,-dp+.05,'trim',t);this.q(d,f,x0+.12,x1-.12,.1,bh-.1,-dp+.075,'trim',mul(t,.8));const vs=this.pane(d,f,x0,x1,bh,ch,-dp,'shop',t);this.win(f,{u0:x0,u1:x1,v0:bh,v1:ch},-dp,vs,0);this.slab({...f,o:P(f,0,0,-dp).filter((_,i)=>i!==1)},x0,x1,bh-.03,bh+.04,.1,'trim',mul(t,1.1));const g=GL[gi++],gw=Math.min(1.7,(x1-x0)*.7),gm=(x0+x1)/2,gh=gw*.26;if(g)this.d.sign(P(f,gm-gw/2,bh+1.35,-dp+.012),P(f,gm+gw/2,bh+1.35,-dp+.012),P(f,gm+gw/2,bh+1.35+gh,-dp+.012),P(f,gm-gw/2,bh+1.35+gh,-dp+.012),g)};
  win(u0,a);win(b,u1);
  // alcove
  d.quad(P(f,a,0,-dp),P(f,ia,0,-al),P(f,ia,ch,-al),P(f,a,ch,-dp),t,[LID.shop,r()*255|0,9,ch*10],[0,0,1,1]);d.quad(P(f,ib,0,-al),P(f,b,0,-dp),P(f,b,ch,-dp),P(f,ib,ch,-al),t,[LID.shop,r()*255|0,9,ch*10],[0,0,1,1]);
  this.pane(d,f,ia,ib,0,2.25,-al,'door',t);this.pane(d,f,ia,ib,2.25,ch,-al,'sash2',t);d.poly([P(f,a,.01,-dp),P(f,b,.01,-dp),P(f,ib,.01,-al),P(f,ia,.01,-al)],0xc9c2b0,'tilew');d.poly([P(f,a,ch,-dp),P(f,ia,ch,-al),P(f,ib,ch,-al),P(f,b,ch,-dp)],0x8a8272,'plankh');d.quad(P(f,u0,ch,-dp),P(f,u1,ch,-dp),P(f,u1,ch,0),P(f,u0,ch,0),mul(t,.6),[LID.trim,0,0,0],[0,0,w,.1]);
  for(const x of[u0,u1-.18])this.fbox(f,x,x+.18,0,ch,-dp,.04,'trim',mul(t,1.05));this.spill(f,u0+.3,u1-.3,3.2)}
 // Fire escape you can really climb: a stair from the alley to the first landing, zig-zag flights, and a last flight over the parapet.
 // u = middle, v0 = first landing height, fh = storey, n = landings, top = height to arrive at (parapet top)
 fireEscape(f,u,v0,fh,n,tint=0x2a2623,top=null){const d=this.d,w=5.6,o=1.5,s0=u-w/2,s1=u+w/2,T=tint;const flight=(ya,yb,dir,na,nb)=>{const L=3.5,ua=u-dir*L/2,N=Math.max(4,Math.ceil((yb-ya)/.34)),r=(yb-ya)/N,st=L/N;
   for(const e of[na,nb])d.beam(P(f,ua,ya,e),P(f,ua+dir*L,yb,e),.07,'metal',T);d.beam(P(f,ua,ya+.95,nb),P(f,ua+dir*L,yb+.95,nb),.035,'metal',T);
   for(let i=0;i<N;i++){const a=ua+dir*st*i,b=ua+dir*st*(i+1),y=ya+r*(i+1);d.box(...bx(P(f,a,y-.04,na),P(f,b,y,nb)),'metal',T,'fblrtd');this.fcol(f,Math.min(a,b),Math.max(a,b),y-.12,y,na,nb,'metal','step')}};
  const deck=(y,a,b)=>{d.box(...bx(P(f,a,y-.06,.02),P(f,b,y,o)),'metal',T,'fblrtd');this.s.box(...bx(P(f,a,y-.06,.02),P(f,b,y,o)),'metal',T,'fblrtd');this.fcol(f,a,b,y-.12,y,.0,o,'metal','floor');for(const h of[.5,1]){d.beam(P(f,a,y+h,o),P(f,b,y+h,o),.035,'metal',T)}for(let x=a;x<=b+.01;x+=.7)d.beam(P(f,x,y,o),P(f,x,y+1,o),.028,'metal',T);this.fcol(f,a,b,y,y+1,o-.04,o+.04,'metal','rail',{noBullets:true})};
  // every landing is two end decks joined by a strip against the wall, leaving a well for the stair on the outer side
  for(let j=0;j<n;j++){const y=v0+j*fh;deck(y,s0,s1);for(const e of[s0,s1])d.beam(P(f,e,y,.05),P(f,e,y-.9,.05),.04,'metal',T),d.beam(P(f,e,y-.05,o-.05),P(f,e,y-.9,.05),.045,'metal',T)}
  return{flight,s0,s1,o}}
 drain(f,u,v1,tint=0x4a463e){this.d.beam(P(f,u,.05,.08),P(f,u,v1,.08),.1,'metal',tint,5)}
 meter(f,u){this.fbox(f,u,u+.3,1.3,1.75,.0,.12,'metal',0x5a5e5a);this.d.beam(P(f,u+.15,1.75,.05),P(f,u+.15,4.2,.05),.04,'metal',0x4a4a44)}
 // small props --------------------------------------------------------
 barrel(x,z,tint=0x8a6a48,y=0,metal){return this.brk(5,'wood','barrel',()=>this.model(metal?['props/oil_drum']:['props/barrel'],x,y,z,x*7,()=>this._barrel(x,z,tint,y,metal)))}
 _barrel(x,z,tint=0x8a6a48,y=0,metal){this.d.cyl(x,y,z,.27,.31,.45,10,metal?'metal':'board',tint,'');this.d.cyl(x,y+.45,z,.31,.27,.45,10,metal?'metal':'board',tint,'t');for(const h of[.18,.7])this.d.cyl(x,y+h,z,.305,.305,.05,10,'rust',0xffffff,'');this.colcyl(x,y,z,.3,.9,metal?'metal':'wood','prop')}
 crate(x,z,s=.6,y=0,tint=0xa8906a){return this.brk(4,'wood','crate',()=>this.model(['props/crate'],x,y,z,s*20,()=>this._crate(x,z,s,y,tint)))}
 _crate(x,z,s=.6,y=0,tint=0xa8906a){this.d.box(x-s/2,y,z-s/2,x+s/2,y+s*.8,z+s/2,'plankh',tint);this.col(x-s/2,y,z-s/2,x+s/2,y+s*.8,z+s/2,'wood','prop')}
 sacks(x,z,w=1.2,h=.9,d=.7,y=0){return this.brk(5,'cloth','sacks',()=>this._sacks(x,z,w,h,d,y))}
 _sacks(x,z,w=1.2,h=.9,d=.7,y=0){this.d.box(x-w/2,y,z-d/2,x+w/2,y+h,z+d/2,'sacks',0xcbbb96);this.col(x-w/2,y,z-d/2,x+w/2,y+h,z+d/2,'wood','prop')}
 bench(x,z,hd=0,tint=0x6a5238){return this.brk(4,'wood','bench',()=>this.model(['props/bench'],x,0,z,hd?1.5708:0,()=>this._bench(x,z,hd,tint)))}
 _bench(x,z,hd=0,tint=0x6a5238){const d=this.d,w=.8,Q=(a,b,c,e,g,h)=>{const F=hd?'z':'x';if(F==='x')d.box(x+a,b,z+c,x+e,g,z+h,'plankh',tint,'fblrtd');else d.box(x+c,b,z-e,x+h,g,z-a,'plankh',tint,'fblrtd')};Q(-w,.42,-.2,w,.47,.2);Q(-w,.6,-.24,w,.9,-.2);Q(-w+.1,0,-.2,-w+.16,.6,.18);Q(w-.16,0,-.2,w-.1,.6,.18);this.col(x-(hd?.22:w),0,z-(hd?w:.22),x+(hd?.22:w),.47,z+(hd?w:.22),'wood','prop')}
 hydrant(x,z){return this.brk(7,'metal','hydrant',()=>this.model(['props/fire_hydrant','props/hydrant'],x,0,z,0,()=>this._hydrant(x,z)))}
 _hydrant(x,z){const d=this.d,t=0xa8261c;d.cyl(x,0,z,.13,.12,.5,8,'metal',t,'');d.ball(x,.52,z,.14,'metal',t,null,8,4);d.beam([x-.22,.36,z],[x+.22,.36,z],.11,'metal',t,6);this.colcyl(x,0,z,.16,.65,'metal','prop')}
 mailbox(x,z){return this.brk(5,'metal','mailbox',()=>this.model(['props/mailbox'],x,0,z,0,()=>this._mailbox(x,z)))}
 _mailbox(x,z){this.d.box(x-.24,.2,z-.2,x+.24,1.05,z+.2,'metal',0x3a5230);this.d.cyl(x,1.05,z,.24,.05,.14,8,'metal',0x3a5230);for(const a of[-.2,.2])this.d.beam([x+a,0,z],[x+a,.2,z],.05,'metal',0x2a3a24);this.col(x-.24,0,z-.2,x+.24,1.15,z+.2,'metal','prop')}
 trash(x,z){return this.brk(2.5,'metal','trash',()=>this.model(['props/trash_can'],x,0,z,x*5,()=>this._trash(x,z)))}
 _trash(x,z){this.d.cyl(x,0,z,.24,.28,.75,9,'corr',0xb0b0a8,'');this.d.cyl(x,.75,z,.3,.08,.12,9,'metal',0x8a8a82);this.colcyl(x,0,z,.28,.85,'metal','prop')}
 fence(x0,z0,x1,z1,kind='picket',tint=0xe8e2d2,y=0){return this.brk(3.5,'wood','fence',()=>this._fence(x0,z0,x1,z1,kind,tint,y))}
 _fence(x0,z0,x1,z1,kind='picket',tint=0xe8e2d2,y=0){const d=this.d,L=Math.hypot(x1-x0,z1-z0),n=Math.max(1,Math.round(L/2.2)),dx=(x1-x0)/L,dz=(z1-z0)/L;for(let i=0;i<=n;i++){const t=i/n;this.post(x0+(x1-x0)*t,z0+(z1-z0)*t,y-.5,y+(kind==='board'?1.7:1.05),.1,tint,'board')}
  if(kind==='board'){d.quad([x0,y,z0],[x1,y,z1],[x1,y+1.7,z1],[x0,y+1.7,z0],tint,[LID.board,0,0,0],[0,0,L/2.4,.7]);d.quad([x1,y,z1],[x0,y,z0],[x0,y+1.7,z0],[x1,y+1.7,z1],tint,[LID.board,0,0,0],[0,0,L/2.4,.7])}
  else{for(const h of[.35,.8])d.beam([x0,y+h,z0],[x1,y+h,z1],.06,'board',tint);if(kind==='picket'){const m=Math.min(120,Math.round(L/.16));for(let i=0;i<m;i++){const t=(i+.5)/m,x=x0+(x1-x0)*t,z=z0+(z1-z0)*t;d.quad([x-dx*.04+dz*.035,y+.08,z-dz*.04-dx*.035],[x+dx*.04+dz*.035,y+.08,z+dz*.04-dx*.035],[x+dx*.04+dz*.035,y+1,z+dz*.04-dx*.035],[x-dx*.04+dz*.035,y+1,z-dz*.04-dx*.035],tint,[LID.trim,0,0,0],[0,0,.07,.8]);d.quad([x+dx*.04-dz*.035,y+.08,z+dz*.04+dx*.035],[x-dx*.04-dz*.035,y+.08,z-dz*.04+dx*.035],[x-dx*.04-dz*.035,y+1,z-dz*.04+dx*.035],[x+dx*.04-dz*.035,y+1,z+dz*.04+dx*.035],tint,[LID.trim,0,0,0],[0,0,.07,.8])}}}
  if(this.first){const p=this.W((x0+x1)/2,y+.5,(z0+z1)/2);this.cols.push({type:'box',pos:p,half:{x:L/2,y:kind==='board'?.85:.55,z:.05},heading:this.h+Math.atan2(-dz,dx),surface:'wood',tag:'fence',noBullets:kind!=='board',brk:this.bk})}}
 laundry(x0,z0,x1,z1,y=2){const d=this.d,r=this.r;for(const[x,z]of[[x0,z0],[x1,z1]]){this.post(x,z,-.4,y+.1,.1,0x7a6a56,'board');}d.beam([x0,y,z0],[x1,y,z1],.015,'canvas',0xd8d0b8,3);const L=Math.hypot(x1-x0,z1-z0);let t=.4;while(t<L-1){const w=r.range(.4,1.3),h=r.range(.5,1.2),a=t/L,b=Math.min(L-.2,t+w)/L,c=r.pick([0xf2ecdc,0xe8e0cc,0x8aa0b8,0xb8564a,0xd8c48a,0x5a6a8a,0xf4f0e4]);const A=[x0+(x1-x0)*a,y,z0+(z1-z0)*a],B=[x0+(x1-x0)*b,y,z0+(z1-z0)*b],lo=q=>[q[0],y-h,q[2]];
   for(const s of[0,1]){const[p,q]=s?[B,A]:[A,B];const vs=d.quad(lo(p),lo(q),q,p,c,[LID.canvas,0,0,0],[t*.3,0,t*.3+w/2,h/2],[0,0,0,206])}t+=w+r.range(.08,.5)}}
 pump(x,z,tint=0xb3261d,glow=true){return this.brk(6,'metal','pump',()=>this.model(['props/fuel_pump'],x,0,z,0,()=>this._pump(x,z,tint,glow)))}
 _pump(x,z,tint=0xb3261d,glow=true){const d=this.d,v0=d.n,i0=d.ni,g0=this.l.n;d.box(x-.32,0,z-.26,x+.32,.14,z+.26,'concrete',0xb0a898);d.cyl(x,.14,z,.24,.2,.16,10,'metal',0x222222,'');d.cyl(x,.3,z,.2,.18,1.25,10,'metal',tint,'');d.cyl(x,1.55,z,.23,.23,.07,10,'metal',0x2a2a28);d.cyl(x,1.62,z,.17,.17,.62,10,'tilew',0xc9a14a,'',[60,0,0,0]);for(let i=0;i<4;i++){const a=i*1.5708+.78;d.beam([x+Math.cos(a)*.19,1.62,z+Math.sin(a)*.19],[x+Math.cos(a)*.19,2.24,z+Math.sin(a)*.19],.025,'metal',0xb8b8b0)}d.cyl(x,2.24,z,.23,.14,.12,10,'metal',tint);d.ball(x,2.56,z,.2,'plaster',0xfff2d2,[190,0,0,0],10,7);for(const s of[-1,1]){const r=this.signs.get({w:.34,h:.34,style:'shield',text:'STAR',sub:'GAS',den:260});d.sign([x-.15*s,2.41,z+.17*s],[x+.15*s,2.41,z+.17*s],[x+.15*s,2.71,z+.17*s],[x-.15*s,2.71,z+.17*s],r,[160,0,0,0]);d.sign([x-.1*s,.95,z+.2*s],[x+.1*s,.95,z+.2*s],[x+.1*s,1.2,z+.2*s],[x-.1*s,1.2,z+.2*s],this.signs.get({w:.2,h:.25,style:'plate',text:'18¢|GAL.|TAX PAID',den:400}))}
  d.beam([x+.2,1.35,z],[x+.33,.9,z+.05],.045,'rubber' in LID?'rubber':'tar',0x222222,5);d.beam([x+.33,.9,z+.05],[x+.27,.35,z+.03],.045,'tar',0x222222,5);d.beam([x+.27,.35,z+.03],[x+.21,1.1,z+.1],.045,'tar',0x222222,5);this.s.box(x-.2,0,z-.2,x+.2,2.7,z+.2,'metal',tint);if(glow)this.pool(x,z,2.4,0xffd8a0,110);
  const w=this.W(x,0,z);this.props.push({type:'pump',x:w.x,y:w.y,z:w.z,h:this.h,id:this.bk.id});this.colcyl(x,0,z,.3,1.2,'metal','pump')}
 lamp(x,z,kind=0,s=1){return this.brk(9,'metal','lamp',()=>this.model(kind===1?['props/street_lamp_double']:['props/street_lamp'],x,0,z,0,()=>this._lamp(x,z,kind,s)))}
 _lamp(x,z,kind=0,s=1){const d=this.d,c=0x2c3a32,v0=d.n;const H=kind===2?4.6:3.9;d.cyl(x,0,z,.22,.15,.5,8,'metal',c,'');d.cyl(x,.5,z,.085,.06,H-.5,8,'metal',c,'');if(kind===1){for(const a of[-.55,.55]){d.beam([x,H-.35,z],[x+a,H-.15,z],.05,'metal',c);d.cyl(x+a,H-.15,z,.09,.12,.12,8,'metal',c);d.ball(x+a,H+.18,z,.23,'plaster',0xffe6b8,[255,2,0,0],10,7)}}
  d.cyl(x,H,z,.09,.15,.14,8,'metal',c);d.ball(x,H+.4,z,kind===1?.28:.27,'plaster',0xffe6b8,[255,2,0,0],10,8,1.15);d.cyl(x,H+.68,z,.1,.02,.14,8,'metal',c);const v1=d.n,g0=this.l.n;this.pool(x,z,7,0xffc27a,150);this.s.box(x-.06,0,z-.06,x+.06,H+.2,z+.06,'metal',c,'fblr');this.s.ball(x,H+.4,z,.27,'plaster',0xffe6b8,[255,0,0,0],5,3);const p=this.W(x,H+.4,z);this.lamps.push({x:p.x,y:p.y,z:p.z,c:0xffc27a,i:1,r:16,street:true,id:this.bk.id});this.colcyl(x,0,z,.14,H,'metal','lamp')}
 // telegraph pole; returns world wire attachment points
 pole(x,z,H=8.5,arms=2){const d=this.d;d.cyl(x,-.6,z,.17,.11,H+.6,7,'board',0x6a5642,'t');this.s.box(x-.1,0,z-.1,x+.1,H,z+.1,'board',0x5a4a38,'fblr');const out=[];for(let i=0;i<arms;i++){const y=H-.35-i*.6;d.box(x-1.1,y-.06,z+.08,x+1.1,y+.06,z+.18,'board',0x5e4c3a,'fblrtd');if(i===0)this.s.box(x-1.1,y-.06,z+.08,x+1.1,y+.06,z+.18,'board',0x5e4c3a,'fbt');for(const u of[-.98,-.62,.62,.98]){d.cyl(x+u,y+.06,z+.13,.035,.05,.13,6,'tilew',0x9ec4b8);out.push(this.W(x+u,y+.19,z+.13))}}this.colcyl(x,0,z,.17,H,'wood','pole');return out}
}
const bx=(a,b)=>[Math.min(a[0],b[0]),Math.min(a[1],b[1]),Math.min(a[2],b[2]),Math.max(a[0],b[0]),Math.max(a[1],b[1]),Math.max(a[2],b[2])];
export {bx};
