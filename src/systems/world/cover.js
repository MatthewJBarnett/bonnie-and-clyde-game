// Ground cover: section-line fields, surface classes, and the control maps the terrain shader blends with.
import {noise2} from '../../core/rng.js';
import {N,CELL,HALF,W1,CHAT_PILES} from './params.js';
import {LOC} from '../../data/locations.js';
import {masks,smooth,clamp,mix,heightTri,lidx} from './gen-terrain.js';
const h2=(i,j,s)=>{let h=Math.imul(i,374761393)+Math.imul(j,668265263)+Math.imul(s,1274126177)|0;h=Math.imul(h^h>>>13,1274126177);h=Math.imul(h^h>>>15,1103515245);return((h^h>>>16)>>>0)/4294967296};
const SX=176,SZ=138; // one "forty" of the compressed section grid
export const CROPS=['none','wheat','corn','cotton','hay','sorghum','fallow','failed'];
const MIX={kansas:[[.72,1],[.8,5],[.88,4],[1,6]],iowa:[[.62,2],[.8,4],[.9,1],[1,6]],missouri:[[.45,2],[.7,4],[.85,1],[1,6]],oklahoma:[[.35,3],[.6,1],[.75,5],[.88,4],[1,6]],prairie:[[.45,3],[.65,2],[.82,4],[1,6]],pine:[[.6,3],[.8,2],[1,4]],louisiana:[[.65,3],[.85,2],[1,6]],dust:[[.75,7],[.9,6],[1,5]],west:[[.4,3],[.65,7],[.85,5],[1,6]]};
const PROB={kansas:.9,iowa:.93,missouri:.55,oklahoma:.55,prairie:.55,pine:.16,louisiana:.4,dust:.5,west:.34};
const cache=new Map(),M={};
function plot(i,j){const k=i*4096+j;let p=cache.get(k);if(p)return p;const cx=(i+.5)*SX,cz=(j+.5)*SZ;masks(cx,cz,M);let reg='prairie',b=0;for(const r in PROB)if(M[r]>b){b=M[r];reg=r}if(M.ozark>.35||M.ouachita>.35)b=0;
 p={reg,ok:b>.3,split:h2(i,j,5),list:[]};const s=p.split<.38?1:p.split<.62?2:0;for(let q=0;q<(s?2:1);q++){const r=h2(i,j,11+q),t=h2(i,j,21+q);let type=0;if(p.ok&&r<PROB[reg])for(const[c,v]of MIX[reg])if(t<c){type=v;break}p.list.push({id:`f${i}_${j}_${q}`,type,crop:CROPS[type],cx:s===1?cx+(q-.5)*SX/2:cx,cz:s===2?cz+(q-.5)*SZ/2:cz,w:s===1?SX/2:SX,d:s===2?SZ/2:SZ,rows:h2(i,j,31+q)<.5?'x':'z',shade:h2(i,j,41+q),growth:.6+.4*h2(i,j,51+q)})}
 p.s=s;cache.set(k,p);return p}
export function rawField(x,z){const i=Math.floor(x/SX),j=Math.floor(z/SZ),p=plot(i,j);if(!p.ok)return null;const f=p.s===1?p.list[x-i*SX<SX/2?0:1]:p.s===2?p.list[z-j*SZ<SZ/2?0:1]:p.list[0];if(!f.type)return null;return Math.abs(x-f.cx)<f.w/2-3.2&&Math.abs(z-f.cz)<f.d/2-3.2?f:null}

const C=h=>[(h>>16)/255,(h>>8&255)/255,(h&255)/255].map(v=>v*v); // sqrt-encoded in the map; shader squares it back
const S=h=>[(h>>16)/255,(h>>8&255)/255,(h&255)/255];
// grass tint, dry tint, soil
const PAL={prairie:[0x8b8a50,0xa8975c,0x7f6249],pine:[0x6f7d45,0x8d8651,0xa0603f],louisiana:[0x66763f,0x84824a,0x6d5a45],west:[0x9a8f5d,0xb29b69,0xa8714c],kansas:[0x90904f,0xae9d5e,0x79624a],iowa:[0x728341,0x8f8c50,0x4f4033],missouri:[0x758146,0x91894f,0x776048],oklahoma:[0x938b51,0xab9559,0xa85a3a],dust:[0xaa9a6c,0xc0a97b,0xb89672],ozark:[0x6b7a42,0x89834e,0x856a50],ouachita:[0x6d7a45,0x88814f,0x8b6449]};
const KEYS=Object.keys(PAL),PALS=KEYS.map(k=>PAL[k].map(S));
const CROPC=[null,[0xc3a257,0xb08e48],[0x66793a,0x5b4a35],[0x75754a,0x6f5540],[0xa79a5a,0x9a8e50],[0x8a6a3c,0x7a5a3a],null,null].map(a=>a&&a.map(S));

export async function bakeCover(W,pause=()=>{}){const n=N,splat=new Uint8Array(n*n*4),tint=new Uint8Array(n*n*4),norm=new Uint8Array(n*n*4),surf=new Uint8Array(n*n);const{H,roadDist,paved,wdist,level}=W;
 // coarse lattice of regional palette (30 m)
 const G=8,g=n/G+1,L=new Float32Array(g*g*12);for(let j=0;j<g;j++)for(let i=0;i<g;i++){const m=masks(i*G*CELL-HALF,j*G*CELL-HALF,M),o=(j*g+i)*12;let w=0;const c=new Float32Array(12);KEYS.forEach((k,q)=>{const v=m[k];if(!(v>0))return;w+=v;for(let a=0;a<3;a++)for(let b=0;b<3;b++)c[a*3+b]+=v*PALS[q][a][b]});for(let a=0;a<9;a++)c[a]/=w||1;c[9]=m.dust;c[10]=Math.max(m.pine*.9,m.louisiana*.6,m.ozark*.95,m.ouachita*.95,m.missouri*.3);c[11]=Math.max(m.ozark,m.ouachita,m.west*.7,m.dust*.4);L.set(c,o)}
 await pause();
 const twn=new Uint8Array(n/4*n/4);for(const p of W.pads){const q=n/4,cs=CELL*4,R=p.town?p.town.radius+6:p.r+4;const i0=Math.max(0,(p.x-R+HALF)/cs|0),i1=Math.min(q-1,(p.x+R+HALF)/cs|0),j0=Math.max(0,(p.z-R+HALF)/cs|0),j1=Math.min(q-1,(p.z+R+HALF)/cs|0);for(let j=j0;j<=j1;j++)for(let i=i0;i<=i1;i++){const x=(i+.5)*cs-HALF,z=(j+.5)*cs-HALF,d=Math.hypot(x-p.x,z-p.z);if(d<R)twn[j*q+i]=p.town?(d<p.town.radius*(p.town.size==='village'?.35:.55)?2:1):3}}
 for(const f of W.farms){const cs=CELL*4;for(let a=-2;a<=2;a++)for(let b=-2;b<=2;b++){const i=((f.x+a*13+HALF)/cs|0),j=((f.z+b*13+HALF)/cs|0);twn[j*n/4+i]=4}}
 const v=new Float32Array(12),QX=LOC.joplin_quarry.x+20,QZ=LOC.joplin_quarry.z+10;
 for(let j=0;j<n;j++){if(j%256===0)await pause();const z=j*CELL-HALF,gj=j/G|0,fj=j%G/G;for(let i=0;i<n;i++){const x=i*CELL-HALF,k=j*W1+i,o=(j*n+i)*4,gi=i/G|0,fi=i%G/G,a=(gj*g+gi)*12,b=a+12,c=a+g*12,d=c+12;
   const w0=(1-fi)*(1-fj),w1=fi*(1-fj),w2=(1-fi)*fj,w3=fi*fj;for(let q=0;q<12;q++)v[q]=L[a+q]*w0+L[b+q]*w1+L[c+q]*w2+L[d+q]*w3;
   const hl=i?H[k-1]:H[k],hu=j?H[k-W1]:H[k],sx=(H[k+1]-hl)/(2*CELL),sz=(H[k+W1]-hu)/(2*CELL),sl=Math.sqrt(sx*sx+sz*sz),il=1/Math.sqrt(1+sl*sl);
   norm[o]=127.5-sx*il*127;norm[o+1]=127.5-sz*il*127;
   const n1=noise2(x/47,z/47,201),n2=noise2(x/13,z/13,202),nn=n1*.6+n2*.4,q=(j+1>>1)*1025+(i+1>>1),wd=wdist[q],rd=roadDist[k],tw=twn[(j>>2)*(n/4)+(i>>2)],pv=paved[k];
   let dirt=smooth(.62,.8,nn)*.55,sand=0,rock=0,mud=0,rx=0,rz=0;const dry=clamp(n1*1.3-.15+v[9]*.4,0,1);let r=mix(v[0],v[3],dry),G_=mix(v[1],v[4],dry),B=mix(v[2],v[5],dry);let sf=0,pal=0;
   // slopes and high-country ledges
   rock=smooth(.42,.8,sl+(n2-.5)*.22)*(.35+.65*v[11]);if(sl>.3)dirt=Math.max(dirt,smooth(.3,.6,sl)*.8*(1-rock));
   // drifting sand in the dust bowl
   if(v[9]>.05){const df=smooth(.42,.6,noise2(x/520,z/520,41)+.35*Math.exp(-((x+2450)**2+(z+900)**2)/180000));sand=v[9]*(df*(.65+.35*n2)+(1-df)*smooth(.5,.8,nn)*.5);dirt=Math.max(dirt,v[9]*.45*(1-sand))}
   mud=v[10]*smooth(.35,.65,n1*.7+n2*.3)*.75; // leaf litter under timber
   // fields
   if(sl<.16&&wd>30&&rd>5&&!tw){const f=rawField(x,z);if(f){sf=8;const t=f.type;mud=0;dirt=.25;sand*=.4;if(t===7){sand=Math.max(sand,.55+.4*n2);dirt=.5;r=v[6]*.5+.36;G_=v[7]*.5+.31;B=v[8]*.5+.25;if(f.rows==='x')rx=.35;else rz=.35}
      else if(t===6){dirt=.95;r=v[6];G_=v[7];B=v[8];if(f.rows==='x')rx=1;else rz=1}
      else{const A=CROPC[t],s=.88+.24*f.shade+(n1-.5)*.12;r=A[0][0]*s;G_=A[0][1]*s;B=A[0][2]*s;dirt=t===2?.3:t===3?.55:.08;const amp=t===1||t===4?.28:.85;if(f.rows==='x')rx=amp;else rz=amp}}}
   if(tw&&tw!==4){const city=tw===2;dirt=Math.max(dirt,city?.8:tw===3?.62:.34+.3*n2);if(tw===3&&n2>.6)dirt=.85;mud*=.3;rock=0}else if(tw===4)dirt=Math.max(dirt,.55*smooth(.35,.6,n2));
   // river margins: wet mud, bars of sand
   if(wd<34){const bar=smooth(.45,.7,noise2(x/80,z/80,205));const e=1-smooth(2,22+10*n1,wd);dirt=mix(dirt,.4,e);sand=Math.max(sand*(1-e),e*bar*.95);mud=Math.max(mud,e*(1-bar)*.95);if(H[k]<level[q]+.45){mud=1-sand*.6;}}
   if(x>QX-190&&x<QX+190&&z>QZ-190&&z<QZ+190){const e=Math.hypot(x-QX,z-QZ)+(noise2(x/28,z/28,81)-.5)*26;if(e<158){const t=1-smooth(140,158,e);sf=e<66?1:5;rx=rz=0;mud*=1-t;sand=0;rock=mix(rock,e<70?.15:.55+.45*smooth(.1,.4,sl),t);dirt=mix(dirt,e<70?.9:.4,t);r=mix(r,.8,t);G_=mix(G_,.765,t);B=mix(B,.68,t);pal=t}}
   if(x>790&&x<1090&&z>-700&&z<-460)for(const[cx,cz,cr]of CHAT_PILES){const d=Math.hypot(x-cx,z-cz)/cr;if(d<1.7){const t=1-smooth(1.05,1.7,d+(n2-.5)*.3);sf=t>.5?3:sf;rx=rz=mud=rock=0;dirt=mix(dirt,1,t);sand=mix(sand,.35,t);r=mix(r,.7,t);G_=mix(G_,.665,t);B=mix(B,.6,t);pal=Math.max(pal,t)}}
   if(pv===6&&rd<3)dirt=.9;
   if(rd<9){const e=(1-smooth(.4,pv===3?3.5:7,rd+(n2-.5)*2.5))*(pv===4?.6:.85);dirt=Math.max(dirt,e);mud*=1-e;sand*=1-e*.6;rock*=1-e}
   // soil colour carries into bare ground through the shader's soil tint: we lerp the tint itself by bareness
   const bare=clamp(dirt,0,1)*(1-pal);const tr=mix(r,v[6],bare),tg=mix(G_,v[7],bare),tb=mix(B,v[8],bare),br=.93+.14*n2;
   splat[o]=dirt*255;splat[o+1]=sand*255;splat[o+2]=rock*255;splat[o+3]=mud*255;tint[o]=Math.min(255,tr*br*255);tint[o+1]=Math.min(255,tg*br*255);tint[o+2]=Math.min(255,tb*br*255);tint[o+3]=(sf===8?1:0)*255;norm[o+2]=rx*255;norm[o+3]=rz*255;
   surf[j*n+i]=sf?sf:rock>.5?5:sand>.5?4:mud>.6&&wd<20?2:dirt>.5?1:0}}
 return{splat,tint,norm,surf,n}}
