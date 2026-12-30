// Geometry writers. A Writer collects quads/triangles in building-local space and writes world-space vertices.
import * as THREE from 'three';
import {LID,SIZE,SIGN} from './textures.js';
export class Writer{
 constructor(cap=4096){this.n=0;this.ni=0;this.cap=cap;this.pos=new Float32Array(cap*3);this.nor=new Int8Array(cap*4);this.uv=new Float32Array(cap*2);this.col=new Uint8Array(cap*4);this.L=new Uint8Array(cap*4);this.F=new Uint8Array(cap*4);this.idx=new Uint32Array(cap*2);this.xf(0,0,0,0)}
 xf(x,y,z,h){this.ox=x;this.oy=y;this.oz=z;this.c=Math.cos(h);this.s=Math.sin(h);return this}
 grow(){this.cap*=2;for(const k of['pos','nor','uv','col','L','F']){const a=new this[k].constructor(this[k].length*2);a.set(this[k]);this[k]=a}}
 // local -> world
 X(x,z){return this.ox+x*this.c+z*this.s}Z(x,z){return this.oz-x*this.s+z*this.c}
 v(x,y,z,nx,ny,nz,u,v,tint,l,f){if(this.n>=this.cap)this.grow();const i=this.n++,p=i*3,q=i*4;this.pos[p]=this.X(x,z);this.pos[p+1]=y+this.oy;this.pos[p+2]=this.Z(x,z);
  this.nor[q]=(nx*this.c+nz*this.s)*127;this.nor[q+1]=ny*127;this.nor[q+2]=(-nx*this.s+nz*this.c)*127;this.uv[i*2]=u;this.uv[i*2+1]=v;
  this.col[q]=tint>>16&255;this.col[q+1]=tint>>8&255;this.col[q+2]=tint&255;this.col[q+3]=255;
  this.L[q]=l[0];this.L[q+1]=l[1];this.L[q+2]=l[2];this.L[q+3]=l[3];if(f){this.F[q]=f[0];this.F[q+1]=f[1];this.F[q+2]=f[2];this.F[q+3]=f[3]}else this.F[q]=this.F[q+1]=this.F[q+2]=this.F[q+3]=0;return i}
 i(...a){if(this.ni+a.length>this.idx.length){const n=new Uint32Array(this.idx.length*2);n.set(this.idx);this.idx=n}for(const k of a)this.idx[this.ni++]=k}
 // a,b,c,d counter-clockwise from outside; uvs [u0,v0,u1,v1] map a=(u0,v0) b=(u1,v0) c=(u1,v1) d=(u0,v1)
 quad(a,b,c,d,tint,l,uv,f){let ux=b[0]-a[0],uy=b[1]-a[1],uz=b[2]-a[2],vx=d[0]-a[0],vy=d[1]-a[1],vz=d[2]-a[2];if(ux*ux+uy*uy+uz*uz<1e-9){ux=c[0]-d[0];uy=c[1]-d[1];uz=c[2]-d[2]}let nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;const m=Math.hypot(nx,ny,nz)||1;nx/=m;ny/=m;nz/=m;
  const s=this.n;this.v(...a,nx,ny,nz,uv[0],uv[1],tint,l,f);this.v(...b,nx,ny,nz,uv[2],uv[1],tint,l,f);this.v(...c,nx,ny,nz,uv[2],uv[3],tint,l,f);this.v(...d,nx,ny,nz,uv[0],uv[3],tint,l,f);this.i(s,s+1,s+2,s,s+2,s+3);return s}
 // planar polygon (convex), uv from local metres along axes derived from normal
 poly(pts,tint,layer,f){const a=pts[0],b=pts[1],c=pts[2];let ux=b[0]-a[0],uy=b[1]-a[1],uz=b[2]-a[2],vx=c[0]-a[0],vy=c[1]-a[1],vz=c[2]-a[2];let nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;const m=Math.hypot(nx,ny,nz)||1;nx/=m;ny/=m;nz/=m;
  const S=SIZE[LID[layer]]||[1,1],l=[LID[layer],0,0,0];let hx=Math.hypot(nx,nz),tx=1,tz=0;if(hx>.05){tx=nz/hx;tz=-nx/hx}const sx=ny*tz,sy=nz*tx-nx*tz,sz=-ny*tx;const s=this.n;
  for(const p of pts)this.v(p[0],p[1],p[2],nx,ny,nz,(p[0]*tx+p[2]*tz)/S[0],(p[0]*sx+p[1]*sy+p[2]*sz)/(S[1]||S[0]),tint,l,f);for(let k=1;k<pts.length-1;k++)this.i(s,s+k,s+k+1)}
 // axis-aligned local box. faces string subset of 'fblrtd' (front +z, back, left -x, right +x, top, down)
 box(x0,y0,z0,x1,y1,z1,layer,tint,faces='fblrt',f){const id=LID[layer],S=SIZE[id]||[1,1],su=1/S[0],sv=1/(S[1]||(y1-y0)),l=[id,0,0,0],w=x1-x0,d=z1-z0;
  const V0=S[1]?y0*sv:0,V1=S[1]?y1*sv:1;
  for(const k of faces){if(k==='f')this.quad([x0,y0,z1],[x1,y0,z1],[x1,y1,z1],[x0,y1,z1],tint,l,[x0*su,V0,x1*su,V1],f);else if(k==='b')this.quad([x1,y0,z0],[x0,y0,z0],[x0,y1,z0],[x1,y1,z0],tint,l,[-x1*su,V0,-x0*su,V1],f);
   else if(k==='r')this.quad([x1,y0,z1],[x1,y0,z0],[x1,y1,z0],[x1,y1,z1],tint,l,[-z1*su,V0,-z0*su,V1],f);else if(k==='l')this.quad([x0,y0,z0],[x0,y0,z1],[x0,y1,z1],[x0,y1,z0],tint,l,[z0*su,V0,z1*su,V1],f);
   else if(k==='t')this.quad([x0,y1,z1],[x1,y1,z1],[x1,y1,z0],[x0,y1,z0],tint,l,[x0*su,-z1*su,x1*su,-z0*su],f);else this.quad([x0,y0,z0],[x1,y0,z0],[x1,y0,z1],[x0,y0,z1],tint,l,[x0*su,z0*su,x1*su,z1*su],f)}}
 // vertical cylinder / cone frustum
 cyl(x,y,z,r0,r1,h,seg,layer,tint,cap='t',f){const id=LID[layer],S=SIZE[id]||[1,1],l=[id,0,0,0],cu=Math.max(1,Math.round(2*Math.PI*Math.max(r0,r1)/S[0]))/seg,sl=(r0-r1)/h,m=1/Math.hypot(1,sl),s=this.n;
  for(let i=0;i<=seg;i++){const a=i/seg*Math.PI*2,c=Math.sin(a),e=Math.cos(a);this.v(x+c*r0,y,z+e*r0,c*m,sl*m,e*m,i*cu,0,tint,l,f);this.v(x+c*r1,y+h,z+e*r1,c*m,sl*m,e*m,i*cu,h/(S[1]||S[0]),tint,l,f)}
  for(let i=0;i<seg;i++){const a=s+i*2;this.i(a,a+2,a+3,a,a+3,a+1)}
  for(const k of cap){const yy=k==='t'?y+h:y,r=k==='t'?r1:r0,ny=k==='t'?1:-1,c0=this.v(x,yy,z,0,ny,0,x/S[0],z/S[0],tint,l,f),st=this.n;for(let i=0;i<=seg;i++){const a=i/seg*Math.PI*2;const px=x+Math.sin(a)*r,pz=z+Math.cos(a)*r;this.v(px,yy,pz,0,ny,0,px/S[0],pz/S[0],tint,l,f)}for(let i=0;i<seg;i++)k==='t'?this.i(c0,st+i,st+i+1):this.i(c0,st+i+1,st+i)}}
 // square beam between two local points
 beam(p,q,t,layer,tint,sides=4,f){let dx=q[0]-p[0],dy=q[1]-p[1],dz=q[2]-p[2];const len=Math.hypot(dx,dy,dz)||1;dx/=len;dy/=len;dz/=len;let ax=0,ay=1,az=0;if(Math.abs(dy)>.9){ax=1;ay=0}let ux=ay*dz-az*dy,uy=az*dx-ax*dz,uz=ax*dy-ay*dx;const m=Math.hypot(ux,uy,uz);ux/=m;uy/=m;uz/=m;const wx=dy*uz-dz*uy,wy=dz*ux-dx*uz,wz=dx*uy-dy*ux;
  const id=LID[layer],S=SIZE[id]||[1,1],l=[id,0,0,0],r=t/2*(sides===4?1.414:1),s=this.n;const off=sides===4?Math.PI/4:0;
  for(let i=0;i<sides;i++){const a=i/sides*6.28319+off,b=(i+1)/sides*6.28319+off,ca=Math.cos(a)*r,sa=Math.sin(a)*r,cb=Math.cos(b)*r,sb=Math.sin(b)*r,mx=Math.cos((a+b)/2),my=Math.sin((a+b)/2),nx=ux*mx+wx*my,ny=uy*mx+wy*my,nz=uz*mx+wz*my,k=this.n;
   this.v(p[0]+ux*ca+wx*sa,p[1]+uy*ca+wy*sa,p[2]+uz*ca+wz*sa,nx,ny,nz,0,0,tint,l,f);this.v(p[0]+ux*cb+wx*sb,p[1]+uy*cb+wy*sb,p[2]+uz*cb+wz*sb,nx,ny,nz,t/S[0],0,tint,l,f);
   this.v(q[0]+ux*cb+wx*sb,q[1]+uy*cb+wy*sb,q[2]+uz*cb+wz*sb,nx,ny,nz,t/S[0],len/S[0],tint,l,f);this.v(q[0]+ux*ca+wx*sa,q[1]+uy*ca+wy*sa,q[2]+uz*ca+wz*sa,nx,ny,nz,0,len/S[0],tint,l,f);this.i(k,k+1,k+2,k,k+2,k+3)}return s}
 ball(x,y,z,r,layer,tint,f,seg=8,rings=5,sy=1){const l=[LID[layer],0,0,0],s=this.n;for(let j=0;j<=rings;j++){const b=j/rings*Math.PI,cy=-Math.cos(b),sr=Math.sin(b);for(let i=0;i<=seg;i++){const a=i/seg*6.28319,c=Math.sin(a)*sr,e=Math.cos(a)*sr;this.v(x+c*r,y+cy*r*sy,z+e*r,c,cy,e,i/seg,j/rings,tint,l,f)}}
  const w=seg+1;for(let j=0;j<rings;j++)for(let i=0;i<seg;i++){const a=s+j*w+i;this.i(a,a+1,a+w+1,a,a+w+1,a+w)}}
 sign(a,b,c,d,rect,f,brick=0){return this.quad(a,b,c,d,0xffffff,[SIGN,brick,0,0],rect,f)}
 geometry(){const g=new THREE.BufferGeometry(),n=this.n,A=(a,k,z)=>new THREE.BufferAttribute(a.slice(0,n*k),k,z);g.setAttribute('position',A(this.pos,3,false));g.setAttribute('normal',A(this.nor,4,true));g.setAttribute('uv',A(this.uv,2,false));g.setAttribute('color',A(this.col,4,true));g.setAttribute('aL',A(this.L,4,false));g.setAttribute('aF',A(this.F,4,false));
  g.setIndex(new THREE.BufferAttribute(this.idx.slice(0,this.ni),1));g.computeBoundingSphere();g.computeBoundingBox();return g}
}
// Both: forwards primitive calls to detail and simple writers.
export class Both{constructor(d,s){this.d=d;this.s=s}}
for(const k of['quad','poly','box','cyl','beam','ball','sign'])Both.prototype[k]=function(...a){this.s[k](...a);return this.d[k](...a)};
