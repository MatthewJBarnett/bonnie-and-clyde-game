// Continuous-LOD quadtree over the height grid. Each node is a 32x32 patch; vertices morph to the parent's shape before the switch, and skirts hide the rest.
import * as THREE from 'three';
import {N,CELL,HALF,W1} from './params.js';
import {clamp} from './gen-terrain.js';
const Q=32,V=Q+1,LEVELS=7,K={low:2,medium:2.3,high:2.6,ultra:3.4};
export function createTerrain(ctx,W,mats){const H=W.H,group=new THREE.Group();group.name='terrain';ctx.scene.add(group);
 let k=K[ctx.quality]||2.5;const materials=[];const setK=()=>{for(let l=0;l<LEVELS;l++){const S=Q*CELL*(1<<l),end=k*2*S;const m=materials[l]||=mats.terrain(0,1);m.userData.own.uMorph.value.set(l===LEVELS-1?1e8:end*.78,l===LEVELS-1?2e8:end*.98)}};setK();
 // index: patch plus skirt
 const ix=[];for(let j=0;j<Q;j++)for(let i=0;i<Q;i++){const a=j*V+i;ix.push(a,a+V,a+1,a+1,a+V,a+V+1)}
 const rim=[];for(let i=0;i<Q;i++)rim.push(i);for(let j=0;j<Q;j++)rim.push(j*V+Q);for(let i=Q;i>0;i--)rim.push(Q*V+i);for(let j=Q;j>0;j--)rim.push(j*V);
 for(let i=0;i<rim.length;i++){const a=rim[i],b=rim[(i+1)%rim.length],c=V*V+i,d=V*V+(i+1)%rim.length;ix.push(a,b,c,b,d,c)}
 const index=new THREE.BufferAttribute(new Uint16Array(ix),1),VN=V*V+rim.length,pool=[];let built=0,frame=0;const all=[];
 const alloc=()=>{if(pool.length)return pool.pop();const g=new THREE.BufferGeometry();g.setIndex(index);g.setAttribute('position',new THREE.BufferAttribute(new Float32Array(VN*3),3));g.setAttribute('normal',new THREE.BufferAttribute(new Int8Array(VN*4),4,true));g.setAttribute('aDelta',new THREE.BufferAttribute(new Float32Array(VN),1));g.boundingSphere=new THREE.Sphere();g.boundingBox=new THREE.Box3();const m=new THREE.Mesh(g,materials[0]);m.receiveShadow=true;m.matrixAutoUpdate=false;m.name='terrain';m.userData.noRoof=true;group.add(m);return m};
 const node=(l,i,j)=>{const S=Q*CELL*(1<<l);let lo=1e9,hi=-1e9;const st=1<<l;for(let b=0;b<=Q;b+=l<2?1:2)for(let a=0;a<=Q;a+=l<2?1:2){const h=H[(j*Q+b)*st*W1+(i*Q+a)*st];if(h<lo)lo=h;if(h>hi)hi=h}return{l,i,j,S,x:i*S-HALF,z:j*S-HALF,lo,hi,mesh:null,kids:null,used:0}};
 const root=node(LEVELS-1,0,0);if(Q*(1<<(LEVELS-1))!==N)throw Error('lod');
 const kids=n=>n.kids||=[0,1,2,3].map(q=>node(n.l-1,n.i*2+(q&1),n.j*2+(q>>1)));
 function build(n){const m=alloc(),g=m.geometry,p=g.attributes.position.array,no=g.attributes.normal.array,de=g.attributes.aDelta.array,st=1<<n.l,i0=n.i*Q*st,j0=n.j*Q*st,cx=n.x+n.S/2,cz=n.z+n.S/2;
  const h=(a,b)=>H[clamp(j0+b*st,0,N)*W1+clamp(i0+a*st,0,N)];let q=0;
  for(let b=0;b<V;b++)for(let a=0;a<V;a++,q++){const y=h(a,b);p[q*3]=n.x+a*st*CELL-cx;p[q*3+1]=y;p[q*3+2]=n.z+b*st*CELL-cz;const nx=h(a-1,b)-h(a+1,b),nz=h(a,b-1)-h(a,b+1),ny=2*st*CELL,l=127/Math.sqrt(nx*nx+ny*ny+nz*nz);no[q*4]=nx*l;no[q*4+1]=ny*l;no[q*4+2]=nz*l;
    de[q]=a&1?(b&1?(h(a+1,b-1)+h(a-1,b+1))/2-y:(h(a-1,b)+h(a+1,b))/2-y):b&1?(h(a,b-1)+h(a,b+1))/2-y:0}
  const drop=1.5+st*CELL*.35;rim.forEach((r,i)=>{const o=V*V+i;p[o*3]=p[r*3];p[o*3+1]=p[r*3+1]-drop;p[o*3+2]=p[r*3+2];for(let c=0;c<3;c++)no[o*4+c]=no[r*4+c];de[o]=de[r]});
  for(const a of['position','normal','aDelta'])g.attributes[a].needsUpdate=true;g.boundingBox.min.set(-n.S/2,n.lo-drop,-n.S/2);g.boundingBox.max.set(n.S/2,n.hi,n.S/2);g.boundingBox.getBoundingSphere(g.boundingSphere);
  m.position.set(cx,0,cz);m.updateMatrix();m.updateMatrixWorld(true);m.material=materials[n.l];n.mesh=m;m.visible=false;all.push(n);built++}
 const D=(n,c)=>{const dx=Math.max(n.x-c.x,0,c.x-n.x-n.S),dz=Math.max(n.z-c.z,0,c.z-n.z-n.S),dy=Math.max(n.lo-c.y,0,c.y-n.hi);return Math.sqrt(dx*dx+dy*dy+dz*dz)};
 let budget=0;const sel=(n,c)=>{if(n.l>0&&D(n,c)<k*n.S){const ch=kids(n);let ready=true;for(const q of ch)if(!q.mesh&&!(q.l>0&&D(q,c)<k*q.S)){if(budget>0){build(q);budget--}else ready=false}
   if(ready){for(const q of ch)sel(q,c);return}}
  if(!n.mesh)build(n);n.used=frame;if(!n.mesh.visible)n.mesh.visible=true};
 // horizon apron so the playfield never ends in a visible edge
 {const pos=[],idx=[],col=[],nn=48;const ring=[[HALF-60,0],[HALF+900,1],[HALF+3200,2],[HALF+7000,3]];const side=(f)=>{const base=pos.length/3;for(const[r,q]of ring)for(let i=0;i<=nn;i++){const t=(i/nn*2-1);const[x,z]=f(r,t*r);const ex=clamp(x,-HALF+61,HALF-61),ez=clamp(z,-HALF+61,HALF-61),h=W.heightAt(ex,ez);pos.push(x,q===0?h-2.5:h*(1-q*.15)+q*4+Math.sin(x*.0021+z*.0013)*9*q,z);const L=.95-.08*q,I=(clamp(Math.round((ez+HALF)/CELL),0,N-1)*N+clamp(Math.round((ex+HALF)/CELL),0,N-1))*4,T=W.cover.tint;col.push((T[I]/255)**2*L,(T[I+1]/255)**2*L,(T[I+2]/255)**2*L)}
   for(let r=0;r<3;r++)for(let i=0;i<nn;i++){const a=base+r*(nn+1)+i,b=a+nn+1;idx.push(a,b,a+1,a+1,b,b+1)}};
  side((r,t)=>[t,r]);side((r,t)=>[-t,-r]);side((r,t)=>[r,-t]);side((r,t)=>[-r,t]);const g=new THREE.BufferGeometry();g.setAttribute('position',new THREE.Float32BufferAttribute(pos,3));g.setAttribute('color',new THREE.Float32BufferAttribute(col,3));g.setIndex(idx);g.computeVertexNormals();const m=new THREE.Mesh(g,new THREE.MeshStandardMaterial({vertexColors:true,roughness:1}));m.name='horizon';m.receiveShadow=false;group.add(m)}
 const last=new THREE.Vector3(1e9,0,0);let pending=true;
 return{group,materials,setQuality(q){k=K[q]||2.5;setK();last.x=1e9},stats:()=>({nodes:all.length,visible:all.filter(n=>n.mesh?.visible).length,built}),
  update(c){const d=last.distanceTo(c);if(d<4&&!pending)return;const jump=d>220;last.copy(c);frame++;for(const n of all)if(n.mesh.visible)n.mesh.visible=false;budget=jump?1e4:24;sel(root,c);pending=budget<=0;
   if(all.length>620)for(let i=all.length-1;i>=0;i--){const n=all[i];if(frame-n.used>40){n.mesh.visible=false;pool.push(n.mesh);n.mesh=null;all[i]=all[all.length-1];all.pop()}}},
  // terrain changed inside a circle (craters etc.): rebuild affected patches
  invalidate(x,z,r){for(let i=all.length-1;i>=0;i--){const n=all[i];if(x+r<n.x||x-r>n.x+n.S||z+r<n.z||z-r>n.z+n.S)continue;pool.push(n.mesh);n.mesh.visible=false;n.mesh=null;all[i]=all[all.length-1];all.pop()}last.x=1e9}}}
