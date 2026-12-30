import * as THREE from 'three';
export const TAU=Math.PI*2;
export const clamp=(v,a,b)=>v<a?a:v>b?b:v;
export const damp=(a,b,k,dt)=>a+(b-a)*(1-Math.exp(-k*dt));
export const wrap=a=>{a=(a+Math.PI)%TAU;if(a<0)a+=TAU;return a-Math.PI};
export const turn=(a,b,max)=>{const d=wrap(b-a);return a+clamp(d,-max,max)};
export const V=(x=0,y=0,z=0)=>new THREE.Vector3(x,y,z);
export const dist=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
export const headingTo=(a,b)=>Math.atan2(b.x-a.x,b.z-a.z);
export const pick=a=>a[Math.floor(Math.random()*a.length)];
export const rnd=(a,b)=>a+Math.random()*(b-a);
export const chance=p=>Math.random()<p;
export const round=(v,k=100)=>Math.round(v*k)/k;
// weights: [[item,weight],...]
export function weighted(list,r=Math.random()){let t=0;for(const[,w]of list)t+=w;r*=t;for(const[k,w]of list)if((r-=w)<=0)return k;return list[list.length-1][0]}
