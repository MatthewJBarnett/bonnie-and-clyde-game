// Pure number crunching: elevation, rivers, lakes, building pads. No THREE here so it can run in node for tests.
import {noise2,fbm} from '../../core/rng.js';
import {TOWNS,LOCATIONS} from '../../data/locations.js';
import {N,CELL,HALF,W1,LN,LCELL,L1,ANCHORS,RIVERS,LAKES,BAYOUS,CHAT_PILES,LOT_SIZE,LOT_OVERRIDE} from './params.js';
export const clamp=(v,a,b)=>v<a?a:v>b?b:v,mix=(a,b,t)=>a+(b-a)*t,smooth=(a,b,x)=>{const t=clamp((x-a)/(b-a),0,1);return t*t*(3-2*t)};
export const ridge=(x,z,o,s)=>{let a=.5,t=0,n=0;for(let i=0;i<o;i++){const v=1-Math.abs(noise2(x,z,s+i)*2-1);t+=a*v*v;n+=a;a*=.5;x*=2.07;z*=2.07}return t/n};
export const catmull=(P,step)=>{const out=[],n=P.length,D=P[0].length;for(let i=0;i<n-1;i++){const a=P[Math.max(0,i-1)],b=P[i],c=P[i+1],d=P[Math.min(n-1,i+2)];const k=Math.max(1,Math.round(Math.hypot(c[0]-b[0],c[1]-b[1])/step));
  // centripetal-ish tangents keep uneven control points from looping
  const L=Math.hypot(c[0]-b[0],c[1]-b[1]),t0=Math.hypot(b[0]-a[0],b[1]-a[1])||L,t2=Math.hypot(d[0]-c[0],d[1]-c[1])||L;
  for(let j=0;j<k;j++){const t=j/k,t2_=t*t,t3=t2_*t,h1=2*t3-3*t2_+1,h2=t3-2*t2_+t,h3=-2*t3+3*t2_,h4=t3-t2_,o=[];for(let q=0;q<D;q++){const m1=q<2?(c[q]-a[q])*L/(t0+L):c[q]-b[q],m2=q<2?(d[q]-b[q])*L/(t2+L):c[q]-b[q];o.push(h1*b[q]+h2*m1+h3*c[q]+h4*m2)}out.push(o)}}
 out.push(P[n-1].slice());return out};

// Soft regional masks, shared by terrain, ground cover, and vegetationAt.
export function masks(x,z,o={}){const w=(noise2(x/420,z/420,91)-.5)*260,X=x+w,Z=z-w*.7;
 o.ozark=smooth(1480,1850,X)*(1-smooth(-260,-60,Z))*smooth(-1750,-1350,Z)+.55*smooth(1300,1650,X)*smooth(-1500,-1150,Z)*(1-smooth(-900,-700,Z));o.ozark=clamp(o.ozark,0,1);
 o.ouachita=smooth(2120,2400,X)*smooth(-40,140,Z)*(1-smooth(380,620,Z));
 o.dust=(1-smooth(-1750,-1300,X))*smooth(-1500,-1150,Z)*(1-smooth(180,420,Z));
 o.west=(1-smooth(-2000,-1400,X))*smooth(150,420,Z);
 o.pine=smooth(620,900,X)*smooth(820,1150,Z)*(1-smooth(1400,1540,X)*.4)*(1-smooth(2050,2500,Z)*.5);
 o.louisiana=smooth(1430,1620,X)*smooth(560,800,Z);
 o.kansas=(1-smooth(350,650,X))*smooth(-2420,-2250,Z)*(1-smooth(-1050,-850,Z))*(1-o.dust);
 o.iowa=1-smooth(-2420,-2250,Z);
 o.missouri=smooth(420,650,X)*smooth(-2400,-2250,Z)*(1-smooth(-1400,-1150,Z));
 o.oklahoma=smooth(-1050,-850,Z)*(1-smooth(60,180,Z))*(1-o.dust)*(1-smooth(1350,1600,X));
 o.prairie=clamp(1-o.pine-o.louisiana-o.west-o.kansas-o.iowa-o.missouri-o.oklahoma-o.dust-o.ozark-o.ouachita,0,1);return o}

const M={};
function baseHeight(x,z){let s=0,w=0;for(const a of ANCHORS){const dx=x-a[0],dz=z-a[1],k=1/(1+Math.pow((dx*dx+dz*dz)/250000,1.6));s+=k*a[2];w+=k}
 const m=masks(x,z,M);let h=s/w;
 h+=(fbm(x/900,z/900,2,3)-.5)*16*(1-m.kansas*.6)*(1-m.louisiana*.8);
 h+=(fbm(x/260,z/260,3,7)-.5)*(9+8*m.pine+12*m.missouri+9*m.iowa-7*m.kansas+5*m.oklahoma-6*m.louisiana+4*m.west);
 if(m.ozark>.01){const r=ridge(x/620+.3*z/900,z/520,4,21);h+=m.ozark*(r*78-20)}
 if(m.ouachita>.01)h+=m.ouachita*(ridge(x/900,z/330,4,33)*70-20);
 if(m.dust>.01){// eroded short-grass plain: dune fields where the topsoil has drifted, gullies cut elsewhere
  const df=smooth(.45,.62,noise2(x/520,z/520,41)+.35*Math.exp(-((x+2450)**2+(z+900)**2)/180000));
  const u=(x*.86+z*.5)/58+noise2(x/90,z/90,44)*1.5,f=u-Math.floor(u),dune=f<.68?smooth(0,.68,f):1-smooth(.68,1,f);
  h+=m.dust*(df*dune*4.6*(.4+noise2(x/140,z/140,45))-(1-df)*Math.pow(ridge(x/300,z/300,3,47),4)*9)}
 const mesa=(m.west+m.dust*.8)*smooth(-2000,-2300,x);if(mesa>.01){const q=noise2(x/330,z/330,52)*.8+noise2(x/70,z/70,53)*.2;h+=mesa*(smooth(.6,.66,q)*17+smooth(.72,.76,q)*13)}
 if(m.west>.01)h-=m.west*Math.pow(ridge(x/420,z/420,3,57),5)*12;
 return h}

export function newWorld(){return{H:new Float32Array(W1*W1),level:new Float32Array(L1*L1).fill(-999),wdist:new Float32Array(L1*L1).fill(999),wkind:new Uint8Array(L1*L1),flow:new Float32Array(L1*L1*2),rivers:[],lakes:[],pads:[]}}
const WK={red:1,green:2,brown:3,bayou:4};

export function heightTri(H,x,z){let fx=(x+HALF)/CELL,fz=(z+HALF)/CELL;fx=clamp(fx,0,N-.001);fz=clamp(fz,0,N-.001);const i=fx|0,j=fz|0,u=fx-i,v=fz-j,k=j*W1+i;
 // cell is split along the (i+1,j)-(i,j+1) diagonal, same as the mesh
 return u+v<1?H[k]+(H[k+1]-H[k])*u+(H[k+W1]-H[k])*v:H[k+W1+1]+(H[k+W1]-H[k+W1+1])*(1-u)+(H[k+1]-H[k+W1+1])*(1-v)}

export async function genTerrain(W,pause=()=>{}){const{H,level,wdist,wkind,flow}=W;
 // 1. broad shapes on a 15 m lattice, upsampled with a smooth cubic, then fine noise at full resolution
 const S=4,n=N/S,w=n+3,C=new Float32Array(w*w);for(let j=0;j<w;j++)for(let i=0;i<w;i++)C[j*w+i]=baseHeight((i-1)*CELL*S-HALF,(j-1)*CELL*S-HALF);await pause();
 const B=[];for(let q=0;q<S;q++){const t=q/S;B.push([(1-t)**3/6,(3*t**3-6*t*t+4)/6,(-3*t**3+3*t*t+3*t+1)/6,t**3/6])}
 const row=new Float32Array(w);for(let j=0;j<=N;j++){let cj=j/S|0,qj=j%S;if(cj>=n){cj=n-1;qj=S-1}const b=B[qj];for(let i=0;i<w;i++)row[i]=b[0]*C[cj*w+i]+b[1]*C[(cj+1)*w+i]+b[2]*C[(cj+2)*w+i]+b[3]*C[(cj+3)*w+i];
  for(let i=0;i<=N;i++){let ci=i/S|0,qi=i%S;if(ci>=n){ci=n-1;qi=S-1}const a=B[qi];H[j*W1+i]=a[0]*row[ci]+a[1]*row[ci+1]+a[2]*row[ci+2]+a[3]*row[ci+3]+(noise2(i/9,j/9,61)-.5)*1.1+(noise2(i/3.2,j/3.2,62)-.5)*.3}}
 await pause();
 // 2. rivers
 const at=(x,z)=>heightTri(H,x,z);
 for(const r of RIVERS){let P=catmull(r.pts,9);const key=r.id==='red'?p=>Math.min(1,(Math.hypot(p[0]+1950,p[1]-110)/260)**2):()=>1;
  const small=r.small;P=P.map((p,i)=>{const e=Math.min(1,Math.min(i,P.length-1-i)/12)*key(p),A=small?16:26;return[p[0]+(noise2(i/16,3,r.id.length*7+101)-.5)*2*A*e,p[1]+(noise2(i/16,9,r.id.length*11+131)-.5)*2*A*e,p[2]]});
  let lv=P.map(p=>{let m=1e9;for(let a=0;a<8;a++)m=Math.min(m,at(p[0]+Math.cos(a*.785)*p[2]*1.6,p[1]+Math.sin(a*.785)*p[2]*1.6));return m-(small?2.2:3.6)});
  for(let i=1;i<lv.length;i++)lv[i]=Math.min(lv[i],lv[i-1]-.0004*9);
  const mouth=r.mouth&&W.rivers.find(q=>q.id===r.mouth);if(mouth){let bd=1e9,bl=0,p=P[P.length-1];for(const q of mouth.P){const d=Math.hypot(q[0]-p[0],q[1]-p[1]);if(d<bd){bd=d;bl=q[3]}}
   // back-fill so the tributary meets the main stem at its level
   const e=lv.length-1;lv[e]=bl;for(let i=0;i<e;i++)lv[i]=Math.max(lv[i],bl+.0004*9*(e-i));const K=40;for(let i=Math.max(0,e-K);i<e;i++)lv[i]=Math.min(lv[i],mix(bl,lv[Math.max(0,e-K)],(e-i)/K))}
  for(let k=0;k<30;k++)for(let i=1;i<lv.length-1;i++)lv[i]=(lv[i-1]+2*lv[i]+lv[i+1])/4;
  P.forEach((p,i)=>p.push(lv[i]));W.rivers.push({...r,P})}
 // rasterise: nearest river distance (minus half width), level, depth for every cell near water
 const D=new Float32Array(W1*W1).fill(999),LV=new Float32Array(W1*W1),VD=new Uint8Array(W1*W1),DP=new Float32Array(W1*W1);
 const Dr=new Float32Array(W1*W1).fill(999),Lr=new Float32Array(W1*W1),Hr=new Float32Array(W1*W1),wt=new Float32Array(W1*W1),touched=new Int32Array(W1*W1);
 for(const [ri,r] of W.rivers.entries()){let nt=0;for(let s=0;s<r.P.length-1;s++){const a=r.P[s],b=r.P[s+1],R=r.valley+a[2]+10,dx=b[0]-a[0],dz=b[1]-a[1],l2=dx*dx+dz*dz||1;
  const i0=Math.max(0,Math.floor((Math.min(a[0],b[0])-R+HALF)/CELL)),i1=Math.min(N,Math.ceil((Math.max(a[0],b[0])+R+HALF)/CELL)),j0=Math.max(0,Math.floor((Math.min(a[1],b[1])-R+HALF)/CELL)),j1=Math.min(N,Math.ceil((Math.max(a[1],b[1])+R+HALF)/CELL));
  for(let j=j0;j<=j1;j++){const z=j*CELL-HALF;for(let i=i0;i<=i1;i++){const x=i*CELL-HALF;let t=((x-a[0])*dx+(z-a[1])*dz)/l2;t=t<0?0:t>1?1:t;const ex=x-a[0]-dx*t,ez=z-a[1]-dz*t,d2=ex*ex+ez*ez,k=j*W1+i,hw=a[2]+(b[2]-a[2])*t,old=Dr[k],lim=old+hw;if(lim<=0||d2>=lim*lim)continue;if(old===999)touched[nt++]=k;Dr[k]=Math.sqrt(d2)-hw;Lr[k]=a[3]+(b[3]-a[3])*t;Hr[k]=hw}}
  if(s%8===0){const R2=a[2]+26,l=Math.sqrt(l2);const x0=Math.floor((a[0]-R2-40+HALF)/LCELL),x1=Math.ceil((a[0]+R2+40+HALF)/LCELL),z0=Math.floor((a[1]-R2-40+HALF)/LCELL),z1=Math.ceil((a[1]+R2+40+HALF)/LCELL);
   for(let j=Math.max(0,z0);j<=Math.min(LN,z1);j++)for(let i=Math.max(0,x0);i<=Math.min(LN,x1);i++){const k=(j*L1+i)*2;flow[k]=dx/l;flow[k+1]=dz/l}}}
  for(let q=0;q<nt;q++){const k=touched[q],d=Dr[k],e=Math.max(d,0)+2,g=1/(e*e*e);if(d<r.valley*1.2){LV[k]=(LV[k]*wt[k]+Lr[k]*g)/(wt[k]+g);wt[k]+=g;if(d<D[k]){D[k]=d;VD[k]=ri;DP[k]=Hr[k]}}Dr[k]=999}}
 await pause();
 for(let j=0;j<=N;j++)for(let i=0;i<=N;i++){const k=j*W1+i,d=D[k];if(d>=998)continue;const r=W.rivers[VD[k]],L=LV[k],b=H[k];
  if(d<0){const t=clamp(-d/Math.min(DP[k],14),0,1);H[k]=L-.15-r.depth*(1-(1-t)*(1-t))-(noise2(i/7,j/7,77)-.5)*.8*t}
  else{const v=r.valley,bank=r.small?1.5:2.7,rough=noise2(i/11,j/11,78),fl=L-.15+Math.min(d*(.28+.5*rough),bank)+Math.max(0,d-6)*.03;
   const t=smooth(0,v*.84,d+(rough-.5)*v*.3);H[k]=Math.max(mix(fl,Math.max(b,L+1.6),t),d>5?L+.9:-99)}
  if((i&1)===0&&(j&1)===0&&d<24){const q=(j>>1)*L1+(i>>1);if(d<wdist[q]){wdist[q]=d;level[q]=L;wkind[q]=WK[r.color]|(r.small?8:0)}}}
 // 3. quarry pit and mine waste, before lakes so the pool can sit on the quarry floor
 {const q=LOCATIONS.find(l=>l.id==='joplin_quarry');edit(H,q.x+20,q.z+10,190,(d,h,x,z)=>{const e=d+(noise2(x/28,z/28,81)-.5)*26;if(e>150||D[Math.round((z+HALF)/CELL)*W1+Math.round((x+HALF)/CELL)]<45)return h;const floor=W.quarryFloor??=heightTri(H,q.x,q.z)-15;const st=(e-68)/15;if(st<0)return floor+(noise2(x/9,z/9,82)-.5)*.5;const s=Math.floor(st),f=st-s;return Math.min(h,floor+(s+smooth(.72,1,f))*4.4)})}
 for(const [x,z,r,h] of CHAT_PILES)edit(H,x,z,r*1.25,(d,b,X,Z)=>Math.max(b,b+h*(1-d/r)*(1+.12*(noise2(X/8,Z/8,83)-.5))+.0));
 // 4. lakes and bayous
 for(const l of LAKES){const c=Math.cos(l.rot),s=Math.sin(l.rot),R=Math.max(l.rx,l.rz);const nd=(x,z)=>{const dx=x-l.x,dz=z-l.z,u=(dx*c+dz*s)/l.rx,v=(-dx*s+dz*c)/l.rz;return(Math.hypot(u,v)-1+(noise2(x/60,z/60,85)-.5)*.5)*Math.min(l.rx,l.rz)};
  const lev=l.inQuarry?W.quarryFloor-.5:(()=>{let m=1e9;for(let a=0;a<16;a++){const A=a*.393;m=Math.min(m,at(l.x+Math.cos(A)*R*1.05,l.z+Math.sin(A)*R*1.05))}return m-.8})();W.lakes.push({...l,level:lev});
  edit(H,l.x,l.z,R*1.6+60,(d,h,x,z)=>{const e=nd(x,z),k=Math.round((z+HALF)/CELL)*W1+Math.round((x+HALF)/CELL);if(e>=55||D[k]<30)return h;return e<0?Math.min(h,lev-.1-Math.min(3.4,-e*.16)):l.inQuarry?h:Math.max(lev+Math.min(.8,e*.12)*(1-smooth(30,55,e)),mix(lev+Math.min(e*.12,1.4),h,smooth(0,55,e)))});
  lgrid(l.x,l.z,R*1.6+30,(x,z,q)=>{const e=nd(x,z);if(e<20&&e<wdist[q]){wdist[q]=e;level[q]=lev;wkind[q]=WK[l.color];flow[q*2]=flow[q*2+1]=0}})}
 for(const b of BAYOUS){const nd=(x,z)=>Math.hypot((x-b.x)/b.rx,(z-b.z)/b.rz)+(noise2(x/130,z/130,87)-.5)*.35;
  edit(H,b.x,b.z,Math.max(b.rx,b.rz)*1.3,(d,h,x,z)=>{const e=nd(x,z);if(e>1.12)return h;const k=((z+HALF)/CELL|0)*W1+((x+HALF)/CELL|0);if(D[k]<14)return h;const wx=x+(noise2(x/55,z/55,90)-.5)*70,wz=z+(noise2(x/55,z/55,92)-.5)*70,c=ridge(wx/120+wz/300,wz/150-wx/340,3,88),t=1-smooth(.72,1.12,e);return mix(h,b.level+.75-Math.pow(c,2.2)*4.2+(noise2(x/14,z/14,89)-.5)*.9,t)});
  lgrid(b.x,b.z,Math.max(b.rx,b.rz)*1.3,(x,z,q)=>{const e=nd(x,z);if(e<1.02&&wdist[q]>0){wdist[q]=(e-1)*60;level[q]=b.level;wkind[q]=4;flow[q*2]=flow[q*2+1]=0}})}
 await pause();
 // 5. towns and sites sit on level pads
 for(const t of TOWNS){let s=0,c=0;for(let a=0;a<24;a++)for(const f of[.3,.6,.9]){const x=t.x+Math.cos(a*.262)*t.radius*f,z=t.z+Math.sin(a*.262)*t.radius*f;if(waterNear(W,x,z)<25)continue;s+=at(x,z);c++}
  let y=s/c;for(let a=0;a<48;a++)for(const f of[.7,1,1.15]){const q=lidx(t.x+Math.cos(a*.131)*t.radius*f,t.z+Math.sin(a*.131)*t.radius*f);if(wdist[q]<20)y=Math.max(y,level[q]+3.4)}
  for(let a=0;a<48;a++){const q=lidx(t.x+Math.cos(a*.131)*t.radius*1.25,t.z+Math.sin(a*.131)*t.radius*1.25);if(wdist[q]<20&&!(wkind[q]&8))y=Math.min(y,level[q]+7)}
  W.pads.push({id:t.id,x:t.x,z:t.z,r:t.radius+14,blend:95,y,town:t})}
 for(const l of LOCATIONS){const t=TOWNS.find(t=>Math.hypot(l.x-t.x,l.z-t.z)<t.radius);l._town=t;if(t||l.type==='bridge')continue;const[w,d]=LOT_OVERRIDE[l.id]||LOT_SIZE[l.type]||[24,24],r=Math.max(12,Math.hypot(w,d)/2*(w>100?.92:1)+5);
  let s=0,c=0;for(let a=0;a<12;a++)for(const f of[.2,.7]){s+=at(l.x+Math.cos(a*.524)*r*f,l.z+Math.sin(a*.524)*r*f);c++}let y=l.type==='quarry'?W.quarryFloor:s/c;if(l.type!=='quarry'){let e=0;for(let a=0;a<16;a++)e+=at(l.x+Math.cos(a*.393)*(r+70),l.z+Math.sin(a*.393)*(r+70));y=clamp(y,e/16-4,e/16+4)}const q=lidx(l.x,l.z);if(wdist[q]<60&&l.type!=='quarry')y=Math.max(y,level[q]+1.8);
  W.pads.push({id:l.id,x:l.x,z:l.z,r:l.type==='quarry'?52:r,blend:Math.min(70,24+r*.4),y,loc:l,w,d})}
 for(const p of W.pads)if(!p.town||true)flatten(W,p);
 return W}
export function lidx(x,z){return clamp(Math.round((z+HALF)/LCELL),0,LN)*L1+clamp(Math.round((x+HALF)/LCELL),0,LN)}
export const waterNear=(W,x,z)=>W.wdist[lidx(x,z)];
export function flatten(W,p){const{H,wdist}=W;edit(H,p.x,p.z,p.r+p.blend,(d,h,x,z)=>{const w=wdist[lidx(x,z)];let t=1-smooth(p.r,p.r+p.blend,d);if(w<16)t*=smooth(3,16,w);return t>0?mix(h,p.y,t):h})}
export function edit(H,cx,cz,R,f){const i0=Math.max(0,Math.floor((cx-R+HALF)/CELL)),i1=Math.min(N,Math.ceil((cx+R+HALF)/CELL)),j0=Math.max(0,Math.floor((cz-R+HALF)/CELL)),j1=Math.min(N,Math.ceil((cz+R+HALF)/CELL));
 for(let j=j0;j<=j1;j++){const z=j*CELL-HALF,dz=z-cz;for(let i=i0;i<=i1;i++){const x=i*CELL-HALF,dx=x-cx,d2=dx*dx+dz*dz;if(d2<R*R){const k=j*W1+i;H[k]=f(Math.sqrt(d2),H[k],x,z)}}}}
function lgrid(cx,cz,R,f){const i0=Math.max(0,Math.floor((cx-R+HALF)/LCELL)),i1=Math.min(LN,Math.ceil((cx+R+HALF)/LCELL)),j0=Math.max(0,Math.floor((cz-R+HALF)/LCELL)),j1=Math.min(LN,Math.ceil((cz+R+HALF)/LCELL));for(let j=j0;j<=j1;j++)for(let i=i0;i<=i1;i++)f(i*LCELL-HALF,j*LCELL-HALF,j*L1+i)}
