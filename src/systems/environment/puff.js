// Baked cauliflower relief for dust walls and shelf clouds: spheres heaped on spheres. RG = slope, B = height, A = crease shading. Tiles.
import * as THREE from 'three';
let tex=null;
export function puffTexture(ctx){if(tex)return tex;const N=512,H=new Float32Array(N*N),A=new Float32Array(N*N).fill(1),r=ctx.makeRng('puffs');
 for(const[c,amp,ao]of[[5,.2,.55],[11,.095,.5],[25,.042,.4],[52,.018,.3]]){const px=[],py=[],pr=[];for(let i=0;i<c*c;i++){px.push(.5+(r()-.5)*.85);py.push(.5+(r()-.5)*.85);pr.push(.62+r()*.42)}
  for(let y=0;y<N;y++)for(let x=0;x<N;x++){const u=x/N*c,v=y/N*c,iu=Math.floor(u),iv=Math.floor(v);let h=0;for(let j=-1;j<=1;j++)for(let i=-1;i<=1;i++){const k=((iv+j+c)%c)*c+(iu+i+c)%c,dx=iu+i+px[k]-u,dy=iv+j+py[k]-v,q=pr[k]*pr[k]-dx*dx-dy*dy;if(q>0){const s=Math.sqrt(q);if(s>h)h=s}}
   const o=y*N+x;H[o]+=h*amp;const e=Math.min(1,h/.55);A[o]*=1-ao*(1-e)*(1-e)}}
 const d=new Uint8Array(N*N*4),at=(x,y)=>H[((y+N)%N)*N+(x+N)%N];for(let y=0;y<N;y++)for(let x=0;x<N;x++){const o=(y*N+x)*4,gx=(at(x+1,y)-at(x-1,y))*N/2,gy=(at(x,y+1)-at(x,y-1))*N/2;d[o]=Math.max(0,Math.min(255,128+gx*42));d[o+1]=Math.max(0,Math.min(255,128+gy*42));d[o+2]=Math.min(255,H[o/4]/.36*255);d[o+3]=A[o/4]*255}
 tex=new THREE.DataTexture(d,N,N);tex.wrapS=tex.wrapT=THREE.RepeatWrapping;tex.minFilter=THREE.LinearMipmapLinearFilter;tex.magFilter=THREE.LinearFilter;tex.generateMipmaps=true;tex.anisotropy=4;tex.needsUpdate=true;return tex}
