// Where trees stand, how they stream, and what happens when one is hit.
import * as THREE from 'three';
import {SPECIES,buildSpecies,bakeImpostors} from './trees.js';
import {treeMaterial,treeDepth,impostorMaterial} from './mat.js';
import {h2,noise2,smooth,clamp} from './ground.js';
export const TILE=200,ST=8; // record: x y z yaw scale variant tint rank
export const orchardOf=f=>f?f.type===7?h2(Math.round(f.cx),Math.round(f.cz),7)<.34?'dead':null:f.type===6?h2(Math.round(f.cx),Math.round(f.cz),8)<.4?'orchard':null:null:null;
const RANGE={low:{a:22,b:62,c:900},medium:{a:28,b:85,c:1150},high:{a:34,b:115,c:1500},ultra:{a:48,b:165,c:2000}};
export class Forest{
 constructor(ctx,G,map){this.ctx=ctx;this.G=G;this.vars=[];this.first={};for(const k in SPECIES){this.first[k]=this.vars.length;for(let i=0;i<SPECIES[k].n;i++)this.vars.push(buildSpecies(ctx,k,i))}
  this.map=map;this.tiles=new Map();this.gone=new Set();this.queue=[];this.group=new THREE.Group();this.group.name='trees';ctx.scene.add(this.group);this.depth=treeDepth(map);this.imp=null;this.cols=new Map();this.last=new THREE.Vector3(1e9,0,0);this.dirty=true;this.charred=new Set();this.setQuality(ctx.quality)}
 setQuality(q){const r=this.r=RANGE[q]||RANGE.high;const f0=[-2,-1,r.a-3,r.a+3],f1=[r.a-3,r.a+3,r.b-6,r.b+6],f2=[r.b-6,r.b+6,r.c*.92,r.c];
  if(!this.mats){this.mats=[treeMaterial(this.map,f0),treeMaterial(this.map,f1)];const b=bakeImpostors(this.ctx,this.vars,this.map);this.bake=b;this.imat=impostorMaterial(b.rt,this.vars.length,b.uV,{fade:f2});this.quad=new Float32Array([-.5,0,0,.5,0,0,.5,1,0,-.5,1,0].map((v,i)=>i%3===0?v*2:v));
   this.lod=[0,1].map(l=>this.vars.map((v,i)=>{const m=new THREE.InstancedMesh(v.geo[l],this.mats[l],l?48:12);m.instanceColor=new THREE.InstancedBufferAttribute(new Float32Array(m.instanceMatrix.count*3),3);m.count=0;m.visible=false;m.frustumCulled=false;m.castShadow=m.receiveShadow=true;m.customDepthMaterial=this.depth;m.matrixAutoUpdate=false;m.name='tree:'+v.kind+l;m.raycast=()=>{};this.group.add(m);return m}))}
  else{this.mats[0].userData.fade.set(...f0);this.mats[1].userData.fade.set(...f1);this.imat.userData.fade.set(...f2)}this.last.x=1e9}
 // species choice: returns [species, chance]
 pick(x,z,R){const G=this.G,m=G.masks(x,z,this.M||={}),wd=G.water(x,z),n=noise2(x/95,z/95,501),n2=noise2(x/38,z/38,502),grove=smooth(.5,.72,n*.7+n2*.3);const t=G.town(x,z),r=R();
  if(t){const d=Math.hypot(x-t.x,z-t.z)/t.radius;if(d<(t.size==='city'?.6:.3))return['oak',0];const west=m.west>.4,dust=m.dust>.4;return dust?['dead',.05]:west?['mesquite',.09]:[m.pine>.4&&r<.6?'pine':r<.6?'oak':'hardwood',.17]}
  if(wd<30){const near=1-smooth(8,30,wd);if(m.louisiana>.35)return[r<.62?'cypress':r<.85?'hardwood':'oak',.62];if(m.dust>.5)return[r<.55?'cottonwood':'dead',.1*near];if(m.west>.5)return[r<.6?'cottonwood':'mesquite',.26*near+.05];return[r<.66?'cottonwood':r<.85?'hardwood':'oak',.34*near+.2]}
  if(m.pine>.3)return[r<.86?'pine':r<.94?'oak':'hardwood',.9*m.pine*(.5+.5*smooth(.25,.45,n))];
  if(m.ouachita>.3)return[r<.7?'pine':r<.9?'oak':'hardwood',.85*m.ouachita];
  if(m.ozark>.3)return[r<.4?'hardwood':r<.74?'oak':r<.88?'cedar':'pine',.85*m.ozark*(.45+.55*smooth(.25,.5,n))];
  if(m.louisiana>.4)return[r<.45?'hardwood':r<.75?'oak':'pine',.58*(.4+.6*grove+.2)];
  if(m.dust>.4)return[r<.7?'dead':'mesquite',.012+.02*grove];
  if(m.west>.4)return[r<.86?'mesquite':r<.95?'dead':'cedar',.05+.2*grove];
  if(m.missouri>.4)return[r<.5?'oak':r<.86?'hardwood':'cedar',.07+.62*grove];
  if(m.iowa>.4)return[r<.6?'hardwood':'oak',.012+.24*grove*n2];
  if(m.kansas>.4)return[r<.5?'cottonwood':r<.8?'oak':'cedar',.008+.13*grove*n2];
  if(m.oklahoma>.4)return[r<.62?'oak':r<.82?'cedar':'mesquite',.035+.42*grove];
  return[r<.66?'oak':r<.8?'mesquite':r<.9?'cedar':'hardwood',.03+.36*grove]}
 // row by row so a tile never costs a visible hitch
 *gen(t){const G=this.G,R=this.ctx.makeRng('tile'+t.i+'_'+t.j),out=[],S=6.7,n=Math.ceil(TILE/S),x0=t.i*TILE,z0=t.j*TILE;let id=0;
  const put=(x,z,sp,sc,pad=2.6)=>{id++;if(Math.abs(x)>3650||Math.abs(z)>3650)return;if(!G.free(x,z,pad)||G.onPad(x,z)||G.water(x,z)<1.2)return;const sl=G.slope(x,z);if(sl>.75)return;const v=this.first[sp]+Math.floor(R()*SPECIES[sp].n);out.push(x,G.h(x,z)-.06-sl*.35,z,R()*6.283,sc*(.78+R()*.44),v,.86+R()*.28,R())};
  for(let j=0;j<n;j++){for(let i=0;i<n;i++){const x=x0+(i+.08+R()*.84)*S,z=z0+(j+.08+R()*.84)*S;const[sp,p]=this.pick(x,z,R);if(R()>p){id++;continue}if(G.field(x,z)){id++;continue}put(x,z,sp,1,sp==='pine'||sp==='mesquite'||sp==='cedar'?2.4:3.4)}yield}
  if(G.real){ // orchards stand in ruler-straight rows
   const O=7.4;for(let j=Math.ceil(z0/O);j*O<z0+TILE;j++){for(let i=Math.ceil(x0/O);i*O<x0+TILE;i++){const x=i*O,z=j*O,f=G.field(x,z),k=orchardOf(f);if(!k)continue;const r=R();if(k==='dead'){if(r<.8)put(x+(R()-.5)*.6,z+(R()-.5)*.6,'dead',.62,2)}else if(r<.93)put(x+(R()-.5)*.4,z+(R()-.5)*.4,'orchard',1,2)}yield}
   // Osage-orange hedgerows and windbreaks along section lines
   const X=176,Z=138;for(let j=Math.floor(z0/Z);j*Z<z0+TILE;j++){for(let i=Math.floor(x0/X);i*X<x0+TILE;i++)for(const ax of[0,1]){if(h2(i,j,61+ax)>.2)continue;const m=G.masks((i+.5)*X,(j+.5)*Z,{});if(m.dust>.5||m.pine>.4||m.louisiana>.5)continue;const L=ax?Z:X;for(let s=4;s<L;s+=5.2){const x=ax?i*X:i*X+s,z=ax?j*Z+s:j*Z;if(x<x0||x>=x0+TILE||z<z0||z>=z0+TILE)continue;const q=G.field(x+(ax?6:0),z+(ax?0:6))||G.field(x-(ax?6:0),z-(ax?0:6));if(!q||h2(Math.round(x),Math.round(z),3)<.12)continue;put(x+(R()-.5),z+(R()-.5),m.missouri>.4?'hardwood':'oak',.56,2.6)}}yield}}
  t.d=new Float32Array(out);t.n=out.length/ST;for(let k=0;k<t.n;k++)if(this.gone.has(t.key+':'+k))t.d[k*ST+4]=0;this.mesh(t);yield}
 mesh(t){if(!t.n)return;const g=new THREE.InstancedBufferGeometry();g.setAttribute('position',new THREE.BufferAttribute(this.quad,3));g.setIndex([0,1,2,0,2,3]);const p=new Float32Array(t.n*4),q=new Float32Array(t.n*4);let lo=1e9,hi=-1e9;for(let k=0;k<t.n;k++){const o=k*ST,d=t.d;p[k*4]=d[o];p[k*4+1]=d[o+1];p[k*4+2]=d[o+2];p[k*4+3]=d[o+4];q[k*4]=d[o+3];q[k*4+1]=d[o+5];q[k*4+2]=d[o+6];q[k*4+3]=d[o+7];lo=Math.min(lo,d[o+1]);hi=Math.max(hi,d[o+1]+26)}
  g.setAttribute('aP',new THREE.InstancedBufferAttribute(p,4));g.setAttribute('aQ',new THREE.InstancedBufferAttribute(q,4));g.instanceCount=t.n;g.boundingSphere=new THREE.Sphere(new THREE.Vector3((t.i+.5)*TILE,(lo+hi)/2,(t.j+.5)*TILE),Math.hypot(TILE*.72,(hi-lo)/2)+8);
  const m=t.mesh=new THREE.Mesh(g,this.imat);m.matrixAutoUpdate=false;m.receiveShadow=true;m.name='impostors';m.raycast=()=>{};this.group.add(m)}
 want(c){const R=this.r.c,a=Math.floor((c.x-R)/TILE),b=Math.floor((c.x+R)/TILE),e=Math.floor((c.z-R)/TILE),f=Math.floor((c.z+R)/TILE);
  for(let i=a;i<=b;i++)for(let j=e;j<=f;j++){const d=Math.hypot(Math.max(i*TILE-c.x,0,c.x-(i+1)*TILE),Math.max(j*TILE-c.z,0,c.z-(j+1)*TILE));if(d>R)continue;const k=i+'_'+j;let t=this.tiles.get(k);if(!t){t={i,j,key:k,n:0,d:null,mesh:null};t.job=this.gen(t);this.tiles.set(k,t);this.queue.push(t)}t.dist=d}
  for(const[k,t]of this.tiles){const d=Math.hypot(Math.max(t.i*TILE-c.x,0,c.x-(t.i+1)*TILE),Math.max(t.j*TILE-c.z,0,c.z-(t.j+1)*TILE));t.dist=d;if(d>R+TILE*1.5){t.dead=true;if(t.mesh){this.group.remove(t.mesh);t.mesh.geometry.dispose()}this.tiles.delete(k)}}
  this.queue=this.queue.filter(t=>!t.dead).sort((p,q)=>q.dist-p.dist)}
 // ms: time allowed for building tiles this frame
 update(c,ms){const mv=this.last.distanceTo(c);if(mv>40||!this.wc||this.wc.distanceTo(c)>60){(this.wc||=new THREE.Vector3()).copy(c);this.want(c)}
  if(this.queue.length){const t0=performance.now();let near=this.queue.at(-1).dist<this.r.b+20&&mv>200;while(this.queue.length&&(performance.now()-t0<ms||(near&&this.queue.at(-1).dist<this.r.b+20))){const t=this.queue.at(-1);if(t.job.next().done){this.queue.pop();t.job=null;this.dirty=true}}}
  if(mv>5||this.dirty)this.fill(c)}
 fill(c){this.last.copy(c);this.dirty=false;const L=this.lod;for(const l of L)for(const m of l)m.count=0;const Rb=this.r.b+13,Ra=this.r.a+9;
  for(const t of this.tiles.values()){if(!t.d||t.dist>Rb+60)continue;const d=t.d;for(let o=0;o<d.length;o+=ST){const s=d[o+4];if(!s)continue;const x=d[o]-c.x,y=d[o+1]-c.y,z=d[o+2]-c.z,q=x*x+y*y+z*z;if(q>Rb*Rb)continue;if(q<Ra*Ra)this.put(0,d,o);if(q>(this.r.a-9)**2)this.put(1,d,o)}}
  for(const l of L)for(const m of l){m.visible=m.count>0;if(m.count){m.instanceMatrix.clearUpdateRanges();m.instanceMatrix.addUpdateRange(0,m.count*16);m.instanceMatrix.needsUpdate=true;m.instanceColor.clearUpdateRanges();m.instanceColor.addUpdateRange(0,m.count*3);m.instanceColor.needsUpdate=true}}}
 put(l,d,o){const v=d[o+5],m=this.lod[l][v],n=m.count;if(n>=m.instanceMatrix.count){const N=m.instanceMatrix.count*2,a=new THREE.InstancedBufferAttribute(new Float32Array(N*16),16),b=new THREE.InstancedBufferAttribute(new Float32Array(N*3),3);a.array.set(m.instanceMatrix.array);b.array.set(m.instanceColor.array);m.dispose();m.instanceMatrix=a;m.instanceColor=b}
  const s=d[o+4],cy=Math.cos(d[o+3])*s,sy=Math.sin(d[o+3])*s,M=m.instanceMatrix.array,k=n*16;M[k]=cy;M[k+1]=0;M[k+2]=-sy;M[k+3]=0;M[k+4]=0;M[k+5]=s;M[k+6]=0;M[k+7]=0;M[k+8]=sy;M[k+9]=0;M[k+10]=cy;M[k+11]=0;M[k+12]=d[o];M[k+13]=d[o+1];M[k+14]=d[o+2];M[k+15]=1;const c=m.instanceColor.array,t=d[o+6];c[n*3]=c[n*3+1]=c[n*3+2]=t;m.count=n+1}
 // visits every standing tree inside a circle: f(tile,index,offset,distance)
 each(x,z,r,f){for(let i=Math.floor((x-r)/TILE);i<=Math.floor((x+r)/TILE);i++)for(let j=Math.floor((z-r)/TILE);j<=Math.floor((z+r)/TILE);j++){const t=this.tiles.get(i+'_'+j);if(!t?.d)continue;const d=t.d;for(let o=0;o<d.length;o+=ST){if(!d[o+4])continue;const q=Math.hypot(d[o]-x,d[o+2]-z);if(q<r)f(t,o/ST,o,q)}}}
 trunk(t,o){return this.vars[t.d[o+5]].trunk*t.d[o+4]}
 // solid trunks around every player
 collide(players){const P=this.ctx.sys.physics;if(!P?.addStatic)return;const seen=this.seen=(this.seen||0)+1;
  for(const p of players)this.each(p.x,p.z,42,(t,k,o)=>{const id=t.key+':'+k,h=this.cols.get(id);if(h){h.seen=seen;return}const d=t.d,r=this.trunk(t,o),v=this.vars[d[o+5]],small=r<.2;
   this.cols.set(id,{seen,x:d[o],z:d[o+2],h:P.addStatic({type:'cylinder',pos:{x:d[o],y:d[o+1]-.4,z:d[o+2]},radius:Math.max(.1,r),height:Math.min(v.H*d[o+4]*.6,9)+.4,surface:'wood',tag:'tree',...(small?{breakSpeed:5+r*45,onBreak:e=>this.fell(id,e?.dir||{x:0,z:1},Math.min(6,(e?.speed||8)*.25))}:{})})})});
  for(const[id,h]of this.cols)if(h.seen!==seen){let far=true;for(const p of players)if(Math.hypot(p.x-h.x,p.z-h.z)<52){far=false;break}if(far){h.h.remove();this.cols.delete(id)}}}
 loc(id){const[a,k]=id.split(':'),t=this.tiles.get(a);return t?.d&&+k<t.n?{t,k:+k,o:+k*ST}:null}
 remove(id){this.gone.add(id);const h=this.cols.get(id);if(h){h.h.remove();this.cols.delete(id)}const l=this.loc(id);if(!l)return;l.t.d[l.o+4]=0;if(l.t.mesh){const a=l.t.mesh.geometry.attributes.aP;a.array[l.k*4+3]=0;a.needsUpdate=true}this.dirty=true}
 fell(id,dir,speed=1,quiet){const l=this.loc(id);if(!l||!l.t.d[l.o+4]){this.gone.add(id);return}const d=l.t.d.slice(l.o,l.o+ST),v=this.vars[d[5]];this.remove(id);this.onFell?.({id,v,d,dir,speed,quiet,mat:this.mats[0]})}
 // fire kills the crown; the bare trunk stays
 char(id){const l=this.loc(id);if(!l||!l.t.d[l.o+4])return;const d=l.t.d,v=this.vars[d[l.o+5]];const nv=this.first.dead+(l.k%2);d[l.o+4]*=v.kind==='dead'?1:clamp(v.H/this.vars[nv].H*.82,.4,1.7);d[l.o+5]=nv;d[l.o+6]=.13;this.charred.add(id);const g=l.t.mesh?.geometry;if(g){const a=g.attributes.aP,b=g.attributes.aQ;a.array[l.k*4+3]=d[l.o+4];b.array[l.k*4+1]=nv;b.array[l.k*4+2]=.13;a.needsUpdate=b.needsUpdate=true}this.dirty=true}
 stats(){let n=0;for(const t of this.tiles.values())n+=t.n;return{tiles:this.tiles.size,trees:n,near:this.lod[0].reduce((s,m)=>s+m.count,0),mid:this.lod[1].reduce((s,m)=>s+m.count,0),queue:this.queue.length}}}
