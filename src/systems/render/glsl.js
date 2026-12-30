// Shared GLSL. Units inside the atmosphere model are kilometres.
export const NOISE=/*glsl*/`
float h11(float n){return fract(sin(n*127.1)*43758.5453);}
float h21(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
vec2 h22(vec2 p){vec3 q=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));q+=dot(q,q.yzx+33.33);return fract((q.xx+q.yz)*q.zy);}
vec3 h33(vec3 p){p=fract(p*vec3(.1031,.1030,.0973));p+=dot(p,p.yxz+33.33);return fract((p.xxy+p.yxx)*p.zyx);}
// tileable versions: per = period in cells
float vn(vec2 p,float per){vec2 i=floor(p),f=p-i;f=f*f*f*(f*(f*6.-15.)+10.);vec2 a=mod(i,per),b=mod(i+1.,per);
 return mix(mix(h21(a),h21(vec2(b.x,a.y)),f.x),mix(h21(vec2(a.x,b.y)),h21(b),f.x),f.y);}
float gn(vec2 p,float per){vec2 i=floor(p),f=p-i,u=f*f*f*(f*(f*6.-15.)+10.);vec2 a=mod(i,per),b=mod(i+1.,per);
 vec2 g0=h22(a)*2.-1.,g1=h22(vec2(b.x,a.y))*2.-1.,g2=h22(vec2(a.x,b.y))*2.-1.,g3=h22(b)*2.-1.;
 return .5+.72*mix(mix(dot(g0,f),dot(g1,f-vec2(1,0)),u.x),mix(dot(g2,f-vec2(0,1)),dot(g3,f-1.),u.x),u.y);}
float fbm(vec2 p,float per){float a=.5,s=0.,n=0.;for(int i=0;i<5;i++){s+=a*gn(p,per);n+=a;a*=.5;p=p*2.+17.;per*=2.;}return s/n;}
float fbm3(vec2 p,float per){float a=.5,s=0.,n=0.;for(int i=0;i<3;i++){s+=a*gn(p,per);n+=a;a*=.5;p=p*2.+17.;per*=2.;}return s/n;}
// worley: x=F1, y=F2, zw=cell id
vec4 wor(vec2 p,float per,float jit){vec2 i=floor(p),f=p-i;float d1=9.,d2=9.;vec2 id=vec2(0);
 for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){vec2 g=vec2(x,y),c=mod(i+g,per);vec2 r=g+.5+(h22(c)-.5)*jit-f;float d=dot(r,r);if(d<d1){d2=d1;d1=d;id=c;}else if(d<d2)d2=d;}
 return vec4(sqrt(d1),sqrt(d2),id);}
float gn3(vec3 p,float per){vec3 i=floor(p),f=p-i,u=f*f*(3.-2.*f);float r=0.;
 for(int k=0;k<8;k++){vec3 o=vec3(k&1,(k>>1)&1,(k>>2)&1);vec3 g=h33(mod(i+o,per)+.5)*2.-1.;vec3 w=mix(1.-u,u,o);r+=dot(g,f-o)*w.x*w.y*w.z;}return .5+.75*r;}
float wor3(vec3 p,float per){vec3 i=floor(p),f=p-i;float d=9.;for(int z=-1;z<=1;z++)for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){vec3 g=vec3(x,y,z);vec3 r=g+h33(mod(i+g,per)+3.7)-f;d=min(d,dot(r,r));}return clamp(1.-sqrt(d),0.,1.);}
`;
// Single scattering + cheap multiple scattering term. sun = direction to sun. Returns radiance for solar irradiance 1.
export const ATMOS=/*glsl*/`
const float RG=6360.,RA=6420.;
vec2 rsph(vec3 o,vec3 d,float r){float b=dot(o,d),c=dot(o,o)-r*r,h=b*b-c;if(h<0.)return vec2(1e9,-1e9);h=sqrt(h);return vec2(-b-h,-b+h);}
vec3 dens(float h){return vec3(exp(-h/8.),exp(-h/1.2),max(0.,1.-abs(h-25.)/15.));}
vec3 sunOD(vec3 p,vec3 s){float g=rsph(p,s,RG).x;if(g>0.&&g<1e8){float m=length(p)-RG; }float t=rsph(p,s,RA).y/6.;vec3 o=vec3(0);for(int i=0;i<6;i++){vec3 q=p+s*t*(float(i)+.5);o+=dens(max(0.,length(q)-RG))*t;}return o;}
vec3 atmos(vec3 d,vec3 s,float turb){
 vec3 bR=vec3(5.802e-3,13.558e-3,33.1e-3),bO=vec3(.65e-3,1.881e-3,.085e-3);float bM=1.6e-3*turb;
 vec3 o=vec3(0,RG+.25,0);float tm=rsph(o,d,RA).y;vec2 g=rsph(o,d,RG);if(g.x>0.&&g.x<1e8)tm=min(tm,g.x);
 float mu=dot(d,s),pR=.0596831*(1.+mu*mu),k=.78,pM=.1193662*(1.-k*k)*(1.+mu*mu)/((2.+k*k)*pow(1.+k*k-2.*k*mu,1.5));
 vec3 od=vec3(0),L=vec3(0);float pt=0.;
 for(int i=0;i<16;i++){float f=(float(i)+1.)/16.;float t=tm*f*f,dt=t-pt;vec3 p=o+d*(pt+dt*.5);pt=t;float h=max(0.,length(p)-RG);vec3 de=dens(h)*dt;od+=de;
  float sh=smoothstep(-.02,.02,dot(normalize(p),s)+sqrt(max(0.,2.*h/RG)));
  vec3 so=sunOD(p,s);vec3 T=exp(-(bR*(od.x+so.x)+1.11*bM*(od.y+so.y)+bO*(od.z+so.z)));vec3 Tv=exp(-(bR*(od.x)+1.11*bM*(od.y)+bO*od.z));
  vec3 ms=exp(-(bR*so.x+1.11*bM*so.y+bO*so.z)*.35)*Tv*.055*sh;
  L+=T*sh*(bR*de.x*pR+bM*de.y*pM)+ms*(bR*de.x+bM*de.y);}
 return L;}
`;
// Global per-frame block shared by every fogged material. See chunks.js for the slot table.
export const HAZE_PARS=/*glsl*/`
#ifndef HAZE_PARS
#define HAZE_PARS
uniform vec4 uAtmo[12];
uniform sampler2D uNoise;
uniform sampler2D uSkyTop;
float hzPuddle=1.0;
float hzMirror=0.0;
// optical depth of exponential height fog from camera along rel
float hzDepth(float camY,vec3 rel,float d){float k=uAtmo[3].x,b=uAtmo[1].w;
 float a=b*exp(-clamp(k*(camY-uAtmo[3].y),-2.,40.));float ky=clamp(k*rel.y,-40.,40.);float s=abs(ky)<1e-3?1.-.5*ky:(1.-exp(-ky))/ky;
 float od=a*s*d;
 if(uAtmo[10].x>0.){float k2=uAtmo[10].y;float a2=uAtmo[10].x*exp(-clamp(k2*(camY-uAtmo[3].y),-2.,40.));float k2y=clamp(k2*rel.y,-40.,40.);od+=a2*d*(abs(k2y)<1e-3?1.-.5*k2y:(1.-exp(-k2y))/k2y);}
 return od+d*uAtmo[11].x;}
vec3 hzColor(vec3 dir){float m=max(0.,dot(dir,uAtmo[0].xyz));float m2=m*m;vec3 c=mix(uAtmo[1].rgb,uAtmo[9].rgb,clamp(dir.y*1.4,0.,.7));
 return c+uAtmo[2].rgb*(m2*m2*.55+pow(m,24.)*.45*uAtmo[2].w)+vec3(uAtmo[8].w)*.35;}
vec3 hzApply(vec3 col,vec3 rel,vec3 cam){float d=length(rel);vec3 dir=rel/max(d,1e-3);float od=hzDepth(cam.y,rel,d);
 if(uAtmo[9].w>.01){vec2 q=(cam.xz+rel.xz*.6)*.012-uAtmo[5].xy*uAtmo[3].w*.012;od*=mix(1.,.45+1.1*texture2D(uNoise,q).r,uAtmo[9].w);}
 vec3 tint=mix(vec3(.62,.92,1.45),vec3(1.),clamp(uAtmo[1].w*260.+uAtmo[9].w,0.,1.));
 vec3 T=exp(-od*tint);T=max(T,vec3(1.-uAtmo[3].z));return col*T+hzColor(dir)*(1.-T);}
// height of the topmost solid surface above a point: 0 = open sky, 1 = under a roof
float hzRoofH(vec2 xz){vec2 q=(xz-uAtmo[7].xy)*vec2(1.,-1.)/(2.*uAtmo[7].z)+.5;if(uAtmo[7].w<.5||any(lessThan(q,vec2(.004)))||any(greaterThan(q,vec2(.996))))return -1e5;return textureLod(uSkyTop,q,0.).r;}
float hzCover1(vec3 p){return smoothstep(.25,.9,hzRoofH(p.xz)-p.y);}
float hzEdge(vec2 xz){vec2 e=abs(xz-uAtmo[7].xy)/uAtmo[7].z;return 1.-smoothstep(.8,.98,max(e.x,e.y));}
float hzSkyVis(vec3 p,vec3 n,float phi){if(uAtmo[7].w<.5)return 1.;float s=0.,c=cos(phi),q=sin(phi);mat2 r=mat2(c,q,-q,c);vec3 o=p+n*.3;
 s+=smoothstep(.3,1.4,hzRoofH(o.xz+r*vec2(.7,.2))-p.y);s+=smoothstep(.3,1.8,hzRoofH(o.xz+r*vec2(-.6,1.5))-p.y);
 s+=smoothstep(.3,2.6,hzRoofH(o.xz+r*vec2(-2.4,-1.1))-p.y);s+=smoothstep(.3,3.4,hzRoofH(o.xz+r*vec2(1.6,-3.4))-p.y);
 return mix(1.,uAtmo[8].z,s*.25*hzEdge(p.xz));}
float hzIGN(vec2 p){return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715))));}
float hzCloudShadow(vec3 p){float st=uAtmo[5].z;if(st<=0.)return 1.;vec3 s=uAtmo[0].xyz;vec2 q=p.xz+s.xz/max(s.y,.18)*(uAtmo[6].w-p.y);q=(q+uAtmo[6].xy)*uAtmo[6].z;
 float n=texture2D(uNoise,q).r*.65+texture2D(uNoise,q*2.7+.31).r*.35;float c=uAtmo[5].w;return 1.-st*smoothstep(0.,.1,n-(.70-.42*c-.34*smoothstep(.65,1.,c)));}
#endif
`;
// filmic curve shared by the direct path (low) and the composite pass. in: linear, out: linear display
export const TONEMAP=/*glsl*/`
vec3 bcTone(vec3 x){ // AgX-like: log encode in a slightly inset space, sigmoid, then a warm period look
 const mat3 I=mat3(.842479,.042328,.042376,.078434,.878469,.078434,.079224,.079166,.879143);
 const mat3 O=mat3(1.19688,-.052897,-.052972,-.098021,1.151903,-.098043,-.099030,-.098961,1.151074);
 x=I*max(x,vec3(1e-10));x=clamp((log2(x)+12.47393)/16.5,0.,1.);vec3 a=x*x,b=a*a;
 x=15.5*b*a-40.14*b*x+31.96*b-6.868*a*x+.4298*a+.1191*x-.00232;
 float l=dot(x,vec3(.2126,.7152,.0722));x=pow(max(x,0.),vec3(1.5,1.5,1.52))*vec3(1.2,1.185,1.155);l=dot(x,vec3(.2126,.7152,.0722));x=l+(x-l)*1.24;
 x=O*x;return clamp(pow(max(x,0.),vec3(2.2)),0.,1.);}
`;
