import * as THREE from 'three';
import {damp,clamp} from './util.js';
// A jointed stand-in with the same interface as characters.create(); used only when that system is missing or fails.
const LOOK={clyde:{suit:0x3b3a40,shirt:0xd8cfb8,skin:0xd9a883,hair:0x3a2416,hat:0x4b4038},bonnie:{suit:0x7a2f35,shirt:0xe2d6bd,skin:0xe3b596,hair:0xb98545,hat:0x7a2f35,skirt:true},other:{suit:0x5b5340,shirt:0xcfc4a4,skin:0xcf9d78,hair:0x2b1e14,hat:0x3b3026}};
const cache=new Map();
const mat=c=>cache.get(c)||cache.set(c,new THREE.MeshStandardMaterial({color:c,roughness:.85})).get(c);
export function fallbackRig(id){
  const L=LOOK[id]||LOOK.other,root=new THREE.Group(),hips=new THREE.Group();hips.position.y=.94;root.add(hips);
  const mesh=(g,c,x,y,z,parent)=>{const m=new THREE.Mesh(g,mat(c));m.position.set(x,y,z);m.castShadow=true;parent.add(m);return m};
  const cap=(r,l)=>new THREE.CapsuleGeometry(r,l,4,10);
  const torso=new THREE.Group();hips.add(torso);
  const chest=mesh(cap(.165,.3),L.suit,0,.3,0,torso);chest.scale.set(1.12,1,.78);mesh(new THREE.BoxGeometry(.11,.3,.03),L.shirt,0,.36,.12,torso);mesh(new THREE.BoxGeometry(.035,.24,.02),0x5a1e1e,0,.34,.142,torso);
  const head=new THREE.Group();head.position.y=.68;torso.add(head);mesh(new THREE.SphereGeometry(.115,16,12),L.skin,0,.07,0,head).scale.set(.9,1.15,1);mesh(new THREE.SphereGeometry(.122,14,10,0,7,0,1.6),L.hair,0,.09,-.015,head);
  mesh(new THREE.CylinderGeometry(.1,.115,.11,16),L.hat,0,.21,0,head);mesh(new THREE.CylinderGeometry(L.skirt?.13:.19,L.skirt?.13:.19,.015,20),L.hat,0,.165,.01,head);
  const limb=(x,y,p,r,len,c,end)=>{const a=new THREE.Group();a.position.set(x,y,0);p.add(a);mesh(cap(r,len-.06),c,0,-len/2,0,a);const b=new THREE.Group();b.position.y=-len;a.add(b);mesh(cap(r*.85,len-.06),c,0,-len/2,0,b);const e=new THREE.Group();e.position.y=-len;b.add(e);end(e);return{a,b,e}};
  const hand=e=>mesh(new THREE.SphereGeometry(.05,8,6),L.skin,0,-.03,0,e),foot=e=>mesh(new THREE.BoxGeometry(.1,.08,.26),0x241a12,0,0,.05,e);
  const aL=limb(.23,.52,torso,.052,.28,L.suit,hand),aR=limb(-.23,.52,torso,.052,.28,L.suit,hand),lL=limb(.1,0,hips,.072,.43,L.suit,foot),lR=limb(-.1,0,hips,.072,.43,L.suit,foot);
  if(L.skirt)mesh(new THREE.CylinderGeometry(.17,.27,.62,16),L.suit,0,-.25,0,hips);
  const slots={hand_r:aR.e,hand_l:aL.e,back:torso,hip:hips,head};
  const m={speed:0,strafe:0,crouch:0,aim:0,aimPitch:0,air:0,swim:0,limp:0},s={...m};let ph=0,clip=null,ct=0,cEnd=null,cLoop=false,cDur=.6;
  const DUR={climb:.9,hit:.35,fire:.18,reload:1.4,melee:.5,die_front:1,die_back:1,wave:1.2,talk:2};
  const rig={object3D:root,fallback:true,setMotion(o){for(const k in o)m[k]=+o[k]||0},
    play(c,o={}){if(clip===c&&o.loop)return;clip=c;ct=0;cEnd=o.onEnd||null;cLoop=!!o.loop;cDur=(DUR[c]||.8)/(o.speed||1)},stop(c){if(!c||clip===c)clip=null},
    attach(slot,o){const p=slots[slot]||slots.hand_r;for(const c of [...p.children])if(c.userData.slot)p.remove(c);if(o){o.userData.slot=1;p.add(o)}},setOutfit(){},setMask(on){rig.mask??=mesh(new THREE.BoxGeometry(.2,.12,.12),0x7c1f1c,0,.02,.06,head);rig.mask.visible=!!on},blood(){},face(){},lookAt(){},
    partAt(p){const y=p.y-root.position.y;return y>1.5?'head':y>.9?'torso':'leg'},
    update(dt){for(const k in s)s[k]=damp(s[k],m[k],k==='speed'?12:10,dt);const v=Math.hypot(s.speed,s.strafe),run=clamp((v-1.6)/4.5,0,1);ph+=dt*(v*1.9+(s.swim?3:0));ct+=dt;
      const sw=Math.sin(ph)*clamp(v/1.6,0,1)*(.45+.55*run)*Math.sign(s.speed+.01),cr=s.crouch;
      hips.position.y=.94-.34*cr+Math.abs(Math.cos(ph))*.045*clamp(v,0,1);hips.rotation.set(0,0,0);torso.rotation.set(.05+run*.22+cr*.5,0,0);
      lL.a.rotation.x=-sw-cr*1.15;lR.a.rotation.x=sw-cr*1.15;lL.b.rotation.x=Math.max(0,sw)*1.1+cr*1.7+run*.3;lR.b.rotation.x=Math.max(0,-sw)*1.1+cr*1.7+run*.3;lL.e.rotation.x=lR.e.rotation.x=-cr*.55;
      aL.a.rotation.set(sw*.9,0,.1);aR.a.rotation.set(-sw*.9,0,-.1);aL.b.rotation.x=aR.b.rotation.x=-.25-run*1.1;head.rotation.x=-torso.rotation.x*.8;
      if(s.aim>.01){const a=s.aim,p=-Math.PI/2-s.aimPitch-torso.rotation.x;aR.a.rotation.x=aR.a.rotation.x*(1-a)+p*a;aL.a.rotation.x=aL.a.rotation.x*(1-a)+p*a;aL.a.rotation.z=.1-.45*a;aR.a.rotation.z=-.1+.12*a;aR.b.rotation.x*=1-a;aL.b.rotation.x*=1-a}
      if(s.air>.5){lL.a.rotation.x=-.9;lL.b.rotation.x=1.2;lR.a.rotation.x=.2;lR.b.rotation.x=.6;aL.a.rotation.z=.9;aR.a.rotation.z=-.9}
      if(s.swim>.05){hips.rotation.x=1.25*s.swim*clamp(v,.35,1);torso.rotation.x=-.2;aL.a.rotation.x=-2.4+Math.sin(ph)*1.2;aR.a.rotation.x=-2.4-Math.sin(ph)*1.2}
      if(clip){const t=ct/cDur;if(clip==='sit'||clip==='drive'){hips.position.y=.5;lL.a.rotation.x=lR.a.rotation.x=-1.4;lL.b.rotation.x=lR.b.rotation.x=1.2;aL.a.rotation.x=aR.a.rotation.x=clip==='drive'?-1.1:-.5}
        else if(clip.startsWith('die')||clip==='sleep'){const k=Math.min(1,t);hips.rotation.x=(clip==='die_front'?1:-1)*1.5*k;hips.position.y=.94-.8*k}
        else if(clip==='climb'){aL.a.rotation.x=aR.a.rotation.x=-2.6+t*2;lL.a.rotation.x=-1.2*Math.sin(t*3.1);lL.b.rotation.x=1.3*Math.sin(t*3.1)}
        else if(clip==='melee')aR.a.rotation.x=-1.6*Math.sin(Math.min(1,t)*3.1);else if(clip==='hands_up')aL.a.rotation.x=aR.a.rotation.x=-2.8;else if(clip==='crank'||clip==='pickup')torso.rotation.x=.9;
        if(t>=1&&!cLoop&&!clip.startsWith('die')){clip=null;cEnd?.()}else if(t>=1&&cEnd){const f=cEnd;cEnd=null;f()}}},
    dispose(){root.traverse(o=>o.geometry?.dispose())}};
  return rig}
