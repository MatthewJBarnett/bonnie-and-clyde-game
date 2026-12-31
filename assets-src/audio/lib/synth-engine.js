// Engine loops: a whole number of four-stroke cycles, rendered pulse by pulse at a fixed rpm. Self-contained factory.
// Name: eng_<type>_<layer>_<on|off>; playback crossfades layers and bends pitch between them.
export function createEngineSfx(){
 const TAU=Math.PI*2,R={};
 // fire: firing angles over 720deg with level per cylinder (uneven levels make the burble). pipe: exhaust resonances [Hz,Q,gain]
 const T={
  v8:{rpm:[620,1300,2300,3600],fire:[[0,1],[90,.72],[180,.86],[270,1.05],[360,.68],[450,.95],[540,1.08],[630,.7]],pipe:[[72,2.2,1.5],[138,2.6,1.2],[265,2.4,.8],[620,1.4,.4]],pul:.0042,tap:.16,whine:.05,wt:5.3,drive:2},
  a4:{rpm:[480,950,1600,2300],fire:[[0,1],[180,.84],[360,.95],[540,.78]],pipe:[[62,2,1.4],[128,2.4,1],[330,2,.7],[800,1.3,.4]],pul:.0055,tap:.4,whine:.12,wt:7.7,drive:1.7},
  t4:{rpm:[400,800,1300,1800],fire:[[0,1],[180,.7],[360,.92],[540,.62]],pipe:[[78,2,1.2],[170,2.5,1],[420,2.2,.8],[980,1.5,.5]],pul:.0065,tap:.55,whine:.32,wt:11.3,drive:1.6},
  i6:{rpm:[550,1100,2000,3000],fire:[[0,1],[120,.92],[240,.97],[360,.9],[480,1],[600,.94]],pipe:[[84,2,1.4],[190,2.4,1],[380,2,.6]],pul:.0044,tap:.2,whine:.07,wt:6.1,drive:1.8},
  i8:{rpm:[500,1050,1900,2900],fire:[[0,1],[90,.97],[180,.99],[270,.96],[360,1],[450,.97],[540,.98],[630,.96]],pipe:[[66,1.8,1.5],[124,2,1],[230,1.7,.5]],pul:.005,tap:.09,whine:.05,wt:5.7,drive:1.5},
  truck:{rpm:[420,850,1450,2100],fire:[[0,1.05],[120,.85],[240,1],[360,.8],[480,1],[600,.88]],pipe:[[48,2,1.7],[98,2.4,1.3],[215,2.2,.8],[540,1.5,.4]],pul:.0065,tap:.35,whine:.26,wt:9.1,drive:2.4},
  twin:{rpm:[600,1300,2300,3500],fire:[[0,1.1],[315,1]],pipe:[[88,2,1.4],[185,2.6,1.2],[430,2,.8],[1100,1.3,.5]],pul:.0045,tap:.3,whine:.06,wt:5,drive:2.8},
  johnny:{rpm:[320,520,750,950],fire:[[0,1.1],[180,1]],pipe:[[54,2.4,1.7],[112,2.8,1.2],[260,2.4,.8]],pul:.009,tap:.35,whine:.14,wt:8,drive:2.4}};
 // Idling is heard longest, at the kerb: eight seconds before anything comes back, or the ear learns the limp by heart.
 const make=(k,li,on)=>(r,h)=>{const p=T[k],rpm=p.rpm[li],cyc=120/rpm,n=Math.max(6,Math.ceil([8,6,4.5,4][li]/cyc)),d=n*cyc,N=Math.round(d*h.sr),D=N/h.sr;
  const two=h.z(D*2+.001),gas=h.z(D*2+.001),mech=h.z(D*2+.001);const jit=[];const lvl=[];for(let i=0;i<n*p.fire.length;i++)jit.push((r()-.5)*.012*cyc*(on?.5:1)),lvl.push(r.range(on?.88:.55,on?1.08:1.1)*(!on&&r()<(li?.12:.05)?.15:1));
  const pw=p.pul*(on?1:1.35)*Math.pow(p.rpm[1]/rpm,.35);
  const w=Math.round(pw*7*h.sr),shape=new Float32Array(w);for(let i=0;i<w;i++){const t=i/h.sr;shape[i]=(1-Math.exp(-t/(pw*(on?.1:.35))))*Math.exp(-t/pw)-.35*Math.exp(-Math.pow((t-pw*3.4)/(pw*1.2),2))}
  const gs=[];for(let q=0;q<5;q++)gs.push(h.ex(h.wn(pw*8,r),pw*1.7,pw*.3));
  const tp=[];for(let q=0;q<4;q++)tp.push(h.modal(.02,[[r.range(1700,2300),.0022,1],[r.range(3300,4600),.0014,.8]]));
  for(let rep=0;rep<3;rep++)for(let c=0;c<n;c++)for(let f=0;f<p.fire.length;f++){const i=c*p.fire.length+f,t=Math.max(0,rep*D+(c+p.fire[f][0]/720)*cyc+jit[i]),a=p.fire[f][1]*lvl[i];h.mix(two,shape,a,t);h.mix(gas,gs[i%5],a*a,t);h.mix(mech,tp[f%4],.5+.5*p.fire[f][1],t+cyc*.02);h.mix(mech,tp[(f+2)%4],.4,t+cyc*.055)}
  const o=h.z(D*2+.001);for(const[f,q,a]of p.pipe)h.mix(o,h.bp(two.slice(),f*(on?1:.94),q),a*1.6);h.mix(o,h.lp(two.slice(),on?1700:700),on?.55:.4);
  h.sat(o,p.drive*(on?1:.6));h.mix(o,h.bp(gas,on?1250:800,.5),on?.5:.22);
  // Small loudspeakers give nothing below 150 Hz, and there an idling V-8 was 10 dB under the noise of the street. Less boom, more bark.
  h.pk(o,62,.8,-9);h.pk(o,430,.55,8);h.pk(o,1150,.7,4);
  h.mix(o,mech,p.tap*(on?.6:.8));
  const wf=Math.max(1,Math.round(rpm/60*p.wt*D))/D,wh=h.osc(D*2,wf,'tri');h.mix(wh,h.osc(D*2,Math.round(wf*2.01*D)/D),.4);h.mix(o,wh,p.whine*(on?.6:.8));
  h.lp(o,on?5200:3200,.6);h.hp(o,34);return o.slice(N,N*2)};
 for(const k in T)for(let l=0;l<4;l++){R['eng_'+k+'_'+l+'_on']=[1,32000,make(k,l,true),'l'];R['eng_'+k+'_'+l+'_off']=[1,32000,make(k,l,false),'l']}
 R.__engines=T;return R;
}
