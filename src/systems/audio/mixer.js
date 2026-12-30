const clamp=(v,a,b)=>v<a?a:v>b?b:v;
// Graph: voices -> buses (music sfx amb voice ui) -> world filter (sfx, amb, voice) -> master -> concussion filter -> limiter -> soft clip -> out
export class Mixer{
 constructor(ac,bank,quality){this.ac=ac;this.bank=bank;const G=v=>{const g=ac.createGain();g.gain.value=v;return g};const F=(t,f)=>{const n=ac.createBiquadFilter();n.type=t;n.frequency.value=Math.min(f,ac.sampleRate*.49);n.Q.value=.5;return n};
  this.master=G(1);this.lp=F('lowpass',20000);const c=ac.createDynamicsCompressor();c.threshold.value=-12;c.knee.value=8;c.ratio.value=10;c.attack.value=.003;c.release.value=.18;this.makeup=G(.62);
  const ws=ac.createWaveShaper(),cv=new Float32Array(1025);for(let i=0;i<1025;i++){const x=i/512-1,a=Math.abs(x);cv[i]=Math.sign(x)*(a<.7?a:.7+.28*Math.tanh((a-.7)/.28))}ws.curve=cv;
  this.master.connect(this.lp);this.lp.connect(c);c.connect(this.makeup);this.makeup.connect(ws);ws.connect(ac.destination);this.limiter=c;
  this.world=F('lowpass',20000);this.worldG=G(1);this.world.connect(this.worldG);this.worldG.connect(this.master);
  this.bus={};for(const k of['music','sfx','amb','voice','ui']){const vol=G(1),dk=G(1),inp=G(1);inp.connect(dk);dk.connect(vol);vol.connect(k==='music'||k==='ui'?this.master:this.world);this.bus[k]={in:inp,duck:dk,vol}}
  // Space reverb: two convolvers cross-faded so the room can change without a click
  this.rev=G(1);this.revOut=G(1);this.revOut.connect(this.world);this.conv=[0,1].map(()=>{const n=ac.createConvolver(),i=G(0),o=G(1);this.rev.connect(i);i.connect(n);n.connect(o);o.connect(this.revOut);return{n,i,o,name:null}});this.cur=0;
  // Music has its own plate so the room you stand in does not colour the score
  this.mrev=G(quality==='low'?.7:.9);this.mconv=ac.createConvolver();this.mrev.connect(this.mconv);this.mconv.connect(this.bus.music.in);
  this.vol={master:.8,music:.6,sfx:.9,voice:.9};this.ducks=[];this.duckNow=1;this.applyVolumes(0)}
 ir(name){const b=[0,1].map(v=>this.bank.get('ir_'+name,v)||this.bank.renderNow('ir_'+name,v));const o=new AudioBuffer({length:b[0].length,sampleRate:b[0].sampleRate,numberOfChannels:2});o.copyToChannel(b[0].getChannelData(0),0);o.copyToChannel(b[1].getChannelData(0),1);return o}
 initMusicReverb(){if(!this.mconv.buffer)this.mconv.buffer=this.ir('plate')}
 setSpace(name,level=1){const t=this.ac.currentTime;const c=this.conv[this.cur];if(c.name===name){if(c.level!==level){c.level=level;c.i.gain.setTargetAtTime(level,t,.4)}return}const n=this.conv[1-this.cur];if(n.busy>t)return;try{n.n.buffer=this.ir(name)}catch{return}n.name=name;n.level=level;n.i.gain.cancelScheduledValues(t);n.i.gain.setTargetAtTime(level,t,.15);c.i.gain.setTargetAtTime(0,t,.15);c.busy=t+3;this.cur=1-this.cur}
 applyVolumes(tc=.05){const v=this.vol,t=this.ac.currentTime,s=(p,x)=>tc?p.setTargetAtTime(x,t,tc):(p.value=x);const q=x=>Math.pow(clamp(+x||0,0,1),1.6);s(this.master.gain,q(v.master)*1.25);s(this.bus.music.vol.gain,q(v.music)*1.1);s(this.bus.sfx.vol.gain,q(v.sfx));s(this.bus.amb.vol.gain,q(v.sfx)*.9);s(this.bus.ui.vol.gain,q(v.sfx));s(this.bus.voice.vol.gain,q(v.voice))}
 // amount 0..1 taken off music and ambience, for seconds
 duck(amount,sec,what='all'){amount=clamp(amount,0,.95);const t=this.ac.currentTime;const d=this.ducks.find(x=>x.what===what&&x.amount>=amount-.02&&x.until>t);if(d){d.until=Math.max(d.until,t+sec);return}if(this.ducks.length<12)this.ducks.push({amount,until:t+sec,what})}
 concuss(k){this.conc=Math.max(this.conc||0,clamp(k,0,1))}
 update(dt,{paused,slow}){const t=this.ac.currentTime;let m=1,a=1;for(let i=this.ducks.length-1;i>=0;i--){const d=this.ducks[i];if(d.until<t){this.ducks.splice(i,1);continue}m=Math.min(m,1-d.amount);if(d.what==='all')a=Math.min(a,1-d.amount*.8)}
  const set=(o,k,p,x,tc)=>{if(Math.abs((o['_'+k]??-9)-x)>.012*Math.max(.02,Math.abs(x))){o['_'+k]=x;p.setTargetAtTime(x,t,tc)}};
  set(this,'dm',this.bus.music.duck.gain,m,m<(this.lastM??1)?.05:.5);set(this,'da',this.bus.amb.duck.gain,a,a<(this.lastA??1)?.04:.4);this.lastM=m;this.lastA=a;
  if(this.conc>0){this.conc=Math.max(0,this.conc-dt*.28);if(this.conc<.02)this.conc=0}const k=this.conc||0,top=Math.min(20000,this.ac.sampleRate*.49);set(this,'lp',this.lp.frequency,top*Math.pow(.022,k),.06);
  set(this,'wf',this.world.frequency,paused?500:slow<.7?900+slow*3500:top,.12);set(this,'wg',this.worldG.gain,paused?.0:1,paused?.12:.2)}
}
