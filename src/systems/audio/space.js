import {listener} from './voices.js';
// Works out what kind of space the listener is in: one ray a frame around the horizon and up, plus what other systems know.
const DIR=[];for(let i=0;i<8;i++){const a=i/8*Math.PI*2;DIR.push([Math.sin(a),.05,Math.cos(a)])}DIR.push([0,1,0],[.5,.86,0]);
export class Space{
 constructor(S){this.S=S;this.hit=DIR.map(()=>60);this.i=0;this.inside=false;this.roof=0;this.name='open';this.o=null;this.d=null;this.cool=0;this.encl=0}
 // 0 clear .. 1 fully behind something
 occlusion(p){const c=this.S.ctx,ph=c.sys.physics;if(!ph?.raycast)return 0;const V=c.THREE.Vector3;this.a||=new V();this.b||=new V();this.opt||={entities:false,statics:true,terrain:true};this.a.set(listener.x,listener.y,listener.z);this.b.set(p.x-listener.x,p.y+.3-listener.y,p.z-listener.z);const d=this.b.length();if(d<3)return 0;this.b.multiplyScalar(1/d);
  try{const h=ph.raycast(this.a,this.b,d-1.2,this.opt);if(!h)return 0;const near=d-h.distance;return near<2?.35:h.surface==='glass'?.4:1}catch{return 0}}
 update(dt){const S=this.S,c=S.ctx,ph=c.sys.physics;const l=listener;if(ph?.raycast){const V=c.THREE.Vector3;this.o||=new V();this.d||=new V();this.opt2||={entities:false,statics:true,terrain:false};const D=DIR[this.i];this.o.set(l.x,l.y,l.z);this.d.set(D[0],D[1],D[2]);let h=null;try{h=ph.raycast(this.o,this.d,60,this.opt2)}catch{}this.hit[this.i]=h?h.distance:60;this.i=(this.i+1)%DIR.length}
  if((this.cool-=dt)>0)return;this.cool=.25;const H=this.hit;let near=0,sum=0;for(let i=0;i<8;i++){if(H[i]<25)near++;sum+=H[i]}const mean=sum/8,roof=Math.min(H[8],H[9]);const pl=c.sys.player?.entity?.pos||l;let ins=false;try{ins=!!c.sys.interiors?.isInside?.(pl)}catch{}
  this.inside=ins||(roof<9&&H[8]<12&&H[9]<14&&near>=6);this.encl=near/8;this.roof=roof;let town=null;try{town=c.sys.world?.townAt?.(l.x,l.z)}catch{}this.town=town;const surf=(()=>{try{return c.sys.world?.surfaceAt?.(l.x,l.z)}catch{return null}})();this.surface=surf;
  let n,lv=1;if(this.inside){n=mean>8||roof>5.5?'hall':'room';lv=n==='hall'?.75:.9}else if(S.inCarView){n='car';lv=.7}else if(near>=4&&town){n='street';lv=.85}else if(near>=3){n='street';lv=.5}else if(surf==='grass'&&!town&&(c.sys.world?.regionTrees?.(l.x,l.z)||0)>.4){n='woods';lv=.6}else{n='open';lv=.55}
  if(n===this.want){if(++this.same>=2&&(n!==this.name||lv!==this.lv)){this.name=n;this.lv=lv;S.mixer?.setSpace(n,lv)}}else{this.want=n;this.same=0}}
 tail(){return this.inside?'tail_room':this.name==='street'?'tail_town':'tail_open'}
}
