import * as THREE from 'three';
export const TAU=Math.PI*2;
export const clamp=(v,a,b)=>v<a?a:v>b?b:v;
export const lerp=(a,b,t)=>a+(b-a)*t;
export const damp=(a,b,k,dt)=>a+(b-a)*(1-Math.exp(-k*dt));
export const approach=(a,b,d)=>a<b?Math.min(b,a+d):Math.max(b,a-d);
export const wrap=a=>{a=(a+Math.PI)%TAU;if(a<0)a+=TAU;return a-Math.PI};
export const dampAngle=(a,b,k,dt)=>a+wrap(b-a)*(1-Math.exp(-k*dt));
export const smooth=t=>t*t*(3-2*t);
export const easeOut=t=>1-(1-t)*(1-t)*(1-t);
export const V=(x=0,y=0,z=0)=>new THREE.Vector3(x,y,z);
export const dist2D=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
export const headingTo=(a,b)=>Math.atan2(b.x-a.x,b.z-a.z);
export const setText=(el,t)=>{if(el&&el._t!==t){el._t=t;el.textContent=t}};
// Finite and inside the map, whatever another system hands us.
export const finite=v=>Number.isFinite(v.x)&&Number.isFinite(v.y)&&Number.isFinite(v.z);
