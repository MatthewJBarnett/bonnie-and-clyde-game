// Room layout for the small-town and countryside interiors: wall finishes that respect real openings, and a packer that never blocks a door.
// Everything is in building-local space: centre of the inner box at 0,0, +z towards the front door, y=0 on the floor.
import {C,mul} from './kit.js';
const EPS=1e-3,hyp=Math.hypot;
// side frame: origin on the wall, +z of the frame points into the room, u runs along the wall in building axes
const SIDE={b:{h:0},f:{h:Math.PI},l:{h:Math.PI/2},r:{h:-Math.PI/2}};
export class Room{
 // R: {w,d,h,openings:[{kind,side,x,z,width,height,sill}],loc,name}
 constructor(k,R,o={}){this.k=k;this.R=R;this.loc=o.loc??R.loc??'';this.x0=o.x0??-R.w/2;this.x1=o.x1??R.w/2;this.z0=o.z0??-R.d/2;this.z1=o.z1??R.d/2;this.h=o.h??R.h;this.used=o.used||[];this.open=o.open||(R.openings||[]).map(q=>({side:q.side,door:q.kind==='door',garage:q.width>2.4,u:q.side==='f'||q.side==='b'?q.x:q.z,w:q.width,h:q.height,s:q.sill||0}));this.skip=0;
  if(!o.used)for(const q of this.open)if(q.door)this.keep(q.side,q.u,q.w+.5,q.garage?2.2:1.5)}
 get w(){return this.x1-this.x0}get d(){return this.z1-this.z0}get cx(){return(this.x0+this.x1)/2}get cz(){return(this.z0+this.z1)/2}
 len(s){return s==='f'||s==='b'?this.w:this.d}mid(s){return s==='f'||s==='b'?this.cx:this.cz}
 lo(s){return s==='f'||s==='b'?this.x0:this.z0}hi(s){return s==='f'||s==='b'?this.x1:this.z1}
 base(s){return s==='b'?this.z0:s==='f'?this.z1:s==='l'?this.x0:this.x1}
 // building coordinates of a point u along a wall, n metres into the room
 pt(s,u,n=0){return s==='b'?[u,this.z0+n]:s==='f'?[u,this.z1-n]:s==='l'?[this.x0+n,u]:[this.x1-n,u]}
 on(s,u,n,fn,y=0){const[x,z]=this.pt(s,u,n);this.k.at(x,y,z,SIDE[s].h,fn);return this}
 // openings that belong to this room's stretch of an outer wall
 ops(s){const onWall=Math.abs(this.base(s)-(s==='b'?-this.R.d/2:s==='f'?this.R.d/2:s==='l'?-this.R.w/2:this.R.w/2))<.05;return this.open.filter(q=>q.side===s&&(q.at===undefined?onWall:Math.abs(q.at-this.base(s))<.12)&&q.u>this.lo(s)-.1&&q.u<this.hi(s)+.1)}
 keep(s,u,w,n){const a=this.pt(s,u-w/2,-.3),b=this.pt(s,u+w/2,n);this.block(a[0],a[1],b[0],b[1],'keep')}
 block(x0,z0,x1,z1,t='item'){this.used.push([Math.min(x0,x1),Math.min(z0,z1),Math.max(x0,x1),Math.max(z0,z1),t]);return this}
 clear(a,b,c,d,pad=0){for(const q of this.used)if(a<q[2]+pad-EPS&&c>q[0]-pad+EPS&&b<q[3]+pad-EPS&&d>q[1]-pad+EPS)return false;return true}
 // put an object w wide and d deep against a wall. o.at preferred u, o.tall keeps windows free, o.gap distance from the wall, o.front clear depth to leave
 put(s,w,d,fn,o={}){const L0=this.lo(s)+w/2+.03,L1=this.hi(s)-w/2-.03;if(L1<L0){this.skip++;return null}const want=Math.min(L1,Math.max(L0,o.at??this.mid(s))),win=o.tall?this.ops(s).filter(q=>!q.door):[],gap=o.gap??.02,f=o.front??0;
  for(let i=0;i<220;i++){const u=want+(i&1?1:-1)*Math.ceil(i/2)*.1;if(u<L0-EPS||u>L1+EPS)continue;if(win.some(q=>u-w/2<q.u+q.w/2+.08&&u+w/2>q.u-q.w/2-.08))continue;const a=this.pt(s,u-w/2,gap),b=this.pt(s,u+w/2,gap+d),x0=Math.min(a[0],b[0]),x1=Math.max(a[0],b[0]),z0=Math.min(a[1],b[1]),z1=Math.max(a[1],b[1]);
   if(z0<this.z0-EPS||z1>this.z1+EPS||x0<this.x0-EPS||x1>this.x1+EPS||!this.clear(x0,z0,x1,z1))continue;if(f){const c=this.pt(s,u-w/2+.1,gap+d),e=this.pt(s,u+w/2-.1,gap+d+f);if(this.used.some(q=>q[4]==='item'&&Math.min(c[0],e[0])<q[2]&&Math.max(c[0],e[0])>q[0]&&Math.min(c[1],e[1])<q[3]&&Math.max(c[1],e[1])>q[1]))continue}
   this.block(x0,z0,x1,z1);if(f){const c=this.pt(s,u-w/2,gap+d),e=this.pt(s,u+w/2,gap+d+f);this.block(c[0],c[1],e[0],e[1],'keep')}
   this.on(s,u,gap+d/2,fn);return{u,side:s,at:this.pt(s,u,gap+d/2),front:this.pt(s,u,gap+d+.45)}}
  this.skip++;return null}
 // tries several walls in order
 any(sides,w,d,fn,o){for(const s of sides){const r=this.put(s,w,d,fn,o);if(r){return r}}this.skip-=sides.length-1;return null}
 // free-standing object; nudges outwards until it fits
 mid_(x,z,w,d,fn,h=0,o={}){const sw=Math.abs(Math.sin(h))>.7?d:w,sd=Math.abs(Math.sin(h))>.7?w:d,pad=o.pad??.35;for(let r=0;r<9;r++)for(let i=0;i<(r?10:1);i++){const a=i*.628,X=x+Math.sin(a)*r*.25,Z=z+Math.cos(a)*r*.25;if(X-sw/2<this.x0+.05||X+sw/2>this.x1-.05||Z-sd/2<this.z0+.05||Z+sd/2>this.z1-.05||!this.clear(X-sw/2,Z-sd/2,X+sw/2,Z+sd/2,pad))continue;this.block(X-sw/2,Z-sd/2,X+sw/2,Z+sd/2);this.k.at(X,0,Z,h,fn);return{at:[X,Z]}}this.skip++;return null}
 // something hung on a wall: needs a stretch free of windows and doors at that height
 hang(s,w,y,hh,fn,o={}){const L0=this.lo(s)+w/2+.08,L1=this.hi(s)-w/2-.08;if(L1<L0)return null;const want=Math.min(L1,Math.max(L0,o.at??this.mid(s)));this.hung||=[];for(let i=0;i<220;i++){const u=want+(i&1?1:-1)*Math.ceil(i/2)*.1;if(u<L0||u>L1)continue;if(this.ops(s).some(q=>Math.abs(u-q.u)<(w+q.w)/2+.12&&q.s<y+hh+.05&&q.s+q.h>y-.05))continue;if(this.hung.some(q=>q[0]===s&&Math.abs(u-q[1])<(w+q[2])/2+.06&&y<q[4]&&y+hh>q[3]))continue;this.hung.push([s,u,w,y,y+hh]);this.on(s,u,o.n??.03,fn,y);return{u,side:s}}return null}
 // ---- finishes
 // o:{wall:[key,col], dado:[key,col,height], base:col, rail:col, crown:col, floor:[key,col], ceil:[key,col], boards:true, worn}
 finish(o){const k=this.k,H=this.h;if(o.floor){const[a,c]=o.floor;if(o.boards){const n=Math.max(1,Math.round(this.w/.42)),q=this.w/n;for(let i=0;i<n;i++)k.quad(a,mul(c,.86+.26*k.r()),[this.x0+i*q,.012,this.z1],[this.x0+(i+1)*q-.008,.012,this.z1],[this.x0+(i+1)*q-.008,.012,this.z0],[this.x0+i*q,.012,this.z0]);k.quad(a,0x1c140e,[this.x0,.008,this.z1],[this.x1,.008,this.z1],[this.x1,.008,this.z0],[this.x0,.008,this.z0])}else k.quad(a,c,[this.x0,.012,this.z1],[this.x1,.012,this.z1],[this.x1,.012,this.z0],[this.x0,.012,this.z0])}
  if(o.ceil){const[a,c]=o.ceil,y=H-.035;k.quad(a,c,[this.x0,y,this.z0],[this.x1,y,this.z0],[this.x1,y,this.z1],[this.x0,y,this.z1])}
  if(o.beams)for(let z=this.z0+.7;z<this.z1-.3;z+=1.35)k.box('wd',o.beams,this.cx,H-.2,z,this.w,.17,.13,{f:'fbd'});
  for(const s of o.sides||'fblr')this.wall(s,o);return this}
 wall(s,o){const k=this.k,L=this.len(s),u0=this.lo(s),mir=s==='f'||s==='l'?-1:1,H=this.h-.03,ops=this.ops(s),[x,z]=this.pt(s,this.mid(s),.015);k.push(x,0,z,SIDE[s].h);
  const loc=ops.map(q=>({a:mir*(q.u-this.mid(s))-q.w/2,b:mir*(q.u-this.mid(s))+q.w/2,s:q.s,t:q.s+q.h,door:q.door}));
  const cell=(v0,v1,fn)=>{const cut=[...new Set([v0,v1,...loc.flatMap(q=>[q.s,q.t])])].filter(v=>v>=v0-EPS&&v<=v1+EPS).sort((a,b)=>a-b);for(let i=0;i<cut.length-1;i++){const a=cut[i],b=cut[i+1];if(b-a<.01)continue;let u=-L/2;for(const q of loc.filter(q=>q.s<b-.004&&q.t>a+.004).sort((m,n)=>m.a-n.a)){if(q.a>u+.01)fn(u,q.a,a,b);u=Math.max(u,q.b)}if(u<L/2-.01)fn(u,L/2,a,b)}};
  const D=o.dado?.[2]||0;if(o.dado){const[a,c]=o.dado;cell(0,D,(p,q,v,w)=>{if(o.dadoFlat){k.quad(a,c,[p,v,.002],[q,v,.002],[q,w,.002],[p,w,.002],[.7,.7,1,1]);return}const n=Math.max(1,Math.round((q-p)/.16)),e=(q-p)/n;for(let i=0;i<n;i++)k.quad(a,mul(c,.93+.14*k.r()),[p+i*e,v,.002],[p+(i+1)*e-.006,v,.002],[p+(i+1)*e-.006,w,.002],[p+i*e,w,.002],[.68,.68,1,1])});cell(D,D+.055,(p,q,v,w)=>k.box(a,o.rail??mul(c,.85),(p+q)/2,v,.012,q-p,w-v,.035))}
  if(o.wall){const[a,c,st]=o.wall;cell(D,H,(p,q,v,w)=>{if(st==='boards'){const n=Math.max(1,Math.round((w-v)/.19)),e=(w-v)/n;for(let i=0;i<n;i++)k.quad(a,mul(c,.86+.24*k.r()),[p,v+i*e,.001],[q,v+i*e,.001],[q,v+(i+1)*e-.008,.001],[p,v+(i+1)*e-.008,.001],[.86,.86,1,1])}else if(st==='upright'){const n=Math.max(1,Math.round((q-p)/.21)),e=(q-p)/n;for(let i=0;i<n;i++)k.quad(a,mul(c,.86+.24*k.r()),[p+i*e,v,.001],[p+(i+1)*e-.008,v,.001],[p+(i+1)*e-.008,w,.001],[p+i*e,w,.001],[.8,.8,1,1])}else if(st==='logs'){const n=Math.max(1,Math.round((w-v)/.27)),e=(w-v)/n;for(let i=0;i<n;i++)k.bar(a,mul(c,.85+.25*k.r()),[p,v+(i+.5)*e,-.03],[q,v+(i+.5)*e,-.03],e*.54,7)}
    else if(st?.paper){const n=Math.max(1,Math.round((q-p)/1.1)),e=(q-p)/n,m=Math.max(1,Math.round((w-v)/1.1)),g=(w-v)/m;for(let i=0;i<n;i++)for(let j=0;j<m;j++)k.pic('stripes',p+(i+.5)*e,v+j*g,.002,e,g,{...st.paper,px:110})}
    else{const s0=v<.05?.62:.95;k.quad(a,c,[p,v,.001],[q,v,.001],[q,w,.001],[p,w,.001],[s0,s0,1,1])}})}
  if(o.base!==undefined)cell(0,.13,(p,q)=>k.box('wd',o.base,(p+q)/2,.012,.012,q-p,.13,.03,{b:.008}));if(o.crown!==undefined)k.box('wd',o.crown,0,H-.12,.02,L,.09,.05,{b:.015});
  // casings, stools and curtains
  const T=o.trim??o.base??C.walnut;for(const q of loc){const m=(q.a+q.b)/2,w=q.b-q.a,hh=q.t-q.s;if(o.trim!==null){for(const e of[q.a-.045,q.b+.045])k.box('ww',T,e,q.s,.02,.09,hh+.09,.03);k.box('ww',T,m,q.t,.022,w+.2,.1,.036);if(!q.door){k.box('ww',T,m,q.s-.035,.05,w+.24,.035,.11,{b:.008});k.box('ww',T,m,q.s-.12,.02,w+.1,.085,.025)}}
   if(!q.door&&o.curtain&&w<3)curtain(k,m,q.s,q.t,w,o.curtain,o.curtainStyle)}
  k.pop()}
 // partition wall across the room with a doorway. axis 'x': wall runs along x at z=c from a to b. gap:{at,w,h}
 divide(axis,c,a,b,o={}){const k=this.k,L=b-a,m=(a+b)/2,H=(o.h??this.h)-.03,g=o.gap===null?null:{at:o.gap?.at??m,w:o.gap?.w??.95,h:o.gap?.h??2.1},X=axis==='x',t=.1,mat=o.mat||'ww',col=o.col??C.cream,cl=o.solid===false?null:o.surf||'wood';
  X?k.push(m,0,c,0):k.push(c,0,m,Math.PI/2);const ga=g?(X?g.at-m:-(g.at-m)):0;const seg=(p,q,y,h)=>{if(q-p<.02||h<.02)return;const n=o.boards?Math.max(1,Math.round((q-p)/.2)):1,e=(q-p)/n;for(let i=0;i<n;i++)k.box(mat,o.boards?mul(col,.86+.24*k.r()):col,p+(i+.5)*e,y,0,e-(o.boards?.006:0),h,t-.03,{f:'fblr'+(o.h?'t':'')});if(o.dado)k.box('ww',o.dado,(p+q)/2,y,0,q-p,y<.05?Math.min(1,h):0,t-.005,{f:'fblrt'});if(cl)k.col((p+q)/2,y,0,q-p,h,t,{s:cl,tag:'partition'})};
  if(g){seg(-L/2,ga-g.w/2,0,H);seg(ga+g.w/2,L/2,0,H);seg(ga-g.w/2,ga+g.w/2,g.h,H-g.h);const T=o.trim??C.walnut;for(const s of[-1,1])k.box('wd',T,ga+s*(g.w/2+.03),0,0,.08,g.h+.06,t+.03);k.box('wd',T,ga,g.h,0,g.w+.14,.09,t+.03)}else seg(-L/2,L/2,0,H);
  if(g&&o.drape)drape(k,ga,g.w,g.h,o.drape);k.pop();
  const f=X?[a,c-t/2,b,c+t/2]:[c-t/2,a,c+t/2,b];if(g){const p=g.w/2+.02;X?(this.block(a,c-t/2,g.at-p,c+t/2),this.block(g.at+p,c-t/2,b,c+t/2),this.block(g.at-p,c-.85,g.at+p,c+.85,'keep')):(this.block(c-t/2,a,c+t/2,g.at-p),this.block(c-t/2,g.at+p,c+t/2,b),this.block(c-.85,g.at-p,c+.85,g.at+p,'keep'));this.open.push({side:X?'f':'r',at:c-t/2,door:true,u:g.at,w:g.w,h:g.h,s:0},{side:X?'b':'l',at:c+t/2,door:true,u:g.at,w:g.w,h:g.h,s:0})}else this.block(...f);return this}
 // a smaller room that shares the occupancy list
 sub(x0,z0,x1,z1,h){return new Room(this.k,this.R,{x0,z0,x1,z1,h:h??this.h,used:this.used,open:this.open,loc:this.loc})}
}
export function curtain(k,x,y0,y1,w,col,st){const full=st!=='cafe',top=full?y1+.06:y0+(y1-y0)*.55,bot=st==='half'?y0+(y1-y0)*.45:y0-.06;k.bar('ch',C.brass,[x-w/2-.12,top,.085],[x+w/2+.12,top,.085],.009,5);for(const s of[-1,1]){const n=5,W=full?w*.24:w*.47;for(let i=0;i<n;i++){const a=x+s*(w/2+.06-W*i/n),b=x+s*(w/2+.06-W*(i+1)/n),za=.085+(i%2?.025:-.015),zb=.085+(i%2?-.015:.025);const p=s>0?[b,zb,a,za]:[a,za,b,zb];k.quad('cl',mul(col,.9+.2*(i%2)),[p[0],bot,p[1]],[p[2],bot,p[3]],[p[2],top,p[3]],[p[0],top,p[1]],[.85,.85,1,1]);k.quad('cl',mul(col,.8),[p[2],bot,p[3]-.004],[p[0],bot,p[1]-.004],[p[0],top,p[1]-.004],[p[2],top,p[3]-.004])}}}
// cloth hung in a doorway: walk straight through
export function drape(k,x,w,h,col){k.bar('wd',C.walnut,[x-w/2,h-.06,0],[x+w/2,h-.06,0],.014,5);const n=9,W=w*.62;for(let i=0;i<n;i++){const a=x-w/2+W*i/n,b=x-w/2+W*(i+1)/n,p=i%2?.05:-.05;k.quad('cl',mul(col,i%2?1:.82),[a,.05,p],[b,.05,-p],[b,h-.06,-p*.4],[a,h-.06,p*.4]);k.quad('cl',mul(col,i%2?.95:.8),[b,.05,-p-.003],[a,.05,p-.003],[a,h-.06,p*.4-.003],[b,h-.06,-p*.4-.003])}}
