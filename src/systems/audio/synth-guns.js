// Weapons, impacts, explosions, footsteps, crashes. Self-contained factory (see dsp.js).
// Each recipe: [variants, sampleRate, (r,h)=>Float32Array, flags] flags: l=loop e=bake at boot
export function createGunSfx(){
 const R={};
 const gun=(r,h,p)=>{const j=r.range(.95,1.06),d=p.len,o=h.z(d);
  h.mix(o,h.ex(h.hp(h.wn(.02,r),p.crackF*j),p.crackT||.0022,.00008),p.crack);
  h.mix(o,h.ex(h.lp(h.wn(d,r),t=>260+p.bodyF*j*Math.exp(-t/(p.bodyT*.8)),.8),p.bodyT,.0003),p.body);
  h.mix(o,h.ex(h.bp(h.wn(.3,r),p.barkF*j,1.1),p.barkT||.03),p.bark);
  h.mix(o,h.fade(h.ex(h.osc(.6,t=>p.f1+(p.f0*j-p.f1)*Math.exp(-t/.018)),p.thumpT,.001),0,.15),p.thump);
  h.sat(o,p.drive);h.g(o,t=>.42+1.1*Math.exp(-t/.007)+.25*Math.exp(-t/.05));h.taps(o,[[.0071*j,.32,3500],[.0163*j,.2,2200]]);
  h.mix(o,h.ex(h.lp(h.pn(d,r),t=>400+p.tailF*Math.exp(-t/p.tailT)),p.tailT,.01),p.tail);
  for(const[t,f,a]of p.mech||[])h.mix(o,h.modal(.08,[[f*j,.012,1],[f*1.71,.008,.7],[f*2.63,.005,.5]]),a,t);
  return h.fade(o,0,.05)};
 const G={
  revolver:{len:.7,crackF:2400,crack:1.3,bodyF:5200,bodyT:.045,body:1.5,barkF:950,bark:1.6,f0:260,f1:85,thumpT:.05,thump:.9,drive:2.2,tailF:2600,tailT:.16,tail:.35},
  colt45:{len:.7,crackF:2000,crack:1,bodyF:4200,bodyT:.05,body:1.6,barkF:720,bark:1.7,f0:220,f1:70,thumpT:.06,thump:1.1,drive:2.3,tailF:2100,tailT:.17,tail:.35,mech:[[.045,2100,.1],[.075,2900,.08]]},
  shotgun:{len:1.1,crackF:1500,crack:1,bodyF:3800,bodyT:.1,body:2.2,barkF:420,barkT:.06,bark:2,f0:170,f1:46,thumpT:.13,thump:1.9,drive:3,tailF:1700,tailT:.28,tail:.6},
  sawed_off:{len:1.2,crackF:1700,crack:1.4,bodyF:4800,bodyT:.12,body:2.6,barkF:360,barkT:.07,bark:2,f0:190,f1:42,thumpT:.15,thump:2.1,drive:4,tailF:2100,tailT:.32,tail:.7},
  rifle:{len:1.2,crackF:2800,crackT:.003,crack:2.4,bodyF:7000,bodyT:.06,body:1.8,barkF:1300,bark:1.5,f0:240,f1:62,thumpT:.09,thump:1.2,drive:3,tailF:3200,tailT:.34,tail:.6},
  bar:{len:.75,crackF:2300,crackT:.003,crack:2,bodyF:5600,bodyT:.062,body:2.1,barkF:880,bark:2,f0:210,f1:54,thumpT:.085,thump:1.7,drive:3.4,tailF:2300,tailT:.18,tail:.4,mech:[[.038,1300,.2],[.07,1750,.16]]},
  thompson:{len:.5,crackF:1900,crack:.8,bodyF:3600,bodyT:.036,body:1.6,barkF:640,barkT:.024,bark:1.9,f0:210,f1:78,thumpT:.045,thump:1.2,drive:2.4,tailF:1800,tailT:.11,tail:.28,mech:[[.03,2500,.16],[.052,3300,.12]]}};
 for(const k in G)R['gun_'+k]=[4,44100,(r,h)=>gun(r,h,G[k]),'e'];
 // Heard from far away: the crack is gone, the boom rolls off the land.
 const far=(r,h,f,t,n)=>{const d=2.6,o=h.z(d),b=h.ex(h.lp(h.wn(.5,r),t2=>120+f*Math.exp(-t2/.05)),t,.003);h.mix(b,h.ex(h.osc(.4,x=>50+70*Math.exp(-x/.03)),t*1.2,.004),.7);h.mix(o,b,1);
  let q=.09;for(let i=0;i<n;i++){q+=r.range(.05,.24);h.mix(o,h.lp(b.slice(),f*.8*Math.exp(-q)),.5*Math.exp(-q*1.7)*r.range(.5,1.2),q)}h.mix(o,h.ex(h.lp(h.pn(d,r),340),.6,.05),.35);return h.fade(o,0,.3)};
 R.far_light=[3,22050,(r,h)=>far(r,h,1300,.05,7),'e'];R.far_heavy=[3,22050,(r,h)=>far(r,h,950,.09,10),'e'];
 // Environment tails, layered under close shots
 R.tail_open=[3,22050,(r,h)=>{const d=2.8,o=h.z(d);h.mix(o,h.ex(h.lp(h.pn(d,r),t=>250+1500*Math.exp(-t/.5)),.55,.03),.7);for(let i=0,q=.12;i<9;i++,q+=r.range(.09,.3)){const b=h.env(h.lp(h.wn(.35,r),1400*Math.exp(-q*.8)),[[0,0],[.03,1],[.35,0]]);h.mix(o,b,.5*Math.exp(-q*1.5),q)}return h.fade(o,.01,.4)},'e'];
 R.tail_town=[3,22050,(r,h)=>{const d=1.7,o=h.z(d);h.mix(o,h.ex(h.lp(h.wn(d,r),t=>500+2800*Math.exp(-t/.25)),.24,.006),.55);for(const q of[.045,.083,.12,.19,.27,.36,.52]){const b=h.ex(h.bp(h.wn(.12,r),1500*Math.exp(-q),.6),.025);h.mix(o,b,1.3*Math.exp(-q*3.4),q*r.range(.93,1.07))}return h.fade(o,.002,.2)},'e'];
 R.tail_room=[3,32000,(r,h)=>{const o=h.ex(h.lp(h.wn(.6,r),t=>900+5000*Math.exp(-t/.1)),.1,.002);h.pk(o,180,2,7);h.pk(o,410,3,5);return h.fade(o,0,.1)},'e'];
 const click=(h,r,f,a=1,t=.01)=>h.g(h.modal(.1,[[f*r.range(.95,1.05),t,1],[f*1.53,t*.7,.8],[f*2.41,t*.5,.6],[f*3.9,t*.3,.4]]),a);
 const thunk=(h,r,f,a=1)=>h.g(h.mix(h.ex(h.lp(h.wn(.15,r),f*5),.018),h.ex(h.osc(.15,f),.03),.8),a);
 const seq=(h,d,l)=>{const o=h.z(d);for(const[t,b,g]of l)h.mix(o,b,g??1,t);return h.fade(o,0,.01)};
 const slide=(h,r,d,f=2600)=>h.env(h.bp(h.wn(d,r),t=>f*(1+.4*t/d),1.4),[[0,0],[d*.3,.35],[d*.8,.5],[d,0]]);
 R.gun_dry=[3,32000,(r,h)=>seq(h,.12,[[0,click(h,r,2300)],[.018,click(h,r,3400,.4)]]),'e'];
 R.gun_cock=[2,32000,(r,h)=>seq(h,.25,[[0,click(h,r,1900,.6)],[.07,click(h,r,2500)],[.085,thunk(h,r,240,.4)]])];
 R.reload_revolver=[2,32000,(r,h)=>seq(h,1.9,[[0,click(h,r,2100)],[.05,slide(h,r,.15),.5],...[0,1,2,3,4,5].map(i=>[.28+i*.03*r.range(.6,1.6),click(h,r,4300,.35,.03)]),...[0,1,2,3,4,5].map(i=>[.65+i*.15,click(h,r,1500+i*40,.4)]),[1.65,click(h,r,1700)],[1.66,thunk(h,r,260,.7)]]),'e'];
 R.reload_mag=[2,32000,(r,h)=>seq(h,1.5,[[0,click(h,r,1500)],[.05,slide(h,r,.18,1800),.6],[.5,thunk(h,r,190,.6)],[.72,thunk(h,r,230)],[.725,click(h,r,1700)],[1.1,slide(h,r,.14,2300),.8],[1.24,click(h,r,1350,1.3)],[1.245,thunk(h,r,210,.7)]]),'e'];
 R.reload_shell=[3,32000,(r,h)=>seq(h,.35,[[0,thunk(h,r,300,.5)],[.06,slide(h,r,.1,1500),.5],[.16,click(h,r,1450)]]),'e'];
 R.pump=[2,32000,(r,h)=>seq(h,.45,[[0,slide(h,r,.1,1600)],[.1,click(h,r,1100)],[.105,thunk(h,r,200)],[.22,slide(h,r,.1,1900)],[.32,click(h,r,1300,1.2)],[.325,thunk(h,r,240)]]),'e'];
 R.bolt=[2,32000,(r,h)=>seq(h,.75,[[0,click(h,r,1900)],[.07,slide(h,r,.13)],[.2,click(h,r,1500)],[.42,slide(h,r,.12)],[.55,click(h,r,1700,1.2)],[.61,thunk(h,r,260,.8)]]),'e'];
 R.weapon_draw=[2,32000,(r,h)=>seq(h,.4,[[0,h.env(h.bp(h.wn(.22,r),1400,.7),[[0,0],[.1,.5],[.22,0]])],[.2,click(h,r,2000,.6)]]),'e'];
 R.shell_casing=[5,32000,(r,h)=>{const o=h.z(.6),f=r.range(3600,5200);let t=0,g=1,s=.13;for(let i=0;i<5;i++){h.mix(o,h.modal(.15,[[f,.03,1],[f*1.47,.02,.7],[f*2.2,.012,.5]]),g,t);t+=s;s*=.6;g*=.55}return h.fade(o)}];
 // --- impacts
 const rico=(r,h)=>{const d=r.range(.45,.85),f=r.range(2400,4600),fl=r.range(18,42);const b=h.osc(d,t=>f*Math.exp(-t*r.k)*(1+.05*Math.sin(t*fl*6.28)),'tri');return b};
 R.ricochet=[6,44100,(r,h)=>{r.k=r.range(.7,2.1);const b=rico(r,h),d=b.length/h.sr;h.g(b,t=>(.65+.35*Math.sin(t*170))*Math.exp(-t*4.5));h.mix(b,h.ex(h.hp(h.wn(.03,r),2500),.003),.9);h.mix(b,h.ex(h.bp(h.wn(d,r),t=>5200*Math.exp(-t*1.5),3),.12),.5);return h.fade(b,0,.08)},'e'];
 R.bullet_whiz=[4,44100,(r,h)=>{const d=.28,c=r.range(.09,.13),b=h.bp(h.wn(d,r),t=>1200+3800/(1+Math.exp((t-c)*70)),2);h.g(b,t=>Math.exp(-Math.pow((t-c)/.035,2)));h.mix(b,h.ex(h.hp(h.wn(.02,r),3000),.0015),.6,c);return b},'e'];
 const dust=(h,r,f,t,g)=>h.g(h.ex(h.lp(h.wn(t*6,r),f),t),g);
 R.impact_dirt=[4,32000,(r,h)=>{const o=h.z(.4);h.mix(o,dust(h,r,1400,.03,1.2));h.mix(o,h.ex(h.osc(.2,t=>70+120*Math.exp(-t/.01)),.03),.9);h.scatter(.35,60,r,t=>h.g(h.ex(h.bp(h.wn(.02,r),r.range(1500,4000),1),.003),.35*(1-t)),o);return h.fade(o)},'e'];
 R.impact_wood=[4,32000,(r,h)=>{const f=r.range(260,420),o=h.modal(.3,[[f,.03,1.2],[f*2.3,.018,.8],[f*3.9,.01,.6],[f*6.1,.006,.4]]);h.mix(o,h.ex(h.hp(h.wn(.06,r),1200),.007),1.1);h.scatter(.2,50,r,t=>h.ex(h.bp(h.wn(.01,r),r.range(1800,4500),2),.002),o);return h.fade(o)},'e'];
 R.impact_metal=[5,44100,(r,h)=>{const f=r.range(420,900),o=h.modal(.6,[[f,.07,1],[f*1.83,.09,.8],[f*2.71,.06,.7],[f*4.13,.04,.6],[f*6.4,.025,.4]]);h.mix(o,h.ex(h.wn(.05,r),.004),1.4);return h.fade(h.sat(o,1.6))},'e'];
 R.impact_stone=[4,32000,(r,h)=>{const o=h.ex(h.hp(h.wn(.3,r),1600),.012);h.mix(o,h.modal(.1,[[r.range(1700,2400),.008,1.2]]),1);h.scatter(.28,70,r,t=>h.g(h.ex(h.bp(h.wn(.012,r),r.range(2500,6500),2),.002),1-t),o);return h.fade(o)},'e'];
 R.impact_flesh=[4,32000,(r,h)=>{const o=h.ex(h.lp(h.wn(.25,r),650),.03);h.mix(o,h.ex(h.osc(.2,t=>60+90*Math.exp(-t/.012)),.035),1);h.mix(o,h.ex(h.bp(h.wn(.12,r),1700,1),.015),.4,.008);return h.fade(o)},'e'];
 R.impact_water=[3,32000,(r,h)=>{const o=h.z(.6);h.mix(o,h.ex(h.bp(h.wn(.4,r),1800,.6),.07,.004),1);h.mix(o,h.ex(h.osc(.25,t=>300+900*t),.05),.5,.03);h.scatter(.5,40,r,t=>{const f=r.range(700,2200);return h.g(h.ex(h.osc(.03,q=>f*(1+q*12)),.008),.4*(1-t))},o);return h.fade(o)}];
 R.impact_glass=[4,44100,(r,h)=>{const o=h.z(.4);for(let i=0;i<9;i++){const f=r.range(2600,8000);h.mix(o,h.modal(.2,[[f,r.range(.01,.05),1]]),.35,r()*.05)}h.mix(o,h.ex(h.hp(h.wn(.05,r),3000),.005),.8);return h.fade(o)},'e'];
 R.glass_break=[4,44100,(r,h)=>{const d=1.5,o=h.z(d);h.mix(o,h.ex(h.hp(h.wn(.2,r),2200),.022),1.3);h.mix(o,h.ex(h.lp(h.wn(.1,r),700),.015),.8);
   for(let i=0;i<85;i++){const t=Math.pow(r(),2.4)*1.1,f=r.range(1900,9500);h.mix(o,h.modal(.3,[[f,r.range(.008,.07),1],[f*1.58,r.range(.005,.03),.6]]),.42*Math.exp(-t*2.2)*r.range(.3,1),.01+t)}return h.fade(o,0,.2)},'e'];
 R.bottle_break=[3,44100,(r,h)=>{const o=h.z(.8);h.mix(o,h.ex(h.hp(h.wn(.1,r),2500),.01),1);for(let i=0;i<30;i++){const t=Math.pow(r(),2)*.5;h.mix(o,h.modal(.2,[[r.range(2400,8000),r.range(.008,.05),1]]),.45*Math.exp(-t*4),t)}return h.fade(o)}];
 const boom=(r,h,big)=>{const d=big?4.2:3,o=h.z(d);h.mix(o,h.ex(h.wn(.05,r),.004),1.4);h.mix(o,h.ex(h.lp(h.wn(d,r),t=>70+4200*Math.exp(-t/.07)+500*Math.exp(-t/.5)),big?.55:.32,.002),2.4);
  h.mix(o,h.ex(h.osc(1.6,t=>28+85*Math.exp(-t/.07)),big?.42:.28,.003),2.4);h.sat(o,3.4);h.mix(o,h.ex(h.lp(h.bn(d,r),180),big?1.1:.7,.15),1.6);
  h.scatter(d*.7,big?45:25,r,t=>h.g(h.ex(h.bp(h.wn(.04,r),r.range(500,3600),1.4),.007),.28*(1-t)*Math.min(1,t*6)),o);for(let i=0;i<4;i++)h.mix(o,h.ex(h.lp(h.wn(.5,r),500),.11,.02),.5*Math.exp(-i*.5),.35+i*r.range(.17,.3));return h.fade(o,0,.6)};
 R.explosion=[3,32000,(r,h)=>boom(r,h,1),'e'];R.explosion_small=[2,32000,(r,h)=>boom(r,h,0),'e'];
 R.explosion_far=[2,16000,(r,h)=>{const d=4.5,o=h.ex(h.lp(h.bn(d,r),t=>60+320*Math.exp(-t/.7)),.95,.02);h.mix(o,h.ex(h.osc(1.2,t=>30+30*Math.exp(-t/.1)),.4,.01),1);for(let i=1;i<6;i++)h.mix(o,h.ex(h.lp(h.bn(1.4,r),220),.3,.08),.6/i,i*r.range(.3,.5));return h.fade(o,0,.8)},'e'];
 R.debris=[3,32000,(r,h)=>h.fade(h.scatter(1.4,55,r,t=>{const f=r.range(200,1400);return h.g(h.mix(h.modal(.12,[[f,.014,1],[f*2.7,.008,.6]]),h.ex(h.lp(h.wn(.05,r),2500),.008),.7),(1-t)*r.range(.2,1))},h.z(1.7)),0,.2)];
 R.fuse=[1,32000,(r,h)=>{const b=h.hp(h.wn(2.4,r),2600);let e=.6;h.g(b,()=>{e+=(r.range(.2,1)-e)*.02;return e});h.scatter(2.3,60,r,()=>h.ex(h.hp(h.wn(.01,r),3000),.0015),b);return h.loop(b,.3)},'l'];
 R.whoosh=[4,32000,(r,h)=>{const d=r.range(.22,.32),b=h.bp(h.wn(d,r),t=>500+1700*Math.sin(Math.PI*t/d),1.5);return h.g(b,t=>Math.pow(Math.sin(Math.PI*Math.min(1,t/d)),2))},'e'];
 R.fire_whoosh=[2,32000,(r,h)=>{const b=h.lp(h.wn(1.4,r),t=>300+2600*Math.exp(-Math.pow((t-.18)/.25,2)),.8);h.env(b,[[0,0],[.15,1],[.5,.4],[1.4,0]]);h.mix(b,h.ex(h.bn(1.2,r),.25,.05),.7);return b}];
 R.gas_hiss=[1,32000,(r,h)=>h.loop(h.bp(h.wn(2.5,r),4200,.6),.5),'l'];
 // --- melee and bodies
 R.punch=[5,32000,(r,h)=>{const o=h.ex(h.lp(h.wn(.22,r),r.range(900,1500)),.02);h.mix(o,h.ex(h.osc(.2,t=>55+140*Math.exp(-t/.012)),.045),1.2);h.mix(o,h.ex(h.bp(h.wn(.05,r),2400,1),.005),.5);return h.fade(h.sat(o,2))},'e'];
 R.bat_hit=[3,32000,(r,h)=>{const o=h.modal(.25,[[r.range(420,520),.03,1],[1180,.016,.8],[2100,.01,.5]]);h.mix(o,h.ex(h.lp(h.wn(.2,r),800),.03),1);return h.fade(h.sat(o,1.5))}];
 R.stab=[3,32000,(r,h)=>{const o=h.ex(h.bp(h.wn(.25,r),2800,1),.02);h.mix(o,h.ex(h.lp(h.wn(.2,r),500),.035),1,.015);return h.fade(o)}];
 R.body_fall=[4,32000,(r,h)=>{const o=h.z(.8);for(const[t,g]of[[0,.6],[r.range(.1,.16),1],[r.range(.26,.36),.4]]){h.mix(o,h.ex(h.lp(h.wn(.25,r),420),.045,.004),g*1.3,t);h.mix(o,h.ex(h.osc(.2,t2=>45+60*Math.exp(-t2/.02)),.05),g,t)}h.mix(o,h.env(h.bp(h.wn(.5,r),1500,.6),[[0,0],[.15,.18],[.5,0]]),1);return h.fade(o)},'e'];
 R.cloth=[3,22050,(r,h)=>{const b=h.bp(h.wn(.3,r),1700,.6);return h.g(b,t=>Math.sin(Math.PI*t/.3)*(.6+.4*Math.sin(t*90)))}];
 // --- footsteps: heel then toe
 const step=(h,r,heel,toe)=>{const o=h.z(.36);h.mix(o,heel(),1,0);h.mix(o,(toe||heel)(),r.range(.35,.55),r.range(.07,.1));return h.fade(o,.0005,.03)};
 const th=(h,r,f,t)=>h.ex(h.osc(.12,q=>f*(1+1.2*Math.exp(-q/.008))),t);
 R.step_grass=[5,32000,(r,h)=>step(h,r,()=>h.mix(h.env(h.bp(h.wn(.16,r),r.range(2200,3400),.6),[[0,0],[.03,.6],[.16,0]]),th(h,r,75,.02),.8)),'e'];
 R.step_dirt=[5,32000,(r,h)=>step(h,r,()=>{const o=h.ex(h.lp(h.wn(.16,r),r.range(1000,1700)),.022,.002);h.mix(o,th(h,r,80,.02),.9);h.scatter(.12,90,r,()=>h.g(h.ex(h.bp(h.wn(.01,r),r.range(1800,4200),1.5),.002),.25),o);return o}),'e'];
 R.step_gravel=[5,32000,(r,h)=>step(h,r,()=>{const o=h.mix(h.z(.2),th(h,r,85,.015),.5);for(let i=0;i<34;i++){const t=r()*.13;h.mix(o,h.ex(h.bp(h.wn(.018,r),r.range(1700,6200),2.2),.0032),r.range(.3,1)*(1-t*5),t)}return o}),'e'];
 R.step_sand=[4,32000,(r,h)=>step(h,r,()=>h.env(h.bp(h.wn(.2,r),r.range(1300,2100),.7),[[0,0],[.05,.8],[.2,0]])),'e'];
 R.step_mud=[5,32000,(r,h)=>step(h,r,()=>{const o=h.env(h.lp(h.wn(.2,r),700),[[0,0],[.012,1],[.2,0]]);const f=r.range(260,420);h.mix(o,h.ex(h.osc(.09,t=>f*(1+t*14)),.022),.8,.05);h.mix(o,h.ex(h.bp(h.wn(.1,r),1900,1.4),.02),.5,.07);return o}),'e'];
 R.step_wood=[5,32000,(r,h)=>step(h,r,()=>{const f=r.range(125,185),o=h.modal(.2,[[f,.04,1.2],[f*2.2,.025,.7],[f*3.7,.014,.5],[f*6.8,.006,.35]]);h.mix(o,h.ex(h.bp(h.wn(.04,r),2400,.8),.004),.7);return o}),'e'];
 R.step_stone=[5,32000,(r,h)=>step(h,r,()=>{const o=h.ex(h.bp(h.wn(.08,r),r.range(1700,2500),.8),.007);h.mix(o,h.modal(.05,[[r.range(900,1250),.006,1]]),.8);h.mix(o,th(h,r,100,.014),.7);return o}),'e'];
 R.step_metal=[4,32000,(r,h)=>step(h,r,()=>{const f=r.range(300,480),o=h.modal(.3,[[f,.05,1],[f*2.41,.06,.6],[f*3.93,.035,.5]]);h.mix(o,h.ex(h.wn(.04,r),.004),.7);return o})];
 R.step_water=[5,32000,(r,h)=>{const o=h.env(h.bp(h.wn(.45,r),1200,.5),[[0,0],[.04,1],[.2,.35],[.45,0]]);h.scatter(.4,35,r,t=>{const f=r.range(500,1700);return h.g(h.ex(h.osc(.03,q=>f*(1+q*14)),.009),.45*(1-t))},o);return h.fade(o)},'e'];
 R.step_carpet=[3,22050,(r,h)=>step(h,r,()=>h.mix(h.ex(h.lp(h.wn(.12,r),600),.02,.004),th(h,r,70,.02),.6))];
 R.land=[2,32000,(r,h)=>{const o=h.ex(h.lp(h.wn(.3,r),800),.04,.002);h.mix(o,h.ex(h.osc(.25,t=>50+80*Math.exp(-t/.015)),.06),1.2);return h.fade(o)},'e'];
 R.splash=[2,32000,(r,h)=>{const o=h.env(h.bp(h.wn(1.3,r),t=>2200-1100*t,.5),[[0,0],[.02,1],[.3,.5],[1.3,0]]);h.mix(o,h.ex(h.lp(h.wn(.3,r),400),.06),1.2);h.scatter(1.1,50,r,t=>{const f=r.range(400,1900);return h.g(h.ex(h.osc(.05,q=>f*(1+q*9)),.013),.5*(1-t))},o);return h.fade(o)}];
 // --- vehicle damage
 const crash=(r,h,d,k)=>{const o=h.z(d);h.mix(o,h.ex(h.lp(h.wn(.5,r),t=>300+5000*Math.exp(-t/.03)),.03+.05*k),2);h.mix(o,h.ex(h.osc(.4,t=>38+90*Math.exp(-t/.02)),.05+.07*k),1.7*k);
  const n=3+Math.round(6*k);for(let i=0;i<n;i++){const f=r.range(150,900),t=i?r()*.18*d:0;h.mix(o,h.modal(d*.7,[[f,.06+.07*k,1],[f*1.59,.08,.8],[f*2.33,.06,.8],[f*3.71,.04,.6],[f*5.3,.03,.5]]),.5*r.range(.4,1),t)}h.sat(o,2.4);
  h.scatter(d*.75,30*k+12,r,t=>{const f=r.range(700,5200);return h.g(h.modal(.12,[[f,.018,1],[f*1.7,.01,.7]]),.32*(1-t)*r())},o);if(k>.7)for(let i=0;i<34;i++){const t=.06+Math.pow(r(),2)*.9;h.mix(o,h.modal(.2,[[r.range(2500,8500),r.range(.01,.05),1]]),.2*Math.exp(-t*2),t)}return h.fade(o,0,.15)};
 R.crash_light=[4,32000,(r,h)=>crash(r,h,.6,.25),'e'];R.crash_medium=[3,32000,(r,h)=>crash(r,h,1.2,.6),'e'];R.crash_heavy=[3,32000,(r,h)=>crash(r,h,2,1),'e'];
 R.scrape_metal=[1,32000,(r,h)=>{const b=h.wn(2.6,r),o=h.z(2.6);for(const[f,q]of[[610,9],[1130,12],[1890,14],[2950,12],[4300,8]]){h.mix(o,h.bp(b.slice(),t=>f*(1+.05*Math.sin(t*7+f)),q),1.4)}let e=.5;h.g(o,()=>{e+=(r()-e)*.006;return .2+e});return h.loop(o,.5)},'l'];
 R.tyre_pop=[3,32000,(r,h)=>{const o=h.ex(h.lp(h.wn(.9,r),t=>600+6000*Math.exp(-t/.02)),.025);h.mix(o,h.ex(h.osc(.2,t=>60+160*Math.exp(-t/.01)),.05),1.4);h.sat(o,2);h.mix(o,h.env(h.bp(h.wn(.8,r),3600,.8),[[0,0],[.03,.4],[.8,0]]),1,.02);return h.fade(o)},'e'];
 R.backfire=[3,32000,(r,h)=>{const o=h.z(.6);h.mix(o,h.ex(h.lp(h.wn(.3,r),t=>300+3000*Math.exp(-t/.02)),.03),1.6);h.mix(o,h.ex(h.osc(.2,t=>70+90*Math.exp(-t/.01)),.04),1.3);h.sat(o,2.4);h.taps(o,[[.06,.3,900],[.13,.15,600]]);return h.fade(o)},'e'];
 return R;
}
