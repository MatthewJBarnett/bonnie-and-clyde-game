// Grass, crops and wild plants near the camera. Chunks write into slots of one instance buffer per layer, so each layer is a single draw call.
import * as THREE from 'three';
import {cell} from './atlas.js';
import {coverMaterial} from './mat.js';
import {h2,noise2,smooth,clamp} from './ground.js';
import {orchardOf} from './forest.js';
const F=(a,k)=>new THREE.Float32BufferAttribute(a,k);
class Scatter{
 // o:{geo,mat,size,radius,max,gen(x0,z0,put,R)}
 constructor(scene,o){Object.assign(this,o);const side=Math.ceil(o.radius/o.size)*2+3;this.slots=Math.min(side*side,Math.ceil(Math.PI*(o.radius+o.size*1.2)**2/(o.size*o.size))+4);const N=this.slots*o.max;const g=this.g=new THREE.InstancedBufferGeometry();for(const k in o.geo.attributes)g.setAttribute(k,o.geo.attributes[k]);g.setIndex(o.geo.index);
  this.a=['aP','aQ','aR'].map(n=>{const a=new THREE.InstancedBufferAttribute(new Float32Array(N*4),4);a.setUsage(THREE.DynamicDrawUsage);g.setAttribute(n,a);return a});g.instanceCount=0;this.mesh=new THREE.Mesh(g,o.mat);this.mesh.frustumCulled=false;this.mesh.receiveShadow=true;this.mesh.castShadow=false;this.mesh.matrixAutoUpdate=false;this.mesh.name='cover:'+o.name;this.mesh.raycast=()=>{};this.mesh.visible=false;scene.add(this.mesh);
  this.free=Array.from({length:this.slots},(_,i)=>this.slots-1-i);this.ch=new Map();this.queue=[];this.cx=1e9;this.n=0;
  this.put=(x,y,z,h,yaw,r,g,b,cell,w,stiff,slope=0)=>{if(this.n>=this.max)return;const k=(this.base+this.n++)*4,[p,q,s]=this.a;p.array[k]=x;p.array[k+1]=y;p.array[k+2]=z;p.array[k+3]=h;q.array[k]=yaw;q.array[k+1]=r;q.array[k+2]=g;q.array[k+3]=b;s.array[k]=cell;s.array[k+1]=w;s.array[k+2]=stiff;s.array[k+3]=slope}}
 build(c){const s=this.free.pop();if(s===undefined)return false;this.base=s*this.max;this.n=0;this.gen(c.i*this.size,c.j*this.size,this.put,c);const p=this.a[0].array;if(!this.n){this.free.push(s);c.slot=-1;return true}for(let k=this.n;k<this.max;k++)p[(this.base+k)*4+3]=0;c.slot=s;c.n=this.n;for(const a of this.a){a.addUpdateRange(this.base*4,(a===this.a[0]?this.max:this.n)*4);a.needsUpdate=true}return true}
 drop(k,c){this.ch.delete(k);if(c.slot>=0){const p=this.a[0];for(let n=0;n<c.n;n++)p.array[(c.slot*this.max+n)*4+3]=0;p.addUpdateRange(c.slot*this.max*4,c.n*4);p.needsUpdate=true;this.free.push(c.slot)}c.dead=true}
 update(c,ms){const S=this.size,i0=Math.floor(c.x/S),j0=Math.floor(c.z/S);if(i0!==this.cx||j0!==this.cz){this.cx=i0;this.cz=j0;const n=Math.ceil(this.radius/S)+1,near=(i,j,r)=>{const dx=Math.max(i*S-c.x,0,c.x-(i+1)*S),dz=Math.max(j*S-c.z,0,c.z-(j+1)*S);return dx*dx+dz*dz<r*r};
   for(const[k,q]of this.ch)if(!near(q.i,q.j,this.radius+S*.3))this.drop(k,q);
   for(let i=i0-n;i<=i0+n;i++)for(let j=j0-n;j<=j0+n;j++){const k=i*65536+j;if(!this.ch.has(k)&&near(i,j,this.radius)){const q={i,j,slot:-1,n:0,dead:false};this.ch.set(k,q);this.queue.push(q)}}
   this.queue=this.queue.filter(q=>!q.dead);for(const q of this.queue)q.d=(q.i+.5-c.x/S)**2+(q.j+.5-c.z/S)**2;this.queue.sort((a,b)=>b.d-a.d)}
  if(this.queue.length){const t=performance.now();do{const q=this.queue.pop();if(!q.dead&&!this.build(q)){this.queue.push(q);break}}while(this.queue.length&&performance.now()-t<ms);let hi=0;for(const q of this.ch.values())if(q.slot>=hi)hi=q.slot+1;this.g.instanceCount=hi*this.max;this.mesh.visible=hi>0}}
 reset(){for(const[k,c]of[...this.ch])this.drop(k,c);this.queue=[];this.cx=1e9}
 dispose(){this.mesh.parent?.remove(this.mesh);this.g.dispose();this.mat.dispose()}}
// ---- shapes, unit height
function blades(R,n,spread,w,bend){const p=[],nn=[],c=[],ix=[];for(let i=0;i<n;i++){const a=R()*6.283,r=Math.sqrt(R())*spread,x=Math.cos(a)*r,z=Math.sin(a)*r,h=.5+R()*.5,b=a+(R()-.5)*2,dx=Math.cos(b),dz=Math.sin(b),lean=bend*(.3+R()),ww=w*(.7+R()*.6),k=p.length/3,sh=.86+R()*.28;
  for(const[t,q]of[[0,1],[.45,.8],[.8,.45],[1,0]]){const ox=x+dx*lean*t*t,oz=z+dz*lean*t*t,y=h*(t-.12*t*t),l=(.3+.78*t)*sh;const N=[-dz*.0+dx*.35,.94,dz*.35];if(q){p.push(ox-dz*ww*q,y,oz+dx*ww*q,ox+dz*ww*q,y,oz-dx*ww*q);nn.push(...N,...N);c.push(l,l,l*.96,l,l,l*.96)}else{p.push(ox,y,oz);nn.push(...N);c.push(l*1.1,l*1.06,l*.94)}}
  ix.push(k,k+1,k+2,k+2,k+1,k+3,k+2,k+3,k+4,k+4,k+3,k+5,k+4,k+5,k+6)}
 const g=new THREE.BufferGeometry();g.setAttribute('position',F(p,3));g.setAttribute('normal',F(nn,3));g.setAttribute('color',F(c,3));g.setIndex(ix);return g}
function cards(n,lean=0){const p=[],nn=[],u=[],ix=[];for(let i=0;i<n;i++){const a=i/n*Math.PI,c=Math.cos(a),s=Math.sin(a),k=p.length/3;for(const[x,y]of[[-.5,0],[.5,0],[.5,1],[-.5,1]]){p.push(x*c-s*lean*y,y,x*s+c*lean*y);nn.push(x*c*1.1,.75,x*s*1.1);u.push(x+.5,y)}ix.push(k,k+1,k+2,k,k+2,k+3)}const g=new THREE.BufferGeometry();g.setAttribute('position',F(p,3));g.setAttribute('normal',F(nn,3));g.setAttribute('uv',F(u,2));g.setIndex(ix);return g}
// a full corn plant: jointed stalk, nine arching leaves, tassel, ear
function corn(R){const p=[],nn=[],c=[],ix=[];const tri=(a,b,d,n,col)=>{const k=p.length/3;for(const[q,m]of[[a,col],[b,col],[d,col]]){p.push(...q);nn.push(...n);c.push(...m)}ix.push(k,k+1,k+2)};const hex=(h,s,l)=>new THREE.Color().setHSL(h/360,s,l).toArray();
 const st=hex(72,.4,.24);for(let i=0;i<3;i++){const a=i*2.094,b=a+2.094,r=.0062,q=(A,y,k)=>[Math.cos(A)*r*k,y,Math.sin(A)*r*k],n=[Math.cos(a+1.05),.25,Math.sin(a+1.05)];tri(q(a,0,1),q(b,0,1),q(a,.9,.6),n,st);tri(q(b,0,1),q(b,.9,.6),q(a,.9,.6),n,st)}
 for(let i=0;i<10;i++){const y0=.1+i*.077,a=i*2.75+R()*.7,L=(.2+R()*.07)*(1-Math.abs(i-4.5)*.055),dx=Math.cos(a),dz=Math.sin(a),low=i<2,col=low?hex(48,.4,.34):hex(84+R()*10,.42,.16+i*.0085);const P=[[0,0,.008],[.3,.075,.019],[.65,.085,.016],[1,.01-R()*.05,0]].map(([t,y,w])=>({x:dx*L*t,y:y0+(low?-y*.6:y),z:dz*L*t,w}));
  const k=p.length/3;P.forEach((q,j)=>{const l=.8+j*.13,C=[col[0]*l,col[1]*l,col[2]*l],up=[dx*(j-1.2)*.35,.9,dz*(j-1.2)*.35];if(q.w){p.push(q.x-dz*q.w,q.y+.006,q.z+dx*q.w,q.x+dz*q.w,q.y+.006,q.z-dx*q.w);nn.push(...up,...up);c.push(...C,...C)}else{p.push(q.x,q.y,q.z);nn.push(...up);c.push(...C)}});ix.push(k,k+1,k+2,k+2,k+1,k+3,k+2,k+3,k+4,k+4,k+3,k+5,k+4,k+5,k+6)}
 const ts=hex(44,.45,.45);for(let i=0;i<5;i++){const a=i*1.257,x=Math.cos(a)*.026,z=Math.sin(a)*.026;tri([-z*.1,.885,x*.1],[z*.1,.885,-x*.1],[x,.99-(i%2)*.02,z],[x*9,.7,z*9],ts)}
 const e=hex(66,.4,.3),sk=hex(26,.5,.2);tri([.004,.42,-.008],[.006,.42,.012],[.034,.53,.002],[.9,.3,0],e);tri([.006,.42,.012],[.004,.42,-.008],[.02,.53,.0],[-.6,.3,.5],e);tri([.03,.52,-.003],[.03,.52,.006],[.045,.548,0],[.7,.6,0],sk);
 const g=new THREE.BufferGeometry();g.setAttribute('position',F(p,3));g.setAttribute('normal',F(nn,3));g.setAttribute('color',F(c,3));g.setIndex(ix);return g}
const Q={low:{g:16,gd:3,t:44,cn:16,cm:110,p:60},medium:{g:21,gd:4.5,t:60,cn:22,cm:150,p:80},high:{g:26,gd:6,t:78,cn:30,cm:210,p:110},ultra:{g:36,gd:7,t:105,cn:40,cm:280,p:150}};
const NEAR={1:['wheat',.98,.8,.4,.42],3:['cotton',1.02,1.05,.62,.6],4:['tuftdry',.5,.8,.5,.3],5:['sorghum',1.45,.72,.48,.62]};
export class Cover{
 constructor(ctx,G,map){this.ctx=ctx;this.G=G;this.map=map;this.sc=ctx.scene;this.build(ctx.quality);this.bus=0}
 setQuality(q){for(const s of this.layers)s.dispose();this.build(q)}
 build(quality){const q=this.q=Q[quality]||Q.high,ctx=this.ctx,G=this.G,map=this.map,T=[0,0,0];const rng=(c,s)=>{const a=ctx.makeRng((Math.imul(c.i,73856093)^Math.imul(c.j,19349663)^s)>>>0);return a};
  const L=[],add=o=>{const s=new Scatter(this.sc,o);L.push(s);return s};this.layers=L;const R0=ctx.makeRng('blades');
  // shared density of turf at a point: patchy, thin near ruts, absent on lots, tracks and water
  const turf=(x,z)=>{const g=G.grass(x,z);if(g<.05)return 0;if(G.road(x,z)<6&&G.roadExact(x,z)<.35)return 0;if(G.rail(x,z)<2.6)return 0;if(G.wet(x,z))return 0;return g};
  const lotted=(x0,z0,s)=>{let n=0;for(const[a,b]of[[0,0],[s,0],[0,s],[s,s],[s/2,s/2]])if(G.lot(x0+a,z0+b))n++;return n};
  const color=(x,z,r)=>{G.tint(x,z,T);const v=.88+r*.4;T[0]*=v*1.12;T[1]*=v*1.2;T[2]*=v*.9;return T};
  const gs=8,gm=Math.ceil(gs*gs*q.gd);
  const height=(x,z)=>{const m=G.masks(x,z,this.M||={});return(.2+.5*noise2(x/23,z/23,71)*noise2(x/7,z/7,72)*1.9)*(1-m.dust*.45)*(1+.25*m.kansas+.2*m.louisiana)*(G.town(x,z)?.5:1)};
  add({name:'grass',size:gs,radius:q.g+3,max:gm,geo:blades(R0,8,.27,.0085,.34),mat:coverMaterial(null,{blade:true,up:.55,name:'grass',fade:[-2,-1,q.g-7,q.g]}),gen:(x0,z0,put,c)=>{const R=rng(c,11),lots=lotted(x0,z0,gs);for(let k=0;k<gm;k++){const x=x0+R()*gs,z=z0+R()*gs,r=R(),s=R(),yaw=R()*6.283;const g=turf(x,z);if(g<r*.95)continue;if(lots&&G.lot(x,z))continue;color(x,z,s);const h=height(x,z)*(.7+s*.6)*(.55+.45*g);put(x,G.h(x,z)-.02,z,h,yaw,T[0],T[1],T[2],0,.75+.4*s,0)}}});
  const ts=16,td=.95,tm=Math.ceil(ts*ts*td);
  add({name:'tufts',size:ts,radius:q.t+4,max:tm,geo:cards(2,.0),mat:coverMaterial(map,{up:.8,name:'tufts',ao:.55,fade:[-2,-1,q.t*.72,q.t]}),gen:(x0,z0,put,c)=>{const R=rng(c,12),lots=lotted(x0,z0,ts),a=cell('tuft'),b=cell('tuftdry');for(let k=0;k<tm;k++){const x=x0+R()*ts,z=z0+R()*ts,r=R(),s=R(),yaw=R()*6.283,e=R();const g=turf(x,z);if(g<.2+r*.75)continue;if(lots&&G.lot(x,z))continue;color(x,z,s);const h=height(x,z)*(1+s*.7);put(x,G.h(x,z)-.03,z,h,yaw,T[0]*1.75,T[1]*1.72,T[2]*1.95,e<.6?a:b,.55+.55*s,0)}}});
  // ---- wild plants by country
  const pc=16,pm=44,C=n=>cell(n);
  add({name:'plants',size:pc,radius:q.p+4,max:pm,geo:cards(3,.0),mat:coverMaterial(map,{up:.5,name:'plants',ao:.5,fade:[-2,-1,q.p*.8,q.p]}),gen:(x0,z0,put,c)=>{const R=rng(c,13);const cx=x0+8,cz=z0+8,m=G.masks(cx,cz,this.M||={}),n=noise2(cx/60,cz/60,81),wd=G.water(cx,cz),lots=lotted(x0,z0,pc),town=G.town(cx,cz);
    const one=(x,z,name,h,w,st,v=1)=>{put(x,G.h(x,z)-.04,z,h,R()*6.283,v,v,v,C(name),w,st)};const pal=[];const P=(name,p,h,w,st)=>pal.push([name,p,h,w,st]);
    if(m.pine>.3||m.ozark>.3||m.ouachita>.3||m.louisiana>.4){P('fern',.09+.12*n,.62,.95,.3);P('bush',.045,1.2,1.35,.5);P('weed',.025,.9,.6,.2)}
    else if(m.west>.4){P('sage',.05+.05*n,.75,1.05,.6);P('yucca',.016,1.35,1.25,.75);P('pear',.018,.75,.95,1);P('weed',.012,.8,.5,.2)}
    else if(m.dust>.4){P('sage',.022,.6,.9,.6);P('weed',.02,.7,.5,.2);P('yucca',.005,1.2,1.1,.75)}
    else{P('weed',.035+.03*n,1,.62,.15);P('bush',.014,1.15,1.3,.5);if(m.kansas+m.iowa+m.missouri>.4)P('sunflower',.0+.1*smooth(.6,.8,n),1.7,1.15,.3);if(m.prairie>.4)P('bluebonnet',.55*smooth(.56,.7,n),.42,.5,.25)}
    for(const[name,p,h,w,st]of pal){const k=p*pc*pc,cnt=Math.floor(k)+(R()<k%1?1:0);for(let i=0;i<cnt;i++){const x=x0+R()*pc,z=z0+R()*pc,s=.7+R()*.6,f=G.field(x,z);if(f&&!(f.type>=6&&(name==='weed'||name==='sage'))){R();continue}if((lots&&G.lot(x,z))||(town&&name!=='weed'&&name!=='bush')||!G.free(x,z,.35))continue;if(!f&&G.grass(x,z)<.12&&m.dust<.4)continue;one(x,z,name,h*s,w*s,st,.85+R()*.3)}}
    // failed and fallow ground: thistle and dead stubble
    const f=G.field(cx,cz);if(f&&f.type>=6&&!orchardOf(f))for(let i=0;i<9;i++){const x=x0+R()*pc,z=z0+R()*pc;if(G.field(x,z)&&R()<.7)one(x,z,f.type===7?(R()<.7?'twig':'weed'):(R()<.6?'weed':'tuftdry'),f.type===7?.42+R()*.3:.5+R()*.4,.5,.2,f.type===7?.9:1)}
    // the roadside ditch is the greenest place in a dry year
    if(!town&&G.road(cx,cz)<14&&m.dust<.5)for(let i=0;i<7;i++){const x=x0+R()*pc,z=z0+R()*pc,e=G.roadExact(x,z);if(e<1.1||e>4.6||(lots&&G.lot(x,z))||!G.free(x,z,.3))continue;one(x,z,R()<.7?'weed':m.kansas>.4?'sunflower':'weed',.6+R()*.6,.5,.15)}
    if(wd<16&&m.dust<.6)for(let i=0;i<30;i++){const x=x0+R()*pc,z=z0+R()*pc,d=G.water(x,z);if(d<.4||d>5+3*n||G.wet(x,z)||R()<.35)continue;if(!G.free(x,z,.3))continue;one(x,z,m.west>.5?'weed':'cattail',1.3+R()*.8,.85,.3)}}});
  // ---- crops. Rows follow the furrows painted on the ground
  const row=(f,x0,z0,S,step,fn)=>{const along=f.rows==='x',u0=along?z0:x0,v0=along?x0:z0;for(let k=Math.ceil((u0-.3)/1.05);k*1.05<u0+S+.3;k++)for(let v=Math.ceil(v0/step)*step;v<v0+S;v+=step){let x=along?v:k*1.05,z=along?k*1.05:v;const w=.12*Math.sin(x*.11+z*.13);if(along)z-=w;else x-=w;if(x<x0||x>=x0+S||z<z0||z>=z0+S)continue;fn(x,z,k)}};
  const fieldsIn=(x0,z0,S)=>{const out=[];const s=S/2;for(let a=0;a<3;a++)for(let b=0;b<3;b++){const f=G.field(x0+a*s,z0+b*s);if(f&&f.type>0&&f.type<6&&!out.includes(f))out.push(f)}return out};
  const vary=(x,z)=>.8+.2*noise2(x/17,z/17,91)+.18*noise2(x/4,z/4,92);
  const cs=8;add({name:'corn',size:cs,radius:q.cn+3,max:128,geo:corn(ctx.makeRng('corn')),mat:coverMaterial(null,{blade:true,crop:true,up:.35,ao:.45,name:'corn',fade:[-2,-1,q.cn-3,q.cn+1]}),gen:(x0,z0,put,c)=>{const R=rng(c,21);for(const f of fieldsIn(x0,z0,cs)){if(f.type!==2)continue;row(f,x0,z0,cs,.5,(x,z)=>{const r=R(),s=R(),j=(R()-.5)*.2;if(r<.05)return;if(f.rows==='x')x+=j;else z+=j;if(G.field(x,z)!==f)return;const h=2.45*f.growth*vary(x,z)*(.9+s*.2);const v=.85+s*.35;put(x,G.h(x,z)-.03,z,h,R()*6.283,v,v,v*.95,0,h,.25)})}}});
  add({name:'crops',size:cs,radius:q.cn+3,max:200,geo:cards(2),mat:coverMaterial(map,{crop:true,up:.45,ao:.42,name:'crops',fade:[-2,-1,q.cn-3,q.cn+1]}),gen:(x0,z0,put,c)=>{const R=rng(c,22);for(const f of fieldsIn(x0,z0,cs)){const d=NEAR[f.type];if(!d)continue;const id=cell(d[0]),step=d[3];const plant=(x,z)=>{const s=R(),yaw=R()*6.283;if(G.field(x,z)!==f)return;const v=.86+s*.3,h=d[1]*vary(x,z)*(.92+s*.16)*(f.type===1?1:.7+.3*f.growth);put(x,G.h(x,z)-.03,z,h,yaw,v,v,v,id,d[2]*(f.type===3?h:1),d[4])};
     if(f.type===1||f.type===4){const n=f.type===1?3:1.6;for(let k=0;k<n*cs*cs;k++)plant(x0+R()*cs,z0+R()*cs)}else row(f,x0,z0,cs,step*1.5,(x,z)=>{if(R()>.04)plant(x+(R()-.5)*.1,z+(R()-.5)*.1)})}}});
  // farther rows as standing strips
  const ss=24,sl=3;const ST={1:['wheatstrip',.98,2],2:['cornstrip',2.45,1],3:['cottonstrip',1,1],5:['sorghumstrip',1.45,1]};
  add({name:'rows',size:ss,radius:q.cm+4,max:Math.ceil(ss/sl+1)*Math.ceil(ss/1.05+2),geo:cards(1),mat:coverMaterial(map,{crop:true,strip:true,up:.62,ao:.4,name:'rows',fade:[q.cn-3,q.cn+1,q.cm*.8,q.cm]}),gen:(x0,z0,put,c)=>{const R=rng(c,23);for(const f of fieldsIn(x0,z0,ss)){const d=ST[f.type];if(!d)continue;const id=cell(d[0]),al=f.rows==='x',yaw=al?0:Math.PI/2;row(f,x0,z0,ss,sl,(x,z,k)=>{const X=al?x+sl/2:x,Z=al?z:z+sl/2;if(k%d[2]&&d[2]>1)return;const e=sl/2;if(G.field(X,Z)!==f||G.field(al?X+e:X,al?Z:Z+e)!==f||G.field(al?X-e:X,al?Z:Z-e)!==f)return;const s=R(),h=d[1]*vary(X,Z)*(f.type===1?1:f.type===2?f.growth:.7+.3*f.growth)*(.94+s*.12),v=.86+s*.26;
     const ya=G.h(al?X-e:X,al?Z:Z+e),yb=G.h(al?X+e:X,al?Z:Z-e);put(X,(ya+yb)/2-.04,Z,h,yaw,v,v,v,id,sl*1.02,f.type===2?.35:.5,(yb-ya)/(sl*1.02)*1)})}}})}
 update(c,ms){if(c.y-this.G.h(c.x,c.z)>160)return;const L=this.layers;for(let i=0;i<L.length;i++)L[i].update(c,ms/L.length+.15)}
 flush(c){for(const l of this.layers)l.update(c,1e5)}
 reset(){for(const l of this.layers)l.reset()}
 stats(){return this.layers.map(l=>l.name+':'+l.g.instanceCount+'/'+l.queue.length).join(' ')}}
