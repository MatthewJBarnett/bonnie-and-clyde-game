import * as THREE from 'three';
// Fits garments to a body and merges everything one person wears into a single skinned geometry with three index LODs.
export class Builder{
 constructor(D){this.D=D;this.bodies=new Map();this.cache=new Map();this.tick=0}
 /** body id 'm1' or a blend 'm1+m3@0.35' */
 body(id){let b=this.bodies.get(id);if(b)return b;const D=this.D,n=D.man.nbase,[a,rest]=id.split('+');let c=null,t=0;if(rest){const q=rest.split('@');c=q[0];t=+q[1]}
  const pa=D.people[a],m=D.mean[pa.g],da=D.delta(a),P=new Float32Array(n*3),J=new Float32Array(pa.j);const dc=c&&D.people[c].g===pa.g?D.delta(c):null;
  for(let k=0;k<3;k++)for(let i=0,o=k*n;i<n;i++,o++)P[i*3+k]=(m[o]+(dc?da[o]*(1-t)+dc[o]*t:da[o]))*1e-4;
  if(dc)for(let i=0;i<J.length;i++)J[i]=J[i]*(1-t)+D.people[c].j[i]*t;
  const N=new Float32Array(D.man.nbody*3),T=D.bodyTris;for(let i=0;i<T.length;i+=3)addNormal(P,N,T[i],T[i+1],T[i+2]);normalise(N);
  b={id,g:pa.g,P,N,J,top:dc?pa.top*(1-t)+D.people[c].top*t:pa.top};this.bodies.set(id,b);if(this.bodies.size>48)this.bodies.delete(this.bodies.keys().next().value);return b}
 /** list: piece names; cut: {k,s} hides hair above a hat line */
 get(bodyId,list,cut,lodList=[0,1,2]){const key=bodyId+'|'+list.join(',')+'|'+(cut?cut.join(','):'')+'|'+lodList;let g=this.cache.get(key);if(g){g.refs++;g.used=++this.tick;return g}
  g=this.build(bodyId,list,cut,lodList);g.key=key;g.refs=1;g.used=++this.tick;this.cache.set(key,g);if(this.cache.size>90)this.evict();return g}
 release(g){if(g)g.refs--}
 evict(){const a=[...this.cache.values()].filter(g=>g.refs<=0).sort((a,b)=>a.used-b.used);for(let i=0;i<a.length&&this.cache.size>70;i++){this.cache.delete(a[i].key);a[i].geos.forEach(x=>x.dispose())}}
 build(bodyId,list,cut,lodList){const D=this.D,B=this.body(bodyId),ps=list.map(n=>{const p=D.pieces[n];if(!p)throw new Error('characters: unknown piece '+n);return p});let ns=0;const ni=lodList.map(()=>0);
  for(const p of ps){ns+=p.ns;lodList.forEach((l,i)=>ni[i]+=p.lods[l].length)}
  const pos=new Float32Array(ns*3),nor=new Int8Array(ns*4),uv=new Uint16Array(ns*2),cuv=new Int16Array(ns*2),att=new Uint8Array(ns*4),si=new Uint8Array(ns*4),sw=new Uint8Array(ns*4),idx=ni.map(n=>ns>65535?new Uint32Array(n):new Uint16Array(n)),at=lodList.map(()=>0);let o=0,minY=0;
  const eyeY=B.J[D.idx.eye_l*3+1],hz=B.J[D.idx.head*3+2]+.022;
  ps.forEach((p,pi)=>{const V=new Float32Array(p.nv*3),N=new Float32Array(p.nv*3),P=B.P,isHair=list[pi].startsWith('hair_');let sx=1,sy=1,sz=1;
   if(p.scale){const f=(s,k)=>Math.abs(P[s[0]*3+k]-P[s[1]*3+k])/s[2];sx=f(p.scale[0],0);sy=f(p.scale[1],1);sz=f(p.scale[2],2)}
   if(p.body)for(let i=0;i<p.nv;i++){const a=p.refs[i*3]*3,j=i*3;V[j]=P[a];V[j+1]=P[a+1];V[j+2]=P[a+2];if(a<D.man.nbody*3){N[j]=B.N[a];N[j+1]=B.N[a+1];N[j+2]=B.N[a+2]}else N[j+2]=1}
   else{for(let i=0;i<p.nv;i++){const j=i*3,a=p.refs[j]*3,b=p.refs[j+1]*3,c=p.refs[j+2]*3,u=p.w[j]/8192,v=p.w[j+1]/8192,w=p.w[j+2]/8192;
     V[j]=P[a]*u+P[b]*v+P[c]*w+p.off[j]*1e-5*sx;V[j+1]=P[a+1]*u+P[b+1]*v+P[c+1]*w+p.off[j+1]*1e-5*sy;V[j+2]=P[a+2]*u+P[b+2]*v+P[c+2]*w+p.off[j+2]*1e-5*sz}
    const T=p.lods[0],s=p.svi;for(let i=0;i<T.length;i+=3)addNormal(V,N,s[T[i]],s[T[i+1]],s[T[i+2]]);normalise(N)}
   let hide=null;
   if(isHair&&cut){hide=new Uint8Array(p.nv);const[h,sl,shr]=cut;for(let i=0;i<p.nv;i++){const j=i*3,y=eyeY+h+sl*(V[j+2]-hz);if(V[j+1]>y){hide[i]=V[j+1]>y+.03?1:0;const d=V[j+1]-y;V[j+1]=y+Math.min(d,.02)*.3;const q=1-shr*Math.min(1,d/.02);V[j]*=q;V[j+2]=hz+(V[j+2]-hz)*q}}}
   for(let i=0;i<p.ns;i++){const v=p.svi[i],a=v*3,k=o+i;pos[k*3]=V[a];pos[k*3+1]=V[a+1];pos[k*3+2]=V[a+2];if(V[a+1]<minY)minY=V[a+1];nor[k*4]=N[a]*127;nor[k*4+1]=N[a+1]*127;nor[k*4+2]=N[a+2]*127;
    uv[k*2]=p.uv[i*2];uv[k*2+1]=p.uv[i*2+1];cuv[k*2]=p.cuv[i*2];cuv[k*2+1]=p.cuv[i*2+1];for(let q=0;q<4;q++){att[k*4+q]=p.att[i*4+q];si[k*4+q]=p.si[v*4+q];sw[k*4+q]=p.sw[v*4+q]}}
   lodList.forEach((l,li)=>{const T=p.lods[l],I=idx[li];let w=at[li];for(let i=0;i<T.length;i+=3){if(hide&&hide[p.svi[T[i]]]&&hide[p.svi[T[i+1]]]&&hide[p.svi[T[i+2]]])continue;I[w++]=T[i]+o;I[w++]=T[i+1]+o;I[w++]=T[i+2]+o}at[li]=w});o+=p.ns});
  const A={position:new THREE.BufferAttribute(pos,3),normal:new THREE.BufferAttribute(nor,4,true),uv:new THREE.BufferAttribute(uv,2,true),aCuv:new THREE.BufferAttribute(cuv,2,true),aPart:new THREE.BufferAttribute(att,4),skinIndex:new THREE.BufferAttribute(si,4),skinWeight:new THREE.BufferAttribute(sw,4,true)};
  const geos=idx.map((I,i)=>{const g=new THREE.BufferGeometry();for(const k in A)g.setAttribute(k,A[k]);g.setIndex(new THREE.BufferAttribute(I.subarray(0,at[i]),1));g.boundingSphere=new THREE.Sphere(new THREE.Vector3(0,1,0),1.6);g.boundingBox=new THREE.Box3(new THREE.Vector3(-1,-.2,-1),new THREE.Vector3(1,2.1,1));return g});
  return{geos,body:B,sole:-minY,verts:ns,tris:at.map(n=>n/3)}}
}
function addNormal(P,N,a,b,c){a*=3;b*=3;c*=3;const ux=P[b]-P[a],uy=P[b+1]-P[a+1],uz=P[b+2]-P[a+2],vx=P[c]-P[a],vy=P[c+1]-P[a+1],vz=P[c+2]-P[a+2],x=uy*vz-uz*vy,y=uz*vx-ux*vz,z=ux*vy-uy*vx;N[a]+=x;N[a+1]+=y;N[a+2]+=z;N[b]+=x;N[b+1]+=y;N[b+2]+=z;N[c]+=x;N[c+1]+=y;N[c+2]+=z}
function normalise(N){for(let i=0;i<N.length;i+=3){const l=1/(Math.hypot(N[i],N[i+1],N[i+2])||1);N[i]*=l;N[i+1]*=l;N[i+2]*=l}}
