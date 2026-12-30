// Procedural texture array shared by every building: one material, one draw call per chunk.
// Array A: albedo.rgb (sRGB) + tint mask. Array B: normal.xy, roughness, glass mask (window layers) or metalness.
import * as THREE from 'three';
const H=(x,y,s)=>{let h=Math.imul(x,374761393)+Math.imul(y,668265263)+Math.imul(s,1274126177)|0;h=Math.imul(h^h>>>13,1274126177);h=Math.imul(h^h>>>15,1911520717);return((h^h>>>16)>>>0)/4294967296};
// Tileable value noise: u,v in 0..1, p cells per tile.
const N=(u,v,px,py,s)=>{let x=u*px,y=v*py;const X=Math.floor(x),Y=Math.floor(y),f=x-X,g=y-Y,a=f*f*(3-2*f),b=g*g*(3-2*g),x0=((X%px)+px)%px,x1=(x0+1)%px,y0=((Y%py)+py)%py,y1=(y0+1)%py;
 return(H(x0,y0,s)*(1-a)+H(x1,y0,s)*a)*(1-b)+(H(x0,y1,s)*(1-a)+H(x1,y1,s)*a)*b};
const F=(u,v,p,s,o=4)=>{let t=0,a=.5,n=0;for(let i=0;i<o;i++){t+=a*N(u,v,p,p,s+i);n+=a;a*=.5;p*=2}return t/n};
const cl=(x,a=0,b=1)=>x<a?a:x>b?b:x,ss=(a,b,x)=>{x=cl((x-a)/(b-a));return x*x*(3-2*x)},mix=(a,b,t)=>a+(b-a)*t;
// o: r,g,b albedo; t tint mask; h height (texels); q roughness; m glass mask / metalness
const set=(o,g,t=1,h=0,q=.85,m=0)=>{o.r=o.g=o.b=g;o.t=t;o.h=h;o.q=q;o.m=m};
const rect=(u,v,a,b,c,d)=>u>a&&u<c&&v>b&&v<d;
// Glazed grid: returns true if on glass; writes muntin relief. panes across nx, ny within [a,c]x[b,d]
const panes=(u,v,a,b,c,d,nx,ny,bw,bh)=>{if(!rect(u,v,a,b,c,d))return false;const x=(u-a)/(c-a)*nx,y=(v-b)/(d-b)*ny,fx=(x-Math.floor(x))*(c-a)/nx,fy=(y-Math.floor(y))*(d-b)/ny,w=(c-a)/nx,h=(d-b)/ny;
 const ex=(Math.floor(x)>0?bw/2:0),ex2=(Math.floor(x)<nx-1?bw/2:0),ey=(Math.floor(y)>0?bh/2:0),ey2=(Math.floor(y)<ny-1?bh/2:0);return fx>=ex&&fx<=w-ex2&&fy>=ey&&fy<=h-ey2};
const frame=(o,u,v,glass,s=0)=>{const n=F(u,v,8,70+s,4);if(glass){set(o,.1,0,-7,.07,1)}else{set(o,.86+.12*n,1,0,.6+.2*n,0)}};
const plank=(o,u,v,n,s,{gap=.05,wear=.3,horiz=false,base=.75,knots=true})=>{const a=horiz?v:u,b=horiz?u:v,i=Math.floor(a*n),f=a*n-i,r=H(i,0,s);
 const g=N(b,a,3,n*9,s+3)*.5+N(b,a,9,n*22,s+4)*.5,gr=.5+.5*Math.sin((g*7+a*n*5+r*9)*2.2);let c=base*(.8+.28*r)*(1-.22*gr*wear-.2*wear*F(u,v,6,s+9));
 const edge=f<gap||f>1-gap;let h=edge?-6:Math.sin(f*Math.PI)*.8+gr*.5;if(edge)c*=.35;
 const jy=H(i,7,s),dj=Math.abs(b-jy);if(dj<.0025){c*=.4;h-=4}if(knots&&H(i,Math.floor(b*4),s+20)>.82){const ky=b*4-Math.floor(b*4)-.5,kx=f-.5,k=Math.hypot(kx*.9,ky*2.2/ (n/4));if(k<.13){c*=.55+k*2;}}
 set(o,c,1,h,.88);if(Math.abs(dj-.012)<.003&&Math.abs(Math.abs(f-.5)-.25)<.035){o.r=.35;o.g=.25;o.b=.2;o.t=0}};
export const LAYERS=[];export const LID={};export const SIZE=[];
const L=(name,size,fn)=>{LID[name]=LAYERS.length;LAYERS.push(fn);SIZE.push(size)}; // size: metres per tile, [u,v]; 0 = uv is 0..1 across the quad
L('brick',[1.6,1.6],(u,v,o)=>{const R=24,C=8,y=v*R,j=Math.floor(y),hd=j%6===5,cn=hd?C*2:C,x=u*cn+(j&1?.5:0),i=((Math.floor(x)%cn)+cn)%cn,fx=x-Math.floor(x),fy=y-j,mx=hd?.1:.05,my=.15;
 const w=(N(u,v,64,64,5)-.5)*.05,e=Math.min((fx-w)/mx,(1-fx+w)/mx,(fy-w)/my,(1-fy+w)/my),r=H(i,j,1),r2=H(i,j,2),n=F(u,v,32,3,3);
 if(e<1){set(o,.6+.2*n,.25,-3.5,.96);o.b*=.93}else{const c=.66+.3*r+.18*(n-.5)-(r2>.93?.28:0);set(o,c,1,cl(e-1,0,1.4)+n*1.2+(r-.5),.86);if(r2>.84){o.r*=1.06;o.g*=.9;o.b*=.86}}});
L('stone',[2.4,2.4],(u,v,o)=>{const R=6,y=v*R,j=Math.floor(y),C=3,x=u*C+(j&1?.5:0),i=((Math.floor(x)%C)+C)%C,fx=x-Math.floor(x),fy=y-j,e=Math.min(fx/.012,(1-fx)/.012,fy/.03,(1-fy)/.03),n=F(u,v,12,11,5);
 if(e<1)set(o,.5,.7,-3,.95);else set(o,.78+.12*H(i,j,4)+.2*(n-.5),1,cl(e-1,0,1.5)+n*1.6,.85)});
L('clap',[2,1.6],(u,v,o)=>{const R=12,y=v*R,j=Math.floor(y),f=y-j,g=N(u,v,5,96,21),p=F(u,v,5,23,5),jx=H(j,1,24);let c=.88+.08*H(j,0,22)-.07*g;let h=(1-f)*7+g*.7;if(f>.93){c*=.45;h=0}else if(f<.06)c*=.9;
 if(Math.abs(u-jx)<.0018){c*=.55;h-=2}set(o,c,1,h,.78);if(p>.66&&g>.35){const k=ss(.66,.76,p);o.r=mix(c,.5,k);o.g=mix(c,.45,k);o.b=mix(c,.39,k);o.t=1-k*.8;o.h-=k;o.q=.93}});
L('board',[2.4,2.4],(u,v,o)=>plank(o,u,v,12,31,{wear:.95,base:.72}));
L('plankh',[2.4,2.4],(u,v,o)=>plank(o,u,v,14,41,{wear:.8,base:.74,horiz:true}));
L('shingle',[1.6,1.6],(u,v,o)=>{const R=10,y=v*R,j=Math.floor(y),f=y-j,C=9,x=u*C+H(j,0,50)*3,i=((Math.floor(x)%C)+C)%C,fx=x-Math.floor(x),r=H(i,j,51),n=F(u,v,40,52,2);const lo=.06+.1*r;
 let c=.62+.3*r+.22*(n-.5),h=(1-f)*5+n;if(fx<.05||fx>.96){c*=.45;h-=3}if(f>1-.08)c*=.55;if(f<lo&&r>.7){c*=.6;h-=2}set(o,c,1,h,.93)});
L('corr',[1.2,2.4],(u,v,o)=>{const k=Math.cos(u*Math.PI*2*16),r=F(u,v,5,61,5),st=N(u,v,48,3,64),rust=ss(.5,.68,r*.72+st*.36-(v>.94||v<.03?-.1:0));let c=.7+.1*k+.12*(r-.5);set(o,c,1,k*4.2,.5,.55);
 if(v<.012){o.r=o.g=o.b=.35;o.h-=3}o.r=mix(o.r,.43,rust);o.g=mix(o.g,.24,rust);o.b=mix(o.b,.14,rust);o.t=1-rust*.85;o.q=mix(.5,.95,rust);o.m=mix(.55,.05,rust)});
L('tar',[4,4],(u,v,o)=>{const n=F(u,v,64,71,3),b=F(u,v,4,74,4),s=Math.abs(((v*4)%1)-.5)>.485;set(o,.27+.16*n+.12*(b-.5)-(s?.1:0),1,n*2+(s?2:0),.97)});
L('plaster',[3,3],(u,v,o)=>{const n=F(u,v,10,81,5),b=F(u,v,3,86,3),k=Math.abs(F(u,v,5,88,4)-.5);let c=.84+.14*(n-.5)-.1*ss(.55,.8,b);if(k<.004)c*=.78;set(o,c,1,n*2.4-(k<.005?1.5:0),.93)});
L('concrete',[3,3],(u,v,o)=>{const n=F(u,v,48,91,3),b=F(u,v,4,94,5);const s=Math.abs(((v*2.5)%1)-.5)>.49;set(o,.68+.13*(n-.5)+.26*(b-.5)-(s?.1:0),1,n*1.4-(s?2:0),.93)});
L('walk',[3,3],(u,v,o)=>{const fx=(u*2)%1,fy=(v*2)%1,i=Math.floor(u*2),j=Math.floor(v*2),e=Math.min(fx,1-fx,fy,1-fy),n=F(u,v,64,101,3),b=F(u,v,4,104,5),k=Math.abs(F(u,v,3,108,5)-.52);let c=.66+.09*H(i,j,103)+.12*(n-.5)+.24*(b-.5),h=n;
 if(e<.012){c*=.55;h-=3}if(k<.0045&&H(i,j,105)>.4){c*=.5;h-=3}if(H(Math.floor(u*60),Math.floor(v*60),106)>.997)c*=.6;set(o,c,1,h,.92)});
L('trim',[1.2,1.2],(u,v,o)=>{const n=N(u,v,40,4,111)*.5+F(u,v,8,112,4)*.5;set(o,.9+.12*(n-.5),1,n*.8,.68);if(F(u,v,6,116,4)>.72){o.r*=.7;o.g*=.66;o.b*=.6}});
L('metal',[1.2,1.2],(u,v,o)=>{const n=F(u,v,8,121,5),r=ss(.63,.72,n);set(o,.85+.1*(n-.5),1,-r,.42+.2*n,.25);o.r=mix(o.r,.4,r);o.g=mix(o.g,.23,r);o.b=mix(o.b,.14,r);o.t=1-r;o.q=mix(o.q,.92,r)});
L('rust',[1.6,1.6],(u,v,o)=>{const n=F(u,v,6,131,5),g=F(u,v,40,136,2);set(o,1,0,n*2+g,.92,.15);o.r=.36+.24*n+.06*g;o.g=.2+.13*n+.05*g;o.b=.12+.07*n});
L('cornice',[.6,0],(u,v,o)=>{let c=.86,h=0;if(v>.84){h=9;c=.93}else if(v>.74){h=6*Math.sin((v-.74)/.1*1.57);c=.75}else if(v>.46){const f=(u*2)%1,d=f>.22&&f<.78;h=d?7:0;c=d?.92:.46}else if(v>.38){h=3;c=.8}else if(v>.08){const x=u*2-1,y=(v-.23)/.15,r=Math.hypot(x*1.15,y),a=Math.atan2(y,x);const p=r<.85+.1*Math.cos(a*6)?1:0;h=p*(3+2*Math.cos(a*6))*(1-r*.5);c=p?.92:.72}else{h=4;c=.9}
 const n=F(u,v,8,141,4);set(o,c*(.95+.1*(n-.5)*2),1,h,.7)});
L('awning',[1,0],(u,v,o)=>{const s=(u*4)%1<.5,n=N(u,v,90,90,151),b=F(u,v,4,152,4);set(o,(s?.8:.9)+.08*(n-.5)-.1*(b-.4),s?1:0,n,.95);if(!s){o.g*=.97;o.b*=.88}});
L('canvas',[2,2],(u,v,o)=>{const n=N(u,v,110,110,156),b=F(u,v,4,157,5);set(o,.84+.12*(n-.5)-.3*ss(.5,.8,b),1,n+b*5,.96)});
L('marble',[2.4,2.4],(u,v,o)=>{const n=Math.abs(F(u,v,4,161,5)-.5),e=Math.min((u*2)%1,1-(u*2)%1,(v*2)%1,1-(v*2)%1);set(o,.9-.35*ss(.05,0,n)-(e<.006?.3:0),1,0,.25)});
L('tilew',[1.2,1.2],(u,v,o)=>{const fx=(u*8)%1,fy=(v*8)%1,e=Math.min(fx,1-fx,fy,1-fy);if(e<.05)set(o,.5,0,-3,.9);else set(o,.92+.06*H(Math.floor(u*8),Math.floor(v*8),171),1,cl(e*10),.2)});
L('ground',[4,4],(u,v,o)=>{const n=F(u,v,32,181,4),b=F(u,v,4,185,5);set(o,1,0,n*3,.98);const c=.8+.35*(n-.5)+.4*(b-.5);o.r=.42*c;o.g=.35*c;o.b=.26*c;if(H(Math.floor(u*90),Math.floor(v*90),187)>.985){o.r*=1.5;o.g*=1.5;o.b*=1.5;o.h+=3}});
L('gravel',[2.4,2.4],(u,v,o)=>{const C=34,x=u*C,y=v*C;let d=9,id=0;for(let a=-1;a<2;a++)for(let b=-1;b<2;b++){const i=Math.floor(x)+a,j=Math.floor(y)+b,I=(i+C)%C,J=(j+C)%C,e=Math.hypot(x-i-H(I,J,191),y-j-H(I,J,192));if(e<d){d=e;id=H(I,J,193)}}set(o,(.42+.36*id)*(1-.5*ss(.4,.9,d)),1,(1-d)*5,.95)});
L('sacks',[1.2,.9],(u,v,o)=>{const y=v*4,j=Math.floor(y),x=u*2+(j&1?.5:0),fx=x%1,fy=y%1,h=Math.sqrt(Math.max(0,Math.sin(fx*Math.PI)*Math.sin(fy*Math.PI)));set(o,(.72+.12*N(u,v,90,90,201))*(.45+.55*h),1,h*12,.97)});
// ---- windows: uv 0..1 over the opening, glass handled by the shader's room mapping ----
export const WIN0=LAYERS.length;
L('sash',0,(u,v,o)=>{const f=.075,g=.045;const top=panes(u,v,f,.52,1-f,1-g,1,1,0,0),bot=panes(u,v,f+.012,g*1.3,1-f-.012,.48,1,1,0,0);frame(o,u,v,top||bot);if(bot&&!top)o.h=-10;if(!top&&!bot&&v>.48&&v<.52)o.h=-1.5;if(u<.025||u>.975||v>.985)o.h=3});
L('sash6',0,(u,v,o)=>{const f=.075,g=.045;const top=panes(u,v,f,.52,1-f,1-g,3,2,.028,.018),bot=panes(u,v,f+.012,g*1.3,1-f-.012,.48,3,2,.028,.018);frame(o,u,v,top||bot);if(bot)o.h=-10;if(u<.025||u>.975||v>.985)o.h=3});
L('sash2',0,(u,v,o)=>{const f=.075,g=.045;const top=panes(u,v,f,.52,1-f,1-g,2,1,.032,.02),bot=panes(u,v,f+.012,g*1.3,1-f-.012,.48,2,1,.032,.02);frame(o,u,v,top||bot);if(bot)o.h=-10;if(u<.025||u>.975||v>.985)o.h=3});
L('office',0,(u,v,o)=>{let gl=false;for(const[a,c]of[[.03,.26],[.3,.7],[.74,.97]]){if(panes(u,v,a,.05,c,.5,1,1,0,0)||panes(u,v,a,.54,c,.96,1,1,0,0))gl=true}frame(o,u,v,gl,1)});
L('factory',0,(u,v,o)=>{const gl=panes(u,v,.02,.02,.98,.98,5,6,.016,.013);frame(o,u,v,gl,2);if(gl){const i=Math.floor(u*5),j=Math.floor(v*6),r=H(i,j,211);if(r>.9){set(o,.5,.4,-5,.95,0)}else if(r<.12){set(o,.3+.2*r,0,-7,.8,0)}}});
L('shop',0,(u,v,o)=>{const main=panes(u,v,.018,.03,.982,.74,1,1,0,0),tr=panes(u,v,.018,.785,.982,.975,6,1,.012,0);frame(o,u,v,main||tr,3)});
L('door',0,(u,v,o)=>{const gl=panes(u,v,.17,.46,.83,.92,1,1,0,0),p=rect(u,v,.17,.08,.83,.22)||rect(u,v,.17,.27,.83,.41);frame(o,u,v,gl,4);if(p){o.h=-3;o.r=o.g=o.b=.78}if(u>.86&&u<.93&&v>.4&&v<.46){set(o,1,0,4,.3,0);o.r=.75;o.g=.6;o.b=.3}if(u<.02||u>.98||v>.99)o.h=3});
L('door2',0,(u,v,o)=>{const a=(u*2)%1,gl=panes(a,v,.14,.3,.86,.95,1,1,0,0);frame(o,u,v,gl,5);if(rect(a,v,.14,.05,.86,.24))o.h=-3;if(Math.abs(u-.5)<.006){o.r=o.g=o.b=.25;o.h=-5}if(Math.abs(Math.abs(u-.5)-.045)<.012&&v>.38&&v<.56){set(o,1,0,5,.28,0);o.r=.8;o.g=.63;o.b=.3}});
export const WIN1=LAYERS.length-1;
L('doorp',0,(u,v,o)=>{plank(o,u,v,5,221,{wear:.8,base:.72,knots:false});if((v>.1&&v<.2)||(v>.78&&v<.88)){plank(o,u*.5,v*2,6,223,{wear:.6,base:.7,horiz:true,knots:false});o.h+=4}if(u>.85&&u<.9&&v>.44&&v<.5){set(o,.15,0,4,.5,0)}});
L('doorgar',0,(u,v,o)=>{const a=(u*2)%1,X=rect(a,v,.08,.62,.92,.93),g=panes(a,v,.08,.62,.92,.93,3,2,.03,.02);if(g)set(o,.12+.1*F(u,v,8,231),0,-5,.25);else{plank(o,u,v,16,233,{wear:.5,base:.84,knots:false});const e=a<.06||a>.94||v<.05||v>.95||(v>.55&&v<.62)||Math.abs((v-.05)/.5-(u<.5?a:1-a))<.05&&v<.55;if(e||X){o.r=o.g=o.b=.86;o.h=3}}if(Math.abs(u-.5)<.004){o.r=o.g=o.b=.1;o.h=-6}});
L('doorbank',0,(u,v,o)=>{const a=(u*2)%1,X=Math.floor(a*2),y=v*5,p=rect((a*2)%1,y%1,.14,.12,.86,.88),r=Math.hypot(((a*2)%1)-.5,(y%1)-.5);set(o,.8+.1*F(u,v,8,241),1,p?-3:0,.35,.8);if(p)o.r=o.g=o.b=.62;if(r<.17){o.h=3;o.r=o.g=o.b=1}if(Math.abs(u-.5)<.006){o.r=o.g=o.b=.15;o.h=-4}});
L('bars',0,(u,v,o)=>{const f=(u*7)%1,b=Math.abs(f-.5)<.16||Math.abs(v-.33)<.02||Math.abs(v-.66)<.02||u<.03||u>.97||v<.03||v>.97;if(b)set(o,.3,0,6*Math.cos((f-.5)*6),.5,.5);else set(o,.035,0,-8,.2)});
L('louver',0,(u,v,o)=>{const f=(v*14)%1,e=u<.09||u>.91||v<.05||v>.95;set(o,e?.92:.6+.35*f,1,e?4:f*6,.75)});
export const SIGN=250,GRID=251;
export function buildArrays(size){const n=LAYERS.length,A=new Uint8Array(size*size*4*n),B=new Uint8Array(size*size*4*n),h=new Float32Array(size*size),o={r:0,g:0,b:0,t:0,h:0,q:0,m:0},k=size/512;
 for(let l=0;l<n;l++){const fn=LAYERS[l],off=l*size*size*4;for(let y=0;y<size;y++)for(let x=0;x<size;x++){const i=y*size+x,p=off+i*4;fn((x+.5)/size,(y+.5)/size,o);A[p]=cl(o.r)*255;A[p+1]=cl(o.g)*255;A[p+2]=cl(o.b)*255;A[p+3]=cl(o.t)*255;h[i]=o.h*k;B[p+2]=cl(o.q)*255;B[p+3]=cl(o.m)*255}
  for(let y=0;y<size;y++){const yu=(y+1)%size,yd=(y+size-1)%size;for(let x=0;x<size;x++){const xr=(x+1)%size,xl=(x+size-1)%size,p=off+(y*size+x)*4;const dx=(h[y*size+xl]-h[y*size+xr])*.5,dy=(h[yd*size+x]-h[yu*size+x])*.5,m=127/Math.sqrt(dx*dx+dy*dy+1);B[p]=128+dx*m;B[p+1]=128+dy*m}}}
 const mk=(d,srgb)=>{const t=new THREE.DataArrayTexture(d,size,size,n);t.format=THREE.RGBAFormat;t.type=THREE.UnsignedByteType;t.wrapS=t.wrapT=THREE.RepeatWrapping;t.magFilter=THREE.LinearFilter;t.minFilter=THREE.LinearMipmapLinearFilter;t.generateMipmaps=true;t.anisotropy=4;if(srgb)t.colorSpace=THREE.SRGBColorSpace;t.needsUpdate=true;return t};
 return{A:mk(A,true),B:mk(B,false)}}
