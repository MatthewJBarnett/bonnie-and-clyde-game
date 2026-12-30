// Procedural surface functions. p is 0..1 across one tile. Colours are written in sRGB and linearised by the baker.
// o.h is height in metres, used for the normal map and cavity shading.
export const SURF_PARS=/*glsl*/`
struct Srf{vec3 a;float h,r,m,ao;};
float sat(float x){return clamp(x,0.,1.);}
float rmp(float a,float b,float x){return smoothstep(a,b,x);}
vec3 hx(int c){return vec3(float((c>>16)&255),float((c>>8)&255),float(c&255))/255.;}
vec3 ovl(vec3 a,float n,float k){return a*(1.+(n-.5)*k);}
// scattered line segments: x=height, y=id, z=along
vec3 strokes(vec2 p,float per,float len,float wid,float dirv,float spread,float seed){vec3 b=vec3(0);vec2 i=floor(p*per),f=p*per-i;
 for(int y=-2;y<=2;y++)for(int x=-2;x<=2;x++){vec2 g=vec2(x,y);vec2 c=mod(i+g,per);vec2 r=h22(c+seed);float an=dirv+(h21(c+seed+7.1)-.5)*spread;vec2 d=vec2(cos(an),sin(an)),e=f-g-r;float t=dot(e,d)/len;float s=dot(e,vec2(-d.y,d.x));
  if(t>0.&&t<1.){s+=sin(t*2.5)*.18*(r.x-.5);float w=wid*(1.-t*.85);float k=1.-abs(s)/w;if(k>0.){float h=(.35+.65*t)*(.6+.4*r.y)*(.6+.4*sat(k*2.));if(h>b.x)b=vec3(h,r.x,t);}}}return b;}
// board layout along u. n boards per tile. x=dist to edge(0..1), y=id, z=local v
vec3 boards(vec2 p,float n){float v=p.y*n,i=floor(v),f=v-i;return vec3(min(f,1.-f),h11(mod(i,n)+3.),f);}
float grain(vec2 p,float id,float per){vec2 q=vec2(p.x*3.+id*9.,p.y*per);float w=fbm3(vec2(p.x*4.+floor(id*50.),p.y*8.),4.);return fbm(vec2(p.x*6.+floor(id*40.),p.y*per+w*2.2*0.+floor(id*31.)),6.)*.0+.5*vn(vec2(p.x*8.+floor(id*40.)*8.,p.y*per),per)+.3*vn(vec2(p.x*16.+floor(id*40.)*16.,p.y*per*2.),per*2.)+.2*vn(vec2(p.x*24.,p.y*per*4.),per*4.);}
void knots(vec2 p,float per,inout float g,inout float k){vec4 w=wor(p*vec2(per*.5,per*2.)*.5,per,.8);k=0.;}
float cracks(vec2 p,float per,float wd){vec2 q=p*per+(vec2(fbm3(p*8.,8.),fbm3(p*8.+3.,8.))-.5)*1.4;vec4 w=wor(q,per,1.);return 1.-smoothstep(0.,wd,w.y-w.x);}
Srf brick(vec2 p,vec3 c0,vec3 c1,vec3 c2,vec3 mort){Srf o;vec2 g=vec2(10.,28.);vec2 q=p*g;float row=floor(q.y);q.x+=mod(row,2.)*.5;vec2 i=vec2(mod(floor(q.x),10.),mod(row,28.)),f=fract(q);
 float n=fbm(p*12.,12.),n2=fbm3(p*70.,70.);float id=h21(i+2.),id2=h21(i+9.);
 vec2 e=min(f,1.-f)*vec2(.2,.0714);float d=min(e.x,e.y)+(n2-.5)*.003;float b=smoothstep(.0045,.0085,d);
 vec3 c=mix(c0,c1,id);c=mix(c,c2,step(.86,id2)*.8);c=ovl(c,n2,.55);c=ovl(c,n,.3);c=mix(c,c*.6,rmp(.62,.75,n)*.35);
 vec3 mm=ovl(mort,n2,.5);float eff=rmp(.6,.78,fbm3(p*5.+3.,5.));o.a=mix(mm,mix(c,vec3(.75,.7,.64),eff*.16),b);
 o.h=b*(.007+(id-.5)*.0016)+n2*.0016;o.r=mix(.95,.84,b);o.m=0.;o.ao=mix(.62,1.,b);return o;}
Srf planks(vec2 p,float n,vec3 c0,vec3 c1,float wear,float gap,float rough){Srf o;vec3 b=boards(p,n);float bi=floor(p.y*n);float jx=h11(bi+11.);float cx=fract(p.x+jx);float cut=min(cx,1.-cx);float seg=h11(bi+31.+step(.5,cx)*7.);
 float g=grain(p,b.y,n*12.);float gl=fbm3(vec2(p.x*3.,p.y*n*2.),3.);
 vec4 kn=wor(vec2(p.x*5.,p.y*n),max(5.,n),.9);float kk=0.;if(h21(kn.zw+5.)>.72){kk=smoothstep(.22,.05,kn.x);g=mix(g,.5+.5*sin(kn.x*70.),smoothstep(.4,.1,kn.x)*.8);}
 vec3 c=mix(c0,c1,sat(b.y*.6+seg*.25+(gl-.5)*.5));c*=.72+.56*g;c=mix(c,c*vec3(.38,.32,.28),kk);
 float fine=vn(p*vec2(20.,n*90.),n*90.);c*=.9+.2*fine;
 float e=smoothstep(0.,gap,b.x)*smoothstep(0.,.0016,cut);float w=fbm(p*9.,9.);c=mix(c,vec3(dot(c,vec3(.33)))*vec3(1.05,1.03,1.),wear*rmp(.4,.7,w));
 float nail=0.;{vec2 q=vec2(cx>.5?1.-cx:cx,b.z>.5?1.-b.z:b.z);vec2 d=vec2((q.x-.012)*2.4,(q.y-.22)*2.4/n);nail=smoothstep(.0052,.0036,length(d));}
 c=mix(c,vec3(.17,.12,.09),nail);o.a=mix(vec3(.05,.04,.035),c,e);o.h=e*(.005+.0022*g+.001*(b.y-.5)*2.-abs(b.z-.5)*.0015)-kk*.0006-nail*.001;o.r=rough+.12*(1.-g);o.m=0.;o.ao=mix(.35,1.,e);return o;}
Srf stones(vec2 p,float per,vec3 a,vec3 b,vec3 gap,float ht){Srf o;vec4 w=wor(p*per,per,.95),w2=wor(p*per*2.3+.5,floor(per*2.3+.5),.95);w2=wor(p*floor(per*2.3+.5),floor(per*2.3+.5),.95);
 float id=h21(w.zw+4.),s=sat((w.y-w.x)*2.2)*step(.25,id);float id2=h21(w2.zw+8.),s2=sat((w2.y-w2.x)*2.2);float n=fbm3(p*40.,40.);
 float h=sqrt(s)*(.7+.5*id);float h2=sqrt(s2)*.45;float top=step(h2,h);float hh=max(h,h2);vec3 c=mix(mix(a,b,id2)*.92,mix(a,b,id),top);c=ovl(c,n,.45);c=mix(gap,c,rmp(.08,.4,hh));
 o.a=c;o.h=hh*ht+n*ht*.12;o.r=.9;o.m=0.;o.ao=mix(.4,1.,rmp(.0,.6,hh));return o;}
`;
// name: [tile metres, glsl body]
export const SURF={
 grass:[2.6,`float n=fbm(p*5.,5.),n2=fbm3(p*24.,24.);vec3 a=strokes(p,34.,1.7,.10,1.2,5.,1.),b=strokes(p+.37,46.,1.5,.09,2.6,5.5,9.),c=strokes(p+.71,28.,1.3,.07,.4,6.,5.);
  float h=max(max(a.x,b.x),c.x);vec3 s=a.x>=h?a:(b.x>=h?b:c);vec3 soil=ovl(hx(0x4a3f2a),n2,.8);
  vec3 g=mix(hx(0x3f4a20),hx(0x6f7a37),s.z);g=mix(g,hx(0xa8955a),rmp(.55,.95,s.y+ (n-.5)*.9)*.85);g=mix(g,hx(0x59652c),rmp(.6,.4,n)*.4);
  o.a=mix(soil,g*(.75+.4*s.z),rmp(.05,.3,h));o.h=h*.035;o.r=.93;o.ao=mix(.42,1.,rmp(0.,.75,h));`],
 dirt:[3.,`float n=fbm(p*4.,4.),m=fbm(p*17.,17.),f=fbm3(p*80.,80.);vec4 w=wor(p*26.,26.,1.);float id=h21(w.zw);float peb=step(.8,id)*smoothstep(.0,.1,(.1+.28*h11(id*57.))-w.x-(f-.5)*.22);
  vec3 c=mix(hx(0x7a644a),hx(0x988063),n);c=ovl(c,m,.5);c=ovl(c,f,.5);c=mix(c,hx(0x5f4a33),rmp(.55,.75,m)*.4);c=mix(c,mix(hx(0x8d8069),hx(0xb0a288),h11(id*91.)),peb*.85);
  o.a=c;o.h=n*.02+m*.012+f*.003+peb*.012;o.r=.96-peb*.1;o.ao=.75+.25*rmp(.3,.6,m);`],
 mud:[3.,`float n=fbm(p*4.,4.),m=fbm(p*12.,12.),f=fbm3(p*50.,50.);float ch=abs(fbm(p*6.+3.,6.)-.5)*2.;vec3 c=mix(hx(0x3b2b1c),hx(0x62492f),m);c=ovl(c,f,.35);float wet=rmp(.52,.42,n*.6+m*.4);o.a=c*mix(1.,.66,wet);o.h=(n*.05+m*.03+ch*.012)*(1.-wet*.75)+f*.0015*(1.-wet);o.r=mix(.8,.16,wet);o.ao=.8+.2*m;`],
 asphalt:[3.2,`float n=fbm(p*5.,5.),f=fbm3(p*110.,110.);vec4 w=wor(p*90.,90.,1.);float id=h21(w.zw);float st=smoothstep(.5,.2,w.x);vec3 c=mix(hx(0x4b4945),hx(0x67625a),id*st);c=ovl(c,n,.45);c=ovl(c,f,.4);
  float k=cracks(p,4.,.018)*rmp(.45,.6,fbm3(p*3.+1.,3.));float k2=cracks(p+.3,13.,.03)*rmp(.62,.72,n);k=max(k,k2);float tar=rmp(.64,.68,fbm(p*3.+7.,3.));c=mix(c,hx(0x2e2c2a),tar*.55);c=mix(c,hx(0x8a7a5f),rmp(.5,.8,fbm(p*7.+2.,7.))*.28);
  o.a=mix(c,hx(0x211d19),k*.85);o.h=st*.0009+f*.0011-k*.006;o.r=mix(.9,.62,tar);o.ao=1.-k*.5;`],
 gravel:[2.,`o=stones(p,22.,hx(0x877b69),hx(0xb7aa94),hx(0x574836),.02);float n=fbm(p*4.,4.);o.a=mix(o.a,hx(0x8a7151),rmp(.5,.72,n)*.5);`],
 concrete:[3.,`float n=fbm(p*4.,4.),m=fbm(p*18.,18.),f=fbm3(p*90.,90.);vec4 w=wor(p*60.,60.,1.);float pit=step(.93,h21(w.zw))*smoothstep(.02+.2*h21(w.wz+3.),.0,w.x+(f-.5)*.1);float k=cracks(p,3.,.012)*rmp(.48,.6,n);
  vec3 c=ovl(hx(0x9d978a),n,.35);c=ovl(c,m,.18);c=ovl(c,f,.14);c=mix(c,hx(0x6f675a),rmp(.55,.8,fbm(p*vec2(9.,2.),1.*9.))*.0+rmp(.56,.74,m)*.22);o.a=mix(c,hx(0x3c372f),max(k*.8,pit*.55));o.h=n*.002+f*.0008-pit*.003-k*.005;o.r=.86-.08*n;o.ao=1.-max(k,pit)*.4;`],
 brick_red:[2.,`o=brick(p,hx(0x7a3a2a),hx(0x9a5038),hx(0x5a2f28),hx(0xa39a88));`],
 brick_tan:[2.,`o=brick(p,hx(0xa98a62),hx(0xc2a57b),hx(0x8a6c4c),hx(0xb0a792));`],
 wood_plank:[2.4,`o=planks(p,16.,hx(0x6d5a45),hx(0x94816a),.75,.035,.82);`],
 wood_white:[2.4,`float n=16.;vec3 b=boards(p,n);float g=grain(p,b.y,190.);float w=fbm(p*7.,7.),f=fbm3(p*60.,60.);float peel=rmp(.70,.76,w*.62+f*.3+g*.2+rmp(.8,1.,1.-b.z)*.06);
  vec3 c=ovl(hx(0xe4dfd0),w,.16);c=mix(c,hx(0xb9ad93),rmp(.45,.8,fbm(p*vec2(12.,3.),1.))*.0+rmp(.5,.8,f)*.14);c*=.97+.06*g;vec3 u=mix(hx(0x7d6a54),hx(0xa39178),g);float lap=rmp(.0,.07,b.z);
  o.a=mix(c,u,peel)*mix(.38,1.,lap);o.h=(1.-b.z)*.011+lap*.004+(1.-peel)*.0012+g*.0006;o.r=mix(.58,.88,peel);o.ao=mix(.4,1.,lap);`],
 wood_dark:[2.4,`o=planks(p,14.,hx(0x3f2415),hx(0x5f3820),0.,.018,.36);o.h*=.35;`],
 plaster:[3.,`float n=fbm(p*5.,5.),m=fbm(p*26.,26.),f=fbm3(p*70.,70.);float k=cracks(p,3.,.01)*rmp(.52,.62,n);vec3 c=ovl(hx(0xd3c5a8),n,.2);c=ovl(c,m,.12);c=mix(c,hx(0xa58f6c),rmp(.6,.82,fbm(p*3.+4.,3.))*.35);o.a=mix(c,hx(0x6e5d47),k*.7);o.h=m*.004+f*.0014-k*.003;o.r=.92;o.ao=1.-k*.3;`],
 metal:[1.6,`float n=fbm(p*5.,5.),f=fbm3(p*60.,60.);float sc=strokes(p,16.,1.8,.012,0.,6.3,3.).x;vec3 c=ovl(hx(0x7c7b78),n,.3);c=mix(c,hx(0xa9a7a2),step(.01,sc)*.5);float ru=rmp(.66,.78,n*.7+f*.3);o.a=mix(c,hx(0x6b4a33),ru*.7);o.h=f*.0004-step(.01,sc)*.0003;o.r=mix(.42+.16*f,.85,ru);o.m=1.-ru*.85;`],
 metal_rust:[2.,`float n=fbm(p*5.,5.),m=fbm(p*20.,20.),f=fbm3(p*70.,70.);vec3 c=mix(hx(0x50301f),hx(0x85573a),m);c=mix(c,hx(0x9c6e45),rmp(.6,.8,f*.5+m*.5)*.6);c=mix(c,hx(0x3a241b),rmp(.55,.72,n)*.6);float bare=rmp(.68,.74,fbm(p*6.+5.,6.));o.a=mix(c,hx(0x6f6a64),bare*.7);o.h=(m*.003+f*.0016)*(1.-bare);o.r=mix(.9,.5,bare);o.m=bare*.8+.08;`],
 metal_corrugated:[4.,`float x=p.x*52.;float wv=.5+.5*cos(x*6.2831853);float n=fbm(p*7.,7.),f=fbm3(p*100.,100.),st=fbm(vec2(p.x*40.,p.y*2.),1.*40.);st=.5*vn(vec2(p.x*104.,p.y*4.),104.)+.5*vn(vec2(p.x*52.,p.y*8.),52.);
  float seam=smoothstep(.006,.002,abs(fract(p.y*2.)-.5));float ru=rmp(.56,.72,n*.45+st*.4+f*.15+seam*.12+(1.-wv)*.04);vec3 c=ovl(hx(0x9b9d9a),f,.22);c=ovl(c,n,.25);vec3 r=mix(hx(0x6b3b21),hx(0xa4632f),f);o.a=mix(c,r,ru)*mix(.7,1.,wv)*(1.-seam*.4);o.h=wv*.018+seam*.003+f*.0004*ru;o.r=mix(.46,.88,ru);o.m=.85*(1.-ru);o.ao=mix(.62,1.,wv);`],
 glass:[2.,`float n=fbm(p*3.,3.),f=fbm(p*14.,14.);o.a=vec3(.20,.24,.24);o.h=n*.006;o.r=.04+.22*rmp(.55,.8,f);`],
 glass_lit:[1.,`vec2 q=p;float mul=smoothstep(.018,.010,min(abs(q.x-.5),abs(q.y-.52)))*.0;float cur=max(rmp(.30,.22,q.x+.03*sin(q.y*9.)),rmp(.70,.78,q.x-.03*sin(q.y*8.)));float fold=.72+.28*sin(q.x*90.+sin(q.y*5.)*2.);float bl=step(.74,q.y);
  float gl=exp(-dot((q-vec2(.56,.46))*vec2(1.1,1.4),(q-vec2(.56,.46))*vec2(1.1,1.4))*4.5);vec3 rm=mix(hx(0x7a4a22),hx(0xffd890),gl);vec3 cc=hx(0xe8b870)*fold*(.55+.5*gl);vec3 bb=hx(0xd9a65a)*(.7+.25*gl)*(.92+.08*step(.5,fract(q.y*40.)));vec3 c=mix(rm,cc,cur);c=mix(c,bb,bl);c*=.9+.2*fbm3(q*6.,6.);o.a=c*(1.-mul);o.r=.12;`],
 roof_shingle:[2.4,`vec2 g=vec2(12.,15.);vec2 q=p*g;float row=floor(q.y);q.x+=mod(row,2.)*.5+(h11(mod(row,15.))-.5)*.0;vec2 i=vec2(mod(floor(q.x),12.),mod(row,15.)),f=fract(q);float id=h21(i+3.);float n=fbm(p*5.,5.),fi=fbm3(p*90.,90.),g2=grain(p.yx,id,120.);
  float drop=(id-.5)*.12;float fy=f.y-drop;float gapx=smoothstep(.0,.035,min(f.x,1.-f.x));float butt=rmp(.0,.07,fy);vec3 c=mix(hx(0x57483a),hx(0x857463),id);c=ovl(c,g2,.5);c=ovl(c,fi,.3);c=mix(c,hx(0x5d6040),rmp(.6,.8,n)*.35);
  o.a=c*mix(.35,1.,butt*gapx);o.h=(1.-fy)*.012*gapx+g2*.0015;o.r=.94;o.ao=mix(.4,1.,butt*gapx);`],
 roof_tar:[3.,`float n=fbm(p*4.,4.),f=fbm3(p*100.,100.);float s=fract(p.y*3.);float seam=smoothstep(.02,.012,min(s,1.-s));vec3 c=ovl(hx(0x37352f),n,.6);c=ovl(c,f,.7);c=mix(c,hx(0x6a5f4d),rmp(.55,.8,n)*.35);o.a=mix(c,hx(0x1d1b19),seam*.7);o.h=f*.0016+seam*.003+n*.004;o.r=mix(.93,.55,seam);`],
 leather:[.5,`vec4 w=wor(p*46.,46.,1.),w2=wor(p*19.,19.,1.);float n=fbm(p*5.,5.);float k=rmp(0.,.22,w.y-w.x);float cr=rmp(.0,.06,w2.y-w2.x);vec3 c=ovl(hx(0x5e4030),n,.6);c=mix(c*.62,c,k);c=mix(c*.75,c,cr);o.a=mix(c,hx(0x93643f),rmp(.6,.8,n)*.4);o.h=k*.0004+cr*.0003;o.r=mix(.62,.46,k);o.ao=mix(.7,1.,k);`],
 cloth:[.25,`vec2 q=p*96.;float tw=fract((q.x+q.y)/4.);float a=abs(fract(q.x)-.5),b=abs(fract(q.y)-.5);float wv=step(.5,tw)>.5?1.-a*1.5:1.-b*1.5;float n=fbm(p*6.,6.),f=vn(q,96.);vec3 c=hx(0x8a8479)*(.74+.3*wv);c=ovl(c,f,.2);c=ovl(c,n,.12);o.a=c;o.h=wv*.00022+f*.00006;o.r=.96;o.ao=.8+.2*wv;`],
 paint_black:[2.,`float n=fbm(p*4.,4.),f=fbm3(p*60.,60.);float d=rmp(.5,.85,n);o.a=mix(hx(0x0a0a0c),hx(0x4c4235),d*.10);o.h=n*.0006;o.r=.16+.12*n+d*.22+f*.03;`],
 chrome:[1.5,`float n=fbm(p*5.,5.),f=fbm3(p*70.,70.);float s=rmp(.66,.85,n*.6+f*.4);o.a=mix(hx(0xd9d8d4),hx(0x8d7a62),s*.5);o.r=.08+.07*n+s*.35;o.m=1.;`],
 rubber:[.6,`float n=fbm(p*5.,5.),f=fbm3(p*50.,50.);vec3 c=ovl(hx(0x2b2a29),f,.4);o.a=mix(c,hx(0x6d5f4b),rmp(.5,.8,n)*.35);o.h=f*.0004;o.r=.88;`],
 water:[4.,`o.a=vec3(.2);o.r=.05;`],
 sand:[3.,`float n=fbm(p*4.,4.),f=fbm3(p*120.,120.);float r=sin((p.y*16.+ (fbm(p*3.,3.)-.5)*5.)*6.2831853);float rp=.5+.5*r;vec3 c=mix(hx(0xb99a6c),hx(0xd3b687),n);c=ovl(c,f,.3);c*=.93+.09*rp;o.a=c;o.h=rp*.007+n*.012+f*.0012;o.r=.95;`],
 rock:[4.,`float n=fbm(p*4.,4.),m=fbm(p*11.,11.),f=fbm3(p*60.,60.);vec4 w=wor(p*5.+(m-.5)*.8,5.,1.);float fc=w.y-w.x;float st=fbm(vec2(p.x*2.,p.y*18.),1.*2.);st=vn(vec2(p.x*3.+n*0.,p.y*24.),24.);float k=1.-rmp(0.,.07,fc);vec3 c=mix(hx(0x6f6455),hx(0x9b8d78),h21(w.zw)*.5+m*.5);c=ovl(c,st,.28);c=ovl(c,f,.4);c=mix(c,hx(0x6a6b45),rmp(.6,.78,n)*.3);o.a=mix(c,hx(0x3a3128),k*.6);o.h=h21(w.zw)*.03+m*.05+f*.005+st*.01-k*.03;o.r=.92;o.ao=mix(.55,1.,rmp(0.,.14,fc))*(.75+.25*m);`],
 bark:[1.2,`vec2 q=vec2(p.x*9.,p.y*3.);q+=(vec2(fbm3(p*6.,6.),fbm3(p*6.+2.,6.))-.5)*.9;vec4 w=wor(q,9.,.9);w=wor(vec2(q.x,q.y),9.,.9);float n=fbm(p*8.,8.),f=vn(vec2(p.x*70.,p.y*14.),70.),fi=fbm3(p*50.,50.);
  vec2 q2=vec2(p.x*9.,p.y*3.);float ph=vn(vec2(p.x*18.,p.y*4.),18.)*.55+vn(vec2(p.x*36.,p.y*7.),36.)*.3+fi*.15;float fur=rmp(.32,.55,ph);vec3 c=mix(hx(0x33261b),hx(0x7a6751),fur);c=ovl(c,fi,.5);c=ovl(c,f,.35);c=mix(c,hx(0x78805a),rmp(.62,.8,n)*.3);o.a=c;o.h=fur*.02+f*.003+fi*.003;o.r=.96;o.ao=mix(.4,1.,fur);`],
 foliage:[1.,`vec2 c=vec2(0.);float al=0.,hh=0.;vec3 col=vec3(.22,.3,.12);
  for(int k=0;k<54;k++){float fk=float(k);vec2 r=h22(vec2(fk,3.7));float t=.1+.86*r.x;float side=mod(fk,2.)*2.-1.;float ba=1.5708+side*(.55+.5*r.y)*(1.-t*.35);vec2 b=vec2(.5+.05*sin(t*5.),.02+t*.84);float bl=(.36*sin(t*2.7)+.08)*h11(fk+.7);b+=vec2(cos(ba),sin(ba)*.7)*bl;
   float a=ba+(h11(fk+9.)-.5)*1.5;vec2 d=vec2(cos(a),sin(a)),e=p-b;float L=.115+.05*r.y;float u=dot(e,d)/L,v=dot(e,vec2(-d.y,d.x))/L;float w=.31*sin(sat(u)*3.14159)*(1.-.35*u);if(u>0.&&u<1.&&abs(v)<w){float vein=smoothstep(.03,.0,abs(v))*.5+smoothstep(.12,.0,abs(fract(u*6.-abs(v)*3.)-.5))*.15;float sh=h11(fk+4.);col=mix(hx(0x47591f),hx(0x7f8d3a),sh)*(.72+.4*u+vein*.35);col=mix(col,hx(0xa08a3c),step(.9,h11(fk+6.))*.6);al=1.;hh=fk*.0005+(.3-abs(v))*.012;}}
  float stem=smoothstep(.009,.005,abs(p.x-(.5+.05*sin((p.y-.02)/.84*5.))))*step(p.y,.86);if(al<.5&&stem>.5){al=1.;col=hx(0x4a3a24);}
  o.a=col;o.h=hh;o.r=.72;o.ao=al;`],
 hay:[1.2,`vec3 a=strokes(p,20.,2.,.07,.1,2.2,1.),b=strokes(p+.4,28.,1.9,.07,3.0,2.6,6.),c=strokes(p+.7,16.,1.9,.05,1.4,6.,3.);float h=max(max(a.x,b.x),c.x);vec3 s=a.x>=h?a:(b.x>=h?b:c);vec3 g=mix(hx(0x9b7a3c),hx(0xdcc07c),s.y);g*=.7+.4*h;o.a=mix(hx(0x4e3a1c),g,rmp(.05,.35,h));o.h=h*.02;o.r=.9;o.ao=mix(.4,1.,rmp(0.,.7,h));`],
 marble:[2.4,`vec2 w=vec2(fbm(p*4.,4.),fbm(p*4.+5.,4.))-.5;float v=1.-abs(fbm(p*3.+w*1.6,3.)-.5)*2.;v=pow(sat(v),14.);float v2=pow(sat(1.-abs(fbm(p*7.+w,7.)-.5)*2.),18.);vec3 c=mix(hx(0xd8d3c8),hx(0xc2bbae),fbm(p*5.,5.));c=mix(c,hx(0x77716a),v*.55+v2*.22);vec2 q=fract(p*4.);float e=min(min(q.x,1.-q.x),min(q.y,1.-q.y));float j=smoothstep(.0,.006,e);o.a=mix(hx(0x8c8474),c,j);o.h=j*.001;o.r=mix(.6,.14+.06*v,j);`],
 tile:[1.6,`vec2 q=p*10.;vec2 i=floor(q),f=fract(q);float ck=mod(i.x+i.y,2.);float id=h21(i+1.);float e=min(min(f.x,1.-f.x),min(f.y,1.-f.y));float j=smoothstep(.015,.045,e);float n=fbm(p*8.,8.);vec3 c=mix(hx(0xd9d4c4),hx(0x2f3436),ck);c*=.92+.12*id;c=ovl(c,n,.12);float chip=step(.93,h21(i+7.))*smoothstep(.3,.1,length(f-step(.5,id)*.95));o.a=mix(hx(0x7d7464),c,j*(1.-chip*.6));o.h=j*.0016+(id-.5)*.0005-chip*.001;o.r=mix(.85,.2+.12*n,j);o.ao=mix(.7,1.,j);`],
 paper:[1.,`float n=fbm(p*5.,5.),f=fbm3(p*70.,70.);float ed=min(min(p.x,1.-p.x),min(p.y,1.-p.y));vec3 c=ovl(hx(0xd9c9a3),n,.18);c=ovl(c,f,.1);c=mix(c,hx(0x9a7a4c),rmp(.12,.0,ed+(n-.5)*.1)*.5);o.a=c;o.h=n*.0012+f*.0002;o.r=.92;`],
 gold:[1.,`float n=fbm(p*6.,6.),f=fbm3(p*50.,50.);o.a=mix(hx(0xf0c75e),hx(0xc9983f),n);o.h=n*.0008+f*.0002;o.r=.2+.18*n;o.m=1.;`],
};
