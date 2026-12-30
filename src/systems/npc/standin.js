import * as THREE from 'three';
import {damp,clamp} from './util.js';
// A plain one-draw-call figure with the rig contract. Only used while the characters system is missing or fails.
const B=[['hips',-1,0,.95,0],['chest',0,0,.2,0],['head',1,0,.42,0],['uaL',1,.2,.3,0],['laL',3,0,-.28,0],['uaR',1,-.2,.3,0],['laR',5,0,-.28,0],['ulL',0,.1,-.03,0],['llL',7,0,-.44,0],['ulR',0,-.1,-.03,0],['llR',9,0,-.44,0]];
const SKIN=[0xd9a883,0xc48c66,0x8a5a3c,0xe3b596,0x6e4630],CLOTH=[0x4a4a50,0x5b5340,0x39434f,0x6a5a45,0x7a3b38,0x55624a,0x7d7058,0x2f3036],DRESS=[0x8a4a4f,0x4f6a7a,0x9a8a5c,0x6b5a7a,0x7f8f6a],HAT=[0x3b3026,0x5a4a38,0x26262a,0x77694e];
let mat;const cache=new Map(),c=new THREE.Color();
function build(look,f){const k=look+(f?'f':'m');if(cache.has(k))return cache.get(k);const r=n=>Math.abs(Math.sin(look*12.9898+n*78.233)*43758.5453)%1,p=(a,n)=>a[Math.floor(r(n)*a.length)];
 const skin=p(SKIN,1),coat=p(f?DRESS:CLOTH,2),legs=f?skin:p(CLOTH,3),hat=p(HAT,4),hair=p([0x2b1e14,0x4a3020,0x7a5a38,0x8f8a84],5),shoe=0x241a12;
 const P=[],N=[],C=[],SI=[],SW=[],I=[],world=[];B.forEach(([,q,x,y,z],i)=>{world[i]=[x+(q<0?0:world[q][0]),y+(q<0?0:world[q][1]),z]});
 const add=(g,col,bone,x,y,z,sx=1,sy=1,sz=1)=>{const b=P.length/3,a=g.attributes.position,n=g.attributes.normal,w=world[bone];c.set(col);for(let i=0;i<a.count;i++){P.push(a.getX(i)*sx+x+w[0],a.getY(i)*sy+y+w[1],a.getZ(i)*sz+z+w[2]);N.push(n.getX(i),n.getY(i),n.getZ(i));C.push(c.r,c.g,c.b);SI.push(bone,0,0,0);SW.push(1,0,0,0)}for(let i=0;i<g.index.count;i++)I.push(g.index.getX(i)+b)};
 const cap=(a,l)=>new THREE.CapsuleGeometry(a,l,3,9),cyl=(a,b,h,s=12)=>new THREE.CylinderGeometry(a,b,h,s),sph=a=>new THREE.SphereGeometry(a,12,9);
 add(cap(.155,.2),coat,1,0,.14,0,f?.95:1.15,1,.75);add(cap(.14,.1),f?coat:legs,0,0,.03,0,1.08,1,.8);add(cyl(.05,.055,.1),skin,1,0,.4,0);add(sph(.105),skin,2,0,.11,.005,.9,1.15,1);add(sph(.112),hair,2,0,.135,-.018,.95,1.1,1);
 if(!f)add(new THREE.BoxGeometry(.09,.26,.02),0xd8cfb8,1,0,.22,.112);add(cyl(f?.1:.095,.112,.1),hat,2,0,.25,0);add(cyl(f?.135:.18,f?.14:.18,.014,16),hat,2,0,.205,.01);if(f)add(cyl(.15,.25,.55),coat,0,0,-.25,0);
 for(const s of[0,2]){add(cap(.05,.2),coat,3+s,0,-.13,0);add(cap(.042,.18),coat,4+s,0,-.11,0);add(sph(.045),skin,4+s,0,-.27,0,.8,1.2,.9);add(cap(.073,.3),legs,7+s,0,-.21,0);add(cap(.055,.3),legs,8+s,0,-.2,0);add(new THREE.BoxGeometry(.085,.075,.25),shoe,8+s,0,-.435,.045)}
 const g=new THREE.BufferGeometry(),set=(n,a,k)=>g.setAttribute(n,new THREE.Float32BufferAttribute(a,k));set('position',P,3);set('normal',N,3);set('color',C,3);g.setAttribute('skinIndex',new THREE.Uint16BufferAttribute(SI,4));set('skinWeight',SW,4);g.setIndex(I);g.boundingSphere=new THREE.Sphere(new THREE.Vector3(0,.9,0),1.6);cache.set(k,g);return g}
const DUR={hit:.35,fire:.16,reload:1.8,melee:.5,die_front:.9,die_back:.9,wave:1.4,talk:2.4,pickup:1.2};
export function standin({gender,seed=0}={}){
 mat||=new THREE.MeshStandardMaterial({vertexColors:true,roughness:.88});const bones=B.map(([n,,x,y,z])=>{const b=new THREE.Bone();b.name=n;b.position.set(x,y,z);return b});B.forEach(([,q],i)=>{if(q>=0)bones[q].add(bones[i])});
 const look=(seed>>>0)%24,root=new THREE.Group(),mesh=new THREE.SkinnedMesh(build(look,gender==='f'),mat);mesh.add(bones[0]);mesh.castShadow=true;mesh.bind(new THREE.Skeleton(bones));root.add(mesh);
 const[hips,chest,head,uaL,laL,uaR,laR,ulL,llL,ulR,llR]=bones,m={speed:0,strafe:0,crouch:0,aim:0,aimPitch:0,air:0,swim:0,limp:0},s={...m};let ph=look,clip=null,ct=0,cd=1,loop=false,end=null,yaw=0,look3=null;const dv=new THREE.Vector3();
 const slots={hand_r:laR,hand_l:laL,back:chest,hip:hips,head};
 return{object3D:root,standin:true,setMotion(o){for(const k in o)if(k in m)m[k]=+o[k]||0},play(n,o={}){if(clip===n&&o.loop)return;clip=n;ct=0;loop=!!o.loop;end=o.onEnd||null;cd=(DUR[n]||1)/(o.speed||1)},stop(n){if(!n||clip===n)clip=null},
  attach(k,o){const p=slots[k]||laR;for(const q of[...p.children])if(q.userData.slot)p.remove(q);if(o){o.userData.slot=true;o.position.set(0,-.29,.02);o.rotation.set(Math.PI/2,0,0);p.add(o)}},setOutfit(){},setMask(){},blood(){},face(){},lookAt(v){look3=v},partAt(p){const y=p.y-root.position.y;return y>1.45?'head':y>.9?'torso':'leg'},
  update(dt){for(const k in s)s[k]=damp(s[k],m[k],11,dt);const v=Math.hypot(s.speed,s.strafe),run=clamp((v-1.7)/4,0,1);ph+=dt*(v<.05?0:3.2+v*1.75)*(s.speed<-.1?-1:1);ct+=dt;const a=clamp(v/1.3,0,1)*(.42+.5*run),sw=Math.sin(ph)*a,cr=s.crouch;
   hips.position.y=.95-.36*cr+Math.abs(Math.cos(ph))*.04*a-.02*a;hips.rotation.set(0,sw*.12,0);chest.rotation.set(.03+run*.22+cr*.5+Math.sin(ct*1.6)*.008,-sw*.2,0);
   ulL.rotation.x=-sw-cr*1.2;ulR.rotation.x=sw-cr*1.2;llL.rotation.x=Math.max(0,Math.cos(ph))*a*(.9+run)+cr*1.8;llR.rotation.x=Math.max(0,-Math.cos(ph))*a*(.9+run)+cr*1.8;
   uaL.rotation.set(sw*.85,0,.1);uaR.rotation.set(-sw*.85,0,-.1);laL.rotation.set(-.2-run*1.1,0,0);laR.rotation.set(-.2-run*1.1,0,0);
   let ty=0;if(look3){dv.copy(look3).sub(root.position);let d=Math.atan2(dv.x,dv.z)-root.rotation.y;d=Math.atan2(Math.sin(d),Math.cos(d));ty=clamp(d,-1.1,1.1)}yaw=damp(yaw,ty,6,dt);head.rotation.set(-chest.rotation.x*.8,yaw,0);
   if(s.aim>.01){const k=s.aim,p=-Math.PI/2-s.aimPitch-chest.rotation.x;uaR.rotation.x=uaR.rotation.x*(1-k)+p*k;uaL.rotation.x=uaL.rotation.x*(1-k)+p*k;uaL.rotation.z=.1-.5*k;laR.rotation.x*=1-k;laL.rotation.x*=1-k}
   if(clip){const t=ct/cd,w=Math.sin(ct*5)*.12;if(clip==='sit'||clip==='drive'){hips.position.y=.5;ulL.rotation.x=ulR.rotation.x=-1.45;llL.rotation.x=llR.rotation.x=1.35;uaL.rotation.x=uaR.rotation.x=clip==='drive'?-1.1:-.5;laL.rotation.x=laR.rotation.x=-.6}
     else if(clip==='die_front'||clip==='die_back'||clip==='sleep'){const k=Math.min(1,t);hips.rotation.x=(clip==='die_front'?1.5:-1.5)*k*k;hips.position.y=.95-.8*k*k;uaL.rotation.z=.9*k;uaR.rotation.z=-1.1*k;llL.rotation.x=.4*k}
     else if(clip==='hands_up'){uaL.rotation.set(-2.7,0,.35);uaR.rotation.set(-2.7,0,-.35);laL.rotation.x=laR.rotation.x=-.5+w*.3}
     else if(clip==='cower'){hips.position.y=.52;ulL.rotation.x=ulR.rotation.x=-1.9;llL.rotation.x=llR.rotation.x=2.3;chest.rotation.x=.75;uaL.rotation.x=uaR.rotation.x=-2.5;laL.rotation.x=laR.rotation.x=-1.7;head.rotation.x=.35}
     else if(clip==='talk'){uaR.rotation.x=-.5+w*2;laR.rotation.x=-1.2+w*3}else if(clip==='wave'){uaR.rotation.set(-2.6,0,-.3+w*2);laR.rotation.x=-.4}else if(clip==='smoke'||clip==='drink'){const k=Math.max(0,Math.sin(ct*.9));uaR.rotation.x=-.4-.5*k;laR.rotation.x=-1-1.3*k}
     else if(clip==='carry'){uaL.rotation.x=uaR.rotation.x=-.7;laL.rotation.x=laR.rotation.x=-1}else if(clip==='write'||clip==='reload'){uaL.rotation.x=uaR.rotation.x=-.6;laL.rotation.x=-1.3;laR.rotation.x=-1.2+w}else if(clip==='crank'||clip==='pickup'){chest.rotation.x=.7+w;uaL.rotation.x=uaR.rotation.x=-1+w*3}
     else if(clip==='melee')uaR.rotation.x=-1.7*Math.sin(Math.min(1,t)*3.1);else if(clip==='dance'){hips.rotation.y=Math.sin(ct*4)*.35;uaL.rotation.x=-1+w*4;uaR.rotation.x=-1-w*4}else if(clip==='beg_'||clip==='point'){uaR.rotation.x=-1.2;laR.rotation.x=-.3}else if(clip==='hit')chest.rotation.x-=.3*Math.sin(Math.min(1,t)*3.1)
     if(t>=1&&!loop){const f=end;end=null;if(!clip.startsWith('die'))clip=null;f?.()}}},
  dispose(){mesh.skeleton.dispose()}}}
