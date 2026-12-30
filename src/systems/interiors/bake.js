// Lamp light and daylight baked per vertex, so a room with a dozen lamps costs no real lights. Channels: lamp rgb, daylight.
import * as THREE from 'three';
import {MAT} from './kit.js';
import {art} from './art.js';
export const U={uIntLamp:{value:1},uIntDay:{value:new THREE.Vector3(.5,.5,.5)},uIntView:{value:new THREE.Color(1,1,1)}};
const SC=10;
export function patch(m,inst){const b=m.onBeforeCompile,key=m.customProgramCacheKey?.bind(m);const old=b?.bind(m);
 m.onBeforeCompile=(s,r)=>{old?.(s,r);Object.assign(s.uniforms,U);s.vertexShader=s.vertexShader.replace('#include <common>','#include <common>\nattribute vec4 aBk;varying vec4 vBk;').replace('#include <begin_vertex>','#include <begin_vertex>\nvBk=aBk*aBk*'+SC.toFixed(1)+';');if(!s.vertexShader.includes('vBk=aBk'))s.vertexShader=s.vertexShader.replace('void main() {','void main() {\nvBk=aBk*aBk*'+SC.toFixed(1)+';').replace('void main(){','void main(){\nvBk=aBk*aBk*'+SC.toFixed(1)+';');
  s.fragmentShader=s.fragmentShader.replace('#include <common>','#include <common>\nvarying vec4 vBk;uniform float uIntLamp;uniform vec3 uIntDay;').replace('#include <emissivemap_fragment>','#include <emissivemap_fragment>\ntotalEmissiveRadiance+=diffuseColor.rgb*.318*(vBk.rgb*uIntLamp+uIntDay*vBk.a);')};
 m.customProgramCacheKey=()=>(key?key():'')+'|intbk';return m}
const own={};
export function material(ctx,k){if(own[k])return own[k];const R=ctx.sys.render?.materials;let m;
 if(k==='em')m=Object.assign(new THREE.MeshBasicMaterial({vertexColors:true}),{name:'interior_lamp'});
 else if(k==='vw'){m=Object.assign(new THREE.MeshBasicMaterial({map:art.texture()}),{name:'interior_view'});m.color=U.uIntView.value}
 else if(k==='fl')m=Object.assign(new THREE.MeshBasicMaterial({vertexColors:true,transparent:true,opacity:.85,depthWrite:false,blending:THREE.AdditiveBlending}),{name:'interior_flame'});
 else if(k==='art')m=patch(Object.assign(new THREE.MeshStandardMaterial({map:art.texture(),roughness:.7,alphaTest:.4}),{name:'interior_art'}));
 else if(k==='gl')m=Object.assign(new THREE.MeshStandardMaterial({vertexColors:true,transparent:true,opacity:.2,roughness:.06,metalness:0,depthWrite:false,side:THREE.DoubleSide}),{name:'interior_glass'});
 else{const d=MAT[k];if(!d)throw new Error('interiors: material '+k);m=patch(R?R.variant(d[0],{vertexColors:true,noWet:true,...d[1],macro:.001}):new THREE.MeshStandardMaterial({vertexColors:true,roughness:k==='ch'||k==='gd'?.3:.8,metalness:k==='ch'||k==='gd'||k==='mt'?.8:0}))}
 return own[k]=m}
// env: {lights,windows:[{x,y,z,nx,nz,area}],rooms:[{L,R,B,F,H}],segs:[[ax,az,bx,bz]],cols}
export function prepare(env){for(const r of env.rooms){r.amb=[0,0,0,0];r.S=2*(r.W*r.D+(r.W+r.D)*env.H)}
 const roomAt=(x,z)=>{for(const r of env.rooms)if(x>=r.L-.07&&x<=r.R+.07&&z>=r.B-.07&&z<=r.F+.07)return r;return null};env.roomAt=roomAt;
 env.L=env.lights.filter(l=>!l.nobake).map(l=>{const c=new THREE.Color(l.color),i=l.intensity,r=roomAt(l.x,l.z),q=[c.r*i,c.g*i,c.b*i];if(r)for(let k=0;k<3;k++)r.amb[k]+=q[k]*9/r.S;return{x:l.x,y:l.y,z:l.z,q,r,R:l.range||11}});
 env.Wn=env.windows.map(w=>{const r=roomAt(w.x+w.nx*.2,w.z+w.nz*.2);if(r)r.amb[3]+=w.area*5/r.S;return{...w,r}});
 // light spills between rooms through doorways
 for(const s of env.gaps||[]){const a=roomAt(s.x-s.nx*.3,s.z-s.nz*.3),b=roomAt(s.x+s.nx*.3,s.z+s.nz*.3);if(a&&b&&a!==b)(env.join||=[]).push([a,b,s.w*2])}
 for(const[a,b,A]of env.join||[])for(let k=0;k<4;k++){const x=a.amb[k],y=b.amb[k];a.amb[k]+=y*Math.min(.3,A*3/a.S);b.amb[k]+=x*Math.min(.3,A*3/b.S)}
 env.floor=env.cols.filter(c=>c.tag!=='wall'&&(c.type==='cylinder'?c.y:c.y-c.hy)<.3);return env}
const cross=(ax,az,bx,bz,s)=>{const dx=bx-ax,dz=bz-az,ex=s[2]-s[0],ez=s[3]-s[1],d=dx*ez-dz*ex;if(Math.abs(d)<1e-9)return false;const t=((s[0]-ax)*ez-(s[1]-az)*ex)/d,u=((s[0]-ax)*dz-(s[1]-az)*dx)/d;return t>.001&&t<.999&&u>=0&&u<=1};
const v=new THREE.Vector3(),n=new THREE.Vector3(),o4=[0,0,0,0];
export function shade(env,x,y,z,nx,ny,nz,out=o4){const r=env.roomAt(x+nx*.09,z+nz*.09);let a=0,b=0,c=0,d=0;
 for(const l of env.L){let dx=l.x-x,dy=l.y-y,dz=l.z-z;const q=dx*dx+dy*dy+dz*dz;if(q>l.R*l.R)continue;if(l.r!==r||!r){let hit=false;for(const s of env.segs)if(cross(x+nx*.09,z+nz*.09,l.x,l.z,s)){hit=true;break}if(hit)continue}const m=Math.sqrt(q)||1,f=1-q/(l.R*l.R);const e=Math.max(0,((dx*nx+dy*ny+dz*nz)/m*.8+.2))*f*f/(q+.22);a+=l.q[0]*e;b+=l.q[1]*e;c+=l.q[2]*e}
 for(const w of env.Wn){if(w.r!==r)continue;const dx=w.x-x,dy=w.y-y,dz=w.z-z,q=dx*dx+dy*dy+dz*dz,m=Math.sqrt(q)||1,cw=Math.max(0,-(dx*w.nx+dz*w.nz)/m),cs=Math.max(0,(dx*nx+dy*ny+dz*nz)/m*.85+.15);d+=w.area*cw*cs/(q+w.area*.5+.3)*1.6}
 let ao=1;if(r){a+=r.amb[0];b+=r.amb[1];c+=r.amb[2];d+=r.amb[3];const P=(q,k)=>{if(k<.5)ao*=1-.38*Math.exp(-Math.max(0,q)/.2)};const X=Math.abs(nx),Z=Math.abs(nz),Y=Math.abs(ny);P(x-r.L,X);P(r.R-x,X);P(z-r.B,Z);P(r.F-z,Z);P(y,Y);P(env.H-y,Y)}
 if(ny>.9&&y<.05)for(const k of env.floor){let s;if(k.type==='cylinder')s=Math.hypot(x-k.x,z-k.z)-k.r;else{const X=x-k.x,Z=z-k.z,C=Math.cos(k.h),S=Math.sin(k.h);s=Math.max(Math.abs(X*C-Z*S)-k.hx,Math.abs(X*S+Z*C)-k.hz)}if(s<.8)ao*=1-.6*Math.exp(-Math.max(0,s)/.2)}
 out[0]=a*ao;out[1]=b*ao;out[2]=c*ao;out[3]=d*ao;return out}
const enc=e=>Math.min(65535,Math.sqrt(Math.max(0,e)/SC)*65535)|0;
// M: optional {x,y,z,h} pose of a moving part inside the level
export function meshes(ctx,kit,env,o={}){const g=new THREE.Group(),M=o.pose,c0=M?Math.cos(M.h):1,s0=M?Math.sin(M.h):0;for(const[k,P]of kit.parts){if(!P.i.length)continue;const b=new THREE.BufferGeometry(),N=P.p.length/3;b.setAttribute('position',new THREE.BufferAttribute(new Float32Array(P.p),3));const q=new Int8Array(N*4);for(let i=0;i<N;i++){q[i*4]=P.n[i*3]*127;q[i*4+1]=P.n[i*3+1]*127;q[i*4+2]=P.n[i*3+2]*127}b.setAttribute('normal',new THREE.BufferAttribute(q,4,true));
  if(k!=='art'&&k!=='vw'){const K=k==='em'?5:1;b.setAttribute('color',new THREE.BufferAttribute(new Float32Array(K===1?P.c:P.c.map(c=>c*K)),3))}b.setAttribute('uv',new THREE.BufferAttribute(new Float32Array(P.u),2));b.setIndex(N>65535?new THREE.BufferAttribute(new Uint32Array(P.i),1):new THREE.BufferAttribute(new Uint16Array(P.i),1));
  if(!['em','vw','fl','gl'].includes(k)){const B=new Uint16Array(N*4);for(let i=0;i<N;i++){let x=P.p[i*3],y=P.p[i*3+1],z=P.p[i*3+2],nx=P.n[i*3],ny=P.n[i*3+1],nz=P.n[i*3+2];if(M){const X=x*c0+z*s0,Z=-x*s0+z*c0,A=nx*c0+nz*s0,C=-nx*s0+nz*c0;x=X+M.x;y+=M.y;z=Z+M.z;nx=A;nz=C}const e=shade(env,x,y,z,nx,ny,nz);B[i*4]=enc(e[0]);B[i*4+1]=enc(e[1]);B[i*4+2]=enc(e[2]);B[i*4+3]=enc(e[3])}b.setAttribute('aBk',new THREE.BufferAttribute(B,4,true))}
  b.computeBoundingSphere();const m=new THREE.Mesh(b,material(ctx,k)),solid=!['em','gl','fl','art','vw'].includes(k);m.name='int:'+k;m.receiveShadow=solid;m.castShadow=!!o.shadow&&solid;if(k==='gl')m.renderOrder=3;if(k==='fl')m.renderOrder=4;if(!o.top)m.userData.noTop=true;g.add(m)}
 return g}
// Copies of a Blender model, lit by the same bake (one value per copy).
export async function modelMeshes(ctx,name,list,env){const a=await ctx.assets.load('furniture/'+name);if(!a)return null;a.scene.updateMatrixWorld(true);const g=new THREE.Group(),m4=new THREE.Matrix4(),w=new THREE.Matrix4();
 a.scene.traverse(q=>{if(!q.isMesh||/_LOD\d|^col_/.test(q.name)||/_LOD\d|^col_/.test(q.parent?.name||''))return;const src=q.material,mat=src.userData.intBk||=patch(Object.assign(src.clone(),{name:src.name}));const geo=q.geometry.clone(),im=new THREE.InstancedMesh(geo,mat,list.length),B=new Uint16Array(list.length*4);
  list.forEach((p,i)=>{m4.makeRotationY(p.h).setPosition(p.x,p.y,p.z);w.multiplyMatrices(m4,q.matrixWorld);im.setMatrixAt(i,w);const e=[0,0,0,0];for(const[nx,ny,nz]of[[0,1,0],[.7,.2,.7],[-.7,.2,.7],[.7,.2,-.7]]){const s=shade(env,p.x,p.y+.7,p.z,nx,ny,nz);for(let k=0;k<4;k++)e[k]+=s[k]/4}for(let k=0;k<4;k++)B[i*4+k]=enc(e[k])});
  geo.setAttribute('aBk',new THREE.InstancedBufferAttribute(B,4,true));im.receiveShadow=true;im.castShadow=false;im.userData.noTop=true;im.computeBoundingSphere();g.add(im)});return g}
