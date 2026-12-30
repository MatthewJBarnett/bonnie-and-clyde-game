// Quaternion and vector helpers on flat arrays (no allocation in the hot path).
export const qmul=(o,k,a,i,b,j)=>{const ax=a[i],ay=a[i+1],az=a[i+2],aw=a[i+3],bx=b[j],by=b[j+1],bz=b[j+2],bw=b[j+3];
 o[k]=ax*bw+aw*bx+ay*bz-az*by;o[k+1]=ay*bw+aw*by+az*bx-ax*bz;o[k+2]=az*bw+aw*bz+ax*by-ay*bx;o[k+3]=aw*bw-ax*bx-ay*by-az*bz};
export const qconjmul=(o,k,a,i,b,j)=>{const ax=-a[i],ay=-a[i+1],az=-a[i+2],aw=a[i+3],bx=b[j],by=b[j+1],bz=b[j+2],bw=b[j+3];
 o[k]=ax*bw+aw*bx+ay*bz-az*by;o[k+1]=ay*bw+aw*by+az*bx-ax*bz;o[k+2]=az*bw+aw*bz+ax*by-ay*bx;o[k+3]=aw*bw-ax*bx-ay*by-az*bz};
export const qrot=(o,k,q,i,x,y,z)=>{const qx=q[i],qy=q[i+1],qz=q[i+2],qw=q[i+3],tx=2*(qy*z-qz*y),ty=2*(qz*x-qx*z),tz=2*(qx*y-qy*x);
 o[k]=x+qw*tx+qy*tz-qz*ty;o[k+1]=y+qw*ty+qz*tx-qx*tz;o[k+2]=z+qw*tz+qx*ty-qy*tx};
export const qaxis=(o,k,x,y,z,a)=>{const s=Math.sin(a*.5);o[k]=x*s;o[k+1]=y*s;o[k+2]=z*s;o[k+3]=Math.cos(a*.5)};
export const qnorm=(o,k)=>{const l=1/(Math.hypot(o[k],o[k+1],o[k+2],o[k+3])||1);o[k]*=l;o[k+1]*=l;o[k+2]*=l;o[k+3]*=l};
/** o = nlerp(o, b, t) along the short way */
export const qblend=(o,k,b,j,t)=>{const d=o[k]*b[j]+o[k+1]*b[j+1]+o[k+2]*b[j+2]+o[k+3]*b[j+3],s=d<0?-t:t,u=1-t;o[k]=o[k]*u+b[j]*s;o[k+1]=o[k+1]*u+b[j+1]*s;o[k+2]=o[k+2]*u+b[j+2]*s;o[k+3]=o[k+3]*u+b[j+3]*s;qnorm(o,k)};
/** shortest rotation taking direction a to direction b (need not be unit) */
export const qfromto=(o,k,ax,ay,az,bx,by,bz)=>{const la=Math.hypot(ax,ay,az)||1,lb=Math.hypot(bx,by,bz)||1;ax/=la;ay/=la;az/=la;bx/=lb;by/=lb;bz/=lb;const w=1+ax*bx+ay*by+az*bz;
 if(w<1e-5){o[k]=0;o[k+1]=0;o[k+2]=1;o[k+3]=0;if(Math.abs(az)>.9){o[k]=1;o[k+2]=0}return}
 o[k]=ay*bz-az*by;o[k+1]=az*bx-ax*bz;o[k+2]=ax*by-ay*bx;o[k+3]=w;qnorm(o,k)};
/** rotation whose columns are x,y,z axes given z (forward) and an up hint */
export const qlook=(o,k,zx,zy,zz,ux,uy,uz)=>{let l=1/(Math.hypot(zx,zy,zz)||1);zx*=l;zy*=l;zz*=l;let xx=uy*zz-uz*zy,xy=uz*zx-ux*zz,xz=ux*zy-uy*zx;l=Math.hypot(xx,xy,xz);if(l<1e-4){xx=1;xy=0;xz=0}else{xx/=l;xy/=l;xz/=l}
 const yx=zy*xz-zz*xy,yy=zz*xx-zx*xz,yz=zx*xy-zy*xx;qbasis(o,k,xx,xy,xz,yx,yy,yz,zx,zy,zz)};
export const qbasis=(o,k,a,b,c,d,e,f,g,h,i)=>{ // columns (a,b,c) (d,e,f) (g,h,i)
 const t=a+e+i;let s;if(t>0){s=Math.sqrt(t+1)*2;o[k+3]=s/4;o[k]=(f-h)/s;o[k+1]=(g-c)/s;o[k+2]=(b-d)/s}else if(a>e&&a>i){s=Math.sqrt(1+a-e-i)*2;o[k+3]=(f-h)/s;o[k]=s/4;o[k+1]=(d+b)/s;o[k+2]=(g+c)/s}
 else if(e>i){s=Math.sqrt(1+e-a-i)*2;o[k+3]=(g-c)/s;o[k]=(d+b)/s;o[k+1]=s/4;o[k+2]=(h+f)/s}else{s=Math.sqrt(1+i-a-e)*2;o[k+3]=(b-d)/s;o[k]=(g+c)/s;o[k+1]=(h+f)/s;o[k+2]=s/4}};
export const clamp=(x,a,b)=>x<a?a:x>b?b:x,lerp=(a,b,t)=>a+(b-a)*t,damp=(a,b,k,dt)=>a+(b-a)*(1-Math.exp(-k*dt)),smooth=(a,b,x)=>{x=clamp((x-a)/(b-a),0,1);return x*x*(3-2*x)},wrap=a=>{a%=Math.PI*2;return a>Math.PI?a-2*Math.PI:a<-Math.PI?a+2*Math.PI:a};
