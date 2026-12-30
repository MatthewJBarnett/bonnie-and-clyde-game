// Period band: every note is baked per zone (3 semitones apart) as ins_<name>_<midi>; percussion as drm_<name>. Self-contained factory.
export function createInstruments(){
 const TAU=Math.PI*2,R={},hz=m=>440*Math.pow(2,(m-69)/12);
 // Plucked string: Karplus-Strong with fractional delay, pick position and loss filter
 const ks=(h,r,f,d,o)=>{const sr=h.sr,out=h.z(d),P=sr/f-.5-(o.st||0),L=Math.floor(P)-1,fr=P-L,buf=new Float32Array(L+2);
  const ex=h.wn(Math.max(.002,(L+2)/sr),r);h.lp(ex,o.br);const pk=Math.max(1,Math.round(L*o.pick));for(let i=0;i<L+2;i++)buf[i]=(ex[i]||0)-(i>=pk?(ex[i-pk]||0):0);
  const n=buf.length;let p=0,ap=0,px=0,lx=0;const g=Math.pow(.001,1/(f*o.t60)),dm=o.damp;
  // allpass interpolation keeps tuning exact at high pitch
  const a=(1-(fr-1))/(1+(fr-1));const M=L+1;const line=new Float32Array(M);for(let i=0;i<M;i++)line[i]=buf[i];
  for(let i=0;i<out.length;i++){const x=line[p];const y=a*x+px-a*ap;px=x;ap=y;const v=g*((1-dm)*y+dm*lx);lx=y;line[p]=v;if(++p>=M)p=0;out[i]=y}
  return out};
 // KS loss filter (1-dm)y + dm*y[-1] delays by ~dm samples, subtracted through o.st
 const pluck=(h,r,f,d,o)=>ks(h,r,f,d,{...o,st:o.damp-.5});
 const bodyG=(h,b)=>{h.pk(b,105,2.5,5);h.pk(b,210,3,4);h.pk(b,410,2.5,2);h.hp(b,70);return b};
 const I={
  // [low, high, seconds, fn(h,r,f,d,midi)]
  banjo:[48,84,1.3,(h,r,f,d)=>{const b=pluck(h,r,f,d,{br:9000,pick:.09,t60:1.05*Math.pow(260/f,.35),damp:.22});h.pk(b,420,1.6,7);h.pk(b,760,2,6);h.pk(b,2700,1.4,6);h.hp(b,190);h.mix(b,h.ex(h.bp(h.wn(.05,r),620,1.2),.007),.35);return h.g(b,t=>.45*Math.exp(-t*2.2)+.55*Math.exp(-t*7))}],
  guitar:[38,79,2.8,(h,r,f,d)=>{const b=pluck(h,r,f,d,{br:5200,pick:.17,t60:4.2*Math.pow(150/f,.5),damp:.3});bodyG(h,b);h.pk(b,3000,1,3);return b}],
  dobro:[43,82,3,(h,r,f,d)=>{const b=pluck(h,r,f,d,{br:7000,pick:.11,t60:4.4*Math.pow(180/f,.45),damp:.18});h.pk(b,520,2,6);h.pk(b,1300,2.5,6);h.pk(b,2400,2,5);h.hp(b,130);return b}],
  mandolin:[55,88,1.2,(h,r,f,d)=>{const b=pluck(h,r,f,d,{br:9000,pick:.12,t60:1.7*Math.pow(300/f,.4),damp:.25});h.mix(b,pluck(h,r,f*1.0035,d,{br:9000,pick:.12,t60:1.7*Math.pow(300/f,.4),damp:.25}),.9);h.pk(b,480,2,4);h.hp(b,190);return b}],
  bass:[26,55,1.8,(h,r,f,d)=>{const b=pluck(h,r,f,d,{br:1500,pick:.28,t60:2.1,damp:.42});h.pk(b,95,1.5,5);h.pk(b,200,2,3);h.lp(b,1900);h.mix(b,h.ex(h.lp(h.wn(.05,r),900),.008),.25);return b}],
  slap:[26,55,1.1,(h,r,f,d)=>{const b=pluck(h,r,f,d,{br:3000,pick:.2,t60:1.1,damp:.35});h.pk(b,100,1.5,5);h.mix(b,h.ex(h.bp(h.wn(.05,r),1500,.7),.006),1.1,.004);return b}],
  fiddle:[55,96,3.4,(h,r,f,d)=>bow(h,r,f,d,.055,5.7,.0055,.16)],cello:[33,67,4,(h,r,f,d)=>bow(h,r,f,d,.12,5.1,.0045,.22,1)],
  strings:[43,88,4.4,(h,r,f,d)=>{const o=bow(h,r,f*.9975,d,.32,5.2,.005,.12);h.mix(o,bow(h,r,f*1.0028,d,.38,5.9,.005,.12),.9);h.mix(o,bow(h,r,f*1.0004,d,.3,4.7,.004,.12),.9);h.lp(o,4200);return o}],
  piano:[28,96,3.2,(h,r,f,d,m)=>{const o=h.z(d),B=.00018*Math.pow(2,(m-48)/14),N=Math.min(22,Math.floor(h.sr*.42/f));const md=[];for(let k=1;k<=N;k++){const fk=f*k*Math.sqrt(1+B*k*k),a=Math.pow(k,-1.05)*Math.exp(-k*Math.max(0,(m-40))*.0055)*(Math.abs(Math.sin(Math.PI*k/7.6))+.12),t=Math.min(3.5,(2.6*Math.pow(130/f,.55))/(1+k*.32));for(const[c,g]of[[-1.7,.5],[1.9,.45]]){md.push([fk*Math.pow(2,c/1200),t*.32,a*g]);md.push([fk*Math.pow(2,c*.4/1200),t*1.15,a*g*.45])}}
    h.mix(o,h.modal(d,md),1);h.mix(o,h.ex(h.bp(h.wn(.08,r),700+m*18,.8),.009),.32);h.ex(o,60,.0012);h.pk(o,1100,1,2);return o}],
  organ:[36,96,3.2,(h,r,f,d)=>{const o=h.z(d);const st=[[.5,.5],[1,1],[2,.62],[3,.3],[4,.34],[6,.12],[8,.12]];for(const[k,a]of st){if(f*k>h.sr*.45)continue;const c=1+r.range(-.0008,.0008);const s=h.osc(d,f*k*c);h.mix(s,h.osc(d,Math.min(f*k*2*c,h.sr*.45)),.13);const at=.03+.05/k;h.g(s,t=>Math.min(1,t/at));h.mix(o,s,a*.4)}h.mix(o,h.ex(h.bp(h.wn(.12,r),Math.min(f*4,6000),1.5),.03,.01),.22);h.g(o,t=>1+.045*Math.sin(TAU*t*5.4));return o}],
  reed:[40,84,3.2,(h,r,f,d)=>{const s=h.osc(d,f*1.0012,'pulse',.28);h.mix(s,h.osc(d,f*.9982,'pulse',.33),.8);h.pk(s,900,1.5,5);h.lp(s,3600);h.hp(s,120);return h.g(s,t=>Math.min(1,t/.09)*(1+.06*Math.sin(t*31)))}],
  harmonica:[55,91,2.8,(h,r,f,d)=>{const vib=t=>1+.006*Math.min(1,Math.max(0,t-.25)*3)*Math.sin(TAU*5.4*t),s=h.osc(d,t=>f*(1-.02*Math.exp(-t/.05))*vib(t),'pulse',.24);h.mix(s,h.osc(d,t=>f*1.003*vib(t),'saw'),.45);h.mix(s,h.wn(d,r),.05);h.pk(s,1700,1.6,8);h.pk(s,620,1.4,4);h.lp(s,5200,.6);h.hp(s,300);return h.g(s,t=>Math.min(1,t/.035)*(1+.16*Math.min(1,t*2)*Math.sin(TAU*5.4*t)))}],
  clarinet:[50,92,2.6,(h,r,f,d,m)=>{const vib=t=>1+.0045*Math.min(1,Math.max(0,t-.2)*4)*Math.sin(TAU*5.6*t),s=h.osc(d,t=>f*vib(t),'pulse',.5);h.mix(s,h.osc(d,t=>f*vib(t),'saw'),m>70?.3:.12);h.lp(s,t=>(900+f*3.1)*(1-.5*Math.exp(-t/.02)),.8);h.pk(s,1500,1.5,4);h.mix(s,h.lp(h.wn(d,r),3000),.025);return h.g(s,t=>Math.min(1,t/.02))}],
  sax:[46,84,2.6,(h,r,f,d)=>{const vib=t=>1+.009*Math.min(1,Math.max(0,t-.22)*3)*Math.sin(TAU*5.2*t),s=h.osc(d,t=>f*(1-.03*Math.exp(-t/.03))*vib(t),'saw');h.sat(s,1.6);h.lp(s,t=>700+2900*(1-Math.exp(-t/.03)),.8);h.pk(s,640,1.8,6);h.pk(s,1350,2,4);h.mix(s,h.bp(h.wn(d,r),2300,.5),.07);h.g(s,t=>1+.1*Math.sin(TAU*t*31)*Math.exp(-t*7));return h.g(s,t=>Math.min(1,t/.025))}],
  trumpet:[52,88,2.4,(h,r,f,d)=>brass(h,r,f,d,3600,.018,1)],mute:[52,88,2.4,(h,r,f,d)=>{const s=brass(h,r,f,d,5200,.014,1);h.pk(s,1650,1.6,13);h.pk(s,3200,2,6);return h.hp(s,520)}],trombone:[36,72,2.6,(h,r,f,d)=>brass(h,r,f,d,1900,.035,0)],
  tuba:[24,55,1.7,(h,r,f,d)=>{const s=brass(h,r,f,d,620,.03,0);h.mix(s,h.osc(d,f),.6);return s}],
  whistle:[67,96,2.6,(h,r,f,d)=>{const s=h.osc(d,t=>f*(1-.025*Math.exp(-t/.04))*(1+.008*Math.min(1,t*2)*Math.sin(TAU*5.5*t)));h.mix(s,h.bp(h.wn(d,r),Math.min(f,9000),7),.35);return h.g(s,t=>Math.min(1,t/.05))}]};
 function bow(h,r,f,d,at,vr,vd,noise,low){let w=0;const fv=t=>{w+=((r()*2-1)*.004-w)*.02;return f*(1+w+vd*Math.min(1,Math.max(0,t-.16)*3.5)*Math.sin(TAU*vr*t))};const s=h.osc(d,fv,'saw');h.lp(s,t=>(low?1300:2100+f*2)*(1+.8*Math.exp(-t/.09)),.6);
  const n=h.bp(h.wn(d,r),low?1400:3300,.7);h.g(n,t=>noise*(.35+1.4*Math.exp(-t/.05)));h.mix(s,n,1);if(low){h.pk(s,120,2,4);h.pk(s,230,2,4);h.pk(s,420,2,3);h.pk(s,1100,2,3)}else{h.pk(s,285,3,5);h.pk(s,460,3,5);h.pk(s,720,2.5,4);h.pk(s,1150,3,-4);h.pk(s,2700,1.6,6);h.hp(s,180)}
  return h.g(s,t=>(1-Math.exp(-t/at))*(1+.05*Math.sin(TAU*vr*t+1)))}
 function brass(h,r,f,d,top,at,vibr){const s=h.osc(d,t=>f*(1-.022*Math.exp(-t/.025))*(1+(vibr?.0065:.003)*Math.min(1,Math.max(0,t-.28)*3)*Math.sin(TAU*5.5*t)),'saw');h.lp(s,t=>f*1.2+(top-f*.2)*(1-Math.exp(-t/at))*(.62+.5*Math.exp(-t/.12)),.9);h.sat(s,1.3);h.pk(s,1200,1.2,3);h.mix(s,h.ex(h.bp(h.wn(.06,r),1400,1),.012),.25);return h.g(s,t=>Math.min(1,t/(at*.8)))}
 for(const k in I){const[lo,hi,d,fn]=I[k];for(let m=lo;m<=hi;m+=3)R['ins_'+k+'_'+m]=[1,(m<44?22050:32000),(r,h)=>h.fade(fn(h,r,hz(m),d,m),.0006,.12)]}
 R.__zones={};for(const k in I)R.__zones[k]=[I[k][0],I[k][1],I[k][2]];
 // percussion
 const D={
  kick:(r,h)=>h.mix(h.ex(h.osc(.45,t=>52+60*Math.exp(-t/.018)),.09),h.ex(h.lp(h.wn(.05,r),1200),.006),.4),
  snare:(r,h)=>{const o=h.ex(h.bp(h.wn(.3,r),3600,.4),.05);h.mix(o,h.modal(.2,[[188,.03,.8],[331,.02,.5]]),1);return o},
  ghost:(r,h)=>h.mix(h.ex(h.bp(h.wn(.12,r),3000,.5),.018),h.modal(.1,[[200,.014,.4]]),1),
  brush:(r,h)=>h.env(h.bp(h.wn(.22,r),4200,.45),[[0,0],[.018,1],[.06,.45],[.22,0]]),
  swish:(r,h)=>h.env(h.bp(h.wn(.5,r),3200,.5),[[0,0],[.22,.7],[.5,0]]),
  roll:(r,h)=>{const o=h.z(1);for(let i=0;i<30;i++)h.mix(o,h.ex(h.bp(h.wn(.09,r),3300,.45),.02),r.range(.6,1),i/30);return o},
  rim:(r,h)=>h.modal(.12,[[820,.012,1],[1710,.008,.8],[2900,.005,.4]]),
  block:(r,h)=>h.modal(.2,[[790,.022,1],[1260,.014,.45]]),block2:(r,h)=>h.modal(.2,[[610,.026,1],[980,.016,.45]]),
  choke:(r,h)=>{const o=h.ex(h.hp(h.wn(.18,r),4500),.032);for(let i=0;i<9;i++)h.mix(o,h.modal(.15,[[r.range(2800,9500),.03,1]]),.14);return o},
  hat:(r,h)=>h.ex(h.hp(h.wn(.07,r),7000),.012),
  splash:(r,h)=>{const o=h.ex(h.hp(h.wn(1.3,r),3200),.22,.002);for(let i=0;i<22;i++)h.mix(o,h.modal(1.2,[[r.range(1400,11000),r.range(.1,.35),1]]),.07);return o},
  tom:(r,h)=>h.mix(h.ex(h.osc(.5,t=>88+50*Math.exp(-t/.03)),.13),h.ex(h.lp(h.wn(.05,r),1500),.008),.35),
  timp:(r,h)=>h.mix(h.modal(2.2,[[73.4,.6,1],[110,.4,.5],[146,.3,.3],[196,.15,.2]]),h.ex(h.lp(h.wn(.1,r),500),.02),.8),
  wash:(r,h)=>{const o=h.z(.14);for(let i=0;i<9;i++)h.mix(o,h.ex(h.bp(h.wn(.02,r),3800+i*120,1.4),.003),.7+.3*r(),i*.0095);return o},
  clap:(r,h)=>{const o=h.z(.16);for(let i=0;i<4;i++)h.mix(o,h.ex(h.bp(h.wn(.06,r),1500+r()*500,1),.011),1,r()*.018);return o},
  stomp:(r,h)=>h.mix(h.ex(h.osc(.3,t=>62+50*Math.exp(-t/.012)),.05),h.modal(.15,[[170,.03,.5],[390,.014,.3]]),1),
  tick:(r,h)=>h.modal(.08,[[2300,.006,1],[3900,.004,.5]]),
  scrape:(r,h)=>{const d=2.4,o=h.z(d);for(const f of[930,1410,2230,3170]){let w=0;h.mix(o,h.osc(d,t=>{w+=((r()-.5)*.1-w)*.03;return f*(1+w+t*.05)}),.3)}return h.env(o,[[0,0],[1.6,.8],[2.4,0]])},
  anvil:(r,h)=>h.modal(.9,[[1310,.16,1],[2470,.11,.7],[3890,.07,.6],[5210,.04,.4]])};
 for(const k in D)R['drm_'+k]=[k==='timp'||k==='scrape'||k==='roll'?1:3,32000,(r,h)=>h.fade(D[k](r,h),0,.02)];
 return R;
}
