// What the ground is like at a point, read from the world system with cheap fallbacks. Every scatterer asks here, so nothing lands on roads, rails, lots or water.
import {noise2} from '../../core/rng.js';
import {masks} from '../world/gen-terrain.js';
const HALF=3840,CELL=3.75,N=2048;
export const smooth=(a,b,x)=>{const t=Math.min(1,Math.max(0,(x-a)/(b-a)));return t*t*(3-2*t)};
export const clamp=(v,a,b)=>v<a?a:v>b?b:v;
export const h2=(i,j,s=0)=>{let h=Math.imul(i,374761393)+Math.imul(j,668265263)+Math.imul(s,1274126177)|0;h=Math.imul(h^h>>>13,1274126177);h=Math.imul(h^h>>>15,1103515245);return((h^h>>>16)>>>0)/4294967296};
const KEYS=['pine','louisiana','west','dust','kansas','iowa','missouri','oklahoma','prairie','ozark','ouachita'];
export function createGround(ctx){
 const W=ctx.sys.world,cov=W._w?.cover||null,real=!!W.vegetationAt,M={};
 const cidx=(x,z)=>clamp(Math.round((z+HALF)/CELL),0,N-1)*N+clamp(Math.round((x+HALF)/CELL),0,N-1);
 const pads=(W._w?.pads||[]).filter(p=>p.loc).map(p=>({x:p.x,z:p.z,r:p.loc.type==='roadside'||p.loc.type==='bridge'?9:Math.hypot(p.w||24,p.d||24)/2+4}));
 const padGrid=new Map();for(const p of pads){const a=Math.floor((p.x-p.r)/64),b=Math.floor((p.x+p.r)/64),c=Math.floor((p.z-p.r)/64),d=Math.floor((p.z+p.r)/64);for(let i=a;i<=b;i++)for(let j=c;j<=d;j++){const k=i*1000+j;(padGrid.get(k)||padGrid.set(k,[]).get(k)).push(p)}}
 const onPad=(x,z)=>{const l=padGrid.get(Math.floor(x/64)*1000+Math.floor(z/64));if(l)for(const p of l)if((p.x-x)**2+(p.z-z)**2<p.r*p.r)return true;return false};
 const G={W,real,h:(x,z)=>W.heightAt(x,z),onPad,
  road:real?(x,z)=>W.roadDistance(x,z):()=>99,
  // exact distance to the nearest road edge, for things placed close to roads
  roadExact:(x,z)=>{const r=W.nearestRoad?.(x,z);return r?r.dist-(r.width||6)/2:99},
  rail:(x,z)=>W.railDistance?.(x,z)??99,water:(x,z)=>W.waterDistance?.(x,z)??99,wet:(x,z)=>W.waterAt?.(x,z)!=null,
  town:(x,z)=>W.townAt?.(x,z)||null,lot:(x,z)=>W.lotAt?.(x,z)||null,field:real?(x,z)=>W.fieldAt(x,z):()=>null,
  masks:(x,z,o=M)=>{(W.masksAt||masks)(x,z,o);for(const k of KEYS)if(!(o[k]>0))o[k]=0;return o},
  slope:(x,z)=>{const e=2;return Math.hypot(W.heightAt(x+e,z)-W.heightAt(x-e,z),W.heightAt(x,z+e)-W.heightAt(x,z-e))/(2*e)},
  // solid objects may stand here. pad = clear radius around the thing
  free(x,z,pad=.6){if(Math.abs(x)>3600||Math.abs(z)>3600)return false;if(!real)return Math.abs(z-1200)>8;const rd=W.roadDistance(x,z);if(rd<pad+7&&G.roadExact(x,z)<pad+.5)return false;if(G.wet(x,z))return false;if(G.rail(x,z)<pad+3.4)return false;return!W.lotAt(x,z)},
  // 0..1 how much grass grows here
  grass(x,z){if(!cov)return real?W.vegetationAt(x,z).grass:.8;const k=cidx(x,z),s=cov.surf[k];if(s===8||s===7)return 0;const o=k*4,S=cov.splat;return clamp(1-S[o]/255*1.25-S[o+1]/255*.95-S[o+2]/255*1.1-S[o+3]/255*.55,0,1)},
  // linear albedo of the turf shader at this spot, so blades melt into the ground
  tint(x,z,o){if(!cov){o[0]=.27;o[1]=.24;o[2]=.1;return o}const k=cidx(x,z)*4,T=cov.tint,r=(T[k]/255)**2,g=(T[k+1]/255)**2,b=(T[k+2]/255)**2,l=r*.3+g*.59+b*.11;o[0]=l+(r-l)*.74;o[1]=l+(g-l)*.74;o[2]=l+(b-l)*.74;return o}};
 return G}
export {noise2};
