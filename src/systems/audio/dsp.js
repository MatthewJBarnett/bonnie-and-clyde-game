// DSP toolkit. createKit is SELF-CONTAINED on purpose: its source text is also shipped to a Web Worker (see bank.js),
// so nothing inside may refer to module scope or imports.
export function createKit(){
 const TAU=Math.PI*2;
 const hash=s=>{let h=2166136261;for(let i=0;i<s.length;i++)h=Math.imul(h^s.charCodeAt(i),16777619);return h>>>0};
 const rng=seed=>{let a=(typeof seed==='string'?hash(seed):seed)>>>0;const r=()=>{a=(a+0x6D2B79F5)|0;let t=Math.imul(a^a>>>15,1|a);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296};
  r.range=(lo,hi)=>lo+r()*(hi-lo);r.pick=x=>x[Math.floor(r()*x.length)];r.sign=()=>r()<.5?-1:1;return r};
 const VOW={a:[730,1090,2440],e:[530,1840,2480],i:[300,2250,2950],o:[570,840,2410],u:[320,900,2240],A:[660,1720,2410],U:[440,1020,2240],r:[490,1350,1690]};
 // h: helpers bound to a sample rate. Buffers are Float32Array; processors work in place and return the buffer.
 const bind=(sr)=>{
  const h={sr,VOW};
  const z=h.z=d=>new Float32Array(Math.max(8,Math.round(d*sr)));
  h.wn=(d,r)=>{const b=z(d);for(let i=0;i<b.length;i++)b[i]=r()*2-1;return b};
  h.pn=(d,r)=>{const b=z(d);let a=0,c=0,e=0;for(let i=0;i<b.length;i++){const w=r()*2-1;a=.99765*a+w*.099046;c=.963*c+w*.2965164;e=.57*e+w*1.0526913;b[i]=(a+c+e+w*.1848)*.22}return b};
  h.bn=(d,r)=>{const b=z(d);let a=0;for(let i=0;i<b.length;i++){a=(a+(r()*2-1)*.05)*.995;b[i]=a*3}return b};
  const biq=(type,b,f,q=.7071,db=0)=>{const fn=typeof f==='function';let b0,b1,b2,a1,a2,x1=0,x2=0,y1=0,y2=0;
   const co=fc=>{const w=TAU*Math.min(Math.max(fc,8),sr*.46)/sr,c=Math.cos(w),al=Math.sin(w)/(2*q);let a0;
    if(type==='lp'){b0=(1-c)/2;b1=1-c;b2=b0;a0=1+al;a1=-2*c;a2=1-al}else if(type==='hp'){b0=(1+c)/2;b1=-1-c;b2=b0;a0=1+al;a1=-2*c;a2=1-al}
    else if(type==='bp'){b0=al;b1=0;b2=-al;a0=1+al;a1=-2*c;a2=1-al}else{const A=Math.pow(10,db/40);b0=1+al*A;b1=-2*c;b2=1-al*A;a0=1+al/A;a1=-2*c;a2=1-al/A}
    b0/=a0;b1/=a0;b2/=a0;a1/=a0;a2/=a0};
   co(fn?f(0):f);for(let i=0;i<b.length;i++){if(fn&&!(i&31))co(f(i/sr));const x=b[i],y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2;x2=x1;x1=x;y2=y1;y1=Math.abs(y)<1e-20?0:y;b[i]=y}return b};
  h.lp=(b,f,q)=>biq('lp',b,f,q);h.hp=(b,f,q)=>biq('hp',b,f,q);h.bp=(b,f,q)=>biq('bp',b,f,q);h.pk=(b,f,q,db)=>biq('pk',b,f,q,db);
  h.g=(b,k)=>{if(typeof k==='function')for(let i=0;i<b.length;i++)b[i]*=k(i/sr);else for(let i=0;i<b.length;i++)b[i]*=k;return b};
  h.ex=(b,tau,at=.0004)=>{const n=Math.max(1,at*sr),k=Math.exp(-1/(tau*sr));let e=1;for(let i=0;i<b.length;i++){b[i]*=i<n?i/n:e;if(i>=n)e*=k}return b};
  h.env=(b,p)=>{let j=0;for(let i=0;i<b.length;i++){const t=i/sr;while(j<p.length-2&&t>=p[j+1][0])j++;const a=p[j],c=p[j+1];b[i]*=t<=a[0]?a[1]:t>=c[0]?c[1]:a[1]+(c[1]-a[1])*(t-a[0])/(c[0]-a[0])}return b};
  h.mix=(d,s,g=1,t=0)=>{const o=Math.max(0,Math.round(t*sr)),n=Math.min(s.length,d.length-o);for(let i=0;i<n;i++)d[o+i]+=s[i]*g;return d};
  h.osc=(d,f,w='sin',pw=.5)=>{const b=z(d),fn=typeof f==='function';let p=0;
   const pb=(t,dt)=>t<dt?(t/=dt,t+t-t*t-1):t>1-dt?(t=(t-1)/dt,t*t+t+t+1):0;let dt=(fn?f(0):f)/sr;
   for(let i=0;i<b.length;i++){if(fn&&!(i&7))dt=f(i/sr)/sr;p+=dt;if(p>=1)p-=1;
    b[i]=w==='sin'?Math.sin(TAU*p):w==='saw'?2*p-1-pb(p,dt):w==='tri'?1-4*Math.abs(p-.5):(p<pw?1:-1)+pb(p,dt)-pb((p+1-pw)%1,dt)-2*pw+1}return b};
  // modes: [freq, decay seconds, amp]; struck resonator bank with random phase-free onset
  h.modal=(d,modes)=>{const b=z(d);for(const[f,tau,a]of modes){if(f>sr*.46)continue;const w=TAU*f/sr,k=Math.exp(-1/(tau*sr)),c=2*k*Math.cos(w),k2=k*k;let y1=0,y2=-Math.sin(w)*a/k;const n=Math.min(b.length,Math.ceil(tau*sr*8));
    for(let i=0;i<n;i++){const y=c*y1-k2*y2;y2=y1;y1=y;b[i]+=y}}const q=Math.round(b.length*.15);if(d>.05)for(let i=0;i<q;i++)b[b.length-1-i]*=i/q;return b};
  h.sat=(b,k)=>{const m=1/Math.tanh(k);for(let i=0;i<b.length;i++)b[i]=Math.tanh(b[i]*k)*m;return b};
  h.taps=(b,list)=>{const s=b.slice();for(const[t,g,f]of list){const c=f?h.lp(s.slice(),f):s;h.mix(b,c,g,t)}return b};
  h.pad=(b,d)=>{const o=z(d);o.set(b.subarray(0,Math.min(b.length,o.length)));return o};
  h.rv=(b,time,mix,f=4000)=>{const n=b.length,w=new Float32Array(n);for(const c of[.0297,.0371,.0411,.0437]){const L=Math.round(c*sr),fb=Math.pow(.001,c/time),l=new Float32Array(L);let p=0,s=0;const k=1-Math.exp(-TAU*f/sr);
     for(let i=0;i<n;i++){const o=l[p];s+=(o-s)*k;l[p]=b[i]+s*fb;w[i]+=o*.25;if(++p>=L)p=0}}
   for(const c of[.005,.0017]){const L=Math.round(c*sr),l=new Float32Array(L);let p=0;for(let i=0;i<n;i++){const o=l[p],x=w[i]+o*.7;l[p]=x;w[i]=o-x*.7;if(++p>=L)p=0}}
   for(let i=0;i<n;i++)b[i]+=w[i]*mix;return b};
  h.loop=(b,x=.5)=>{const m=Math.round(x*sr),n=b.length-m,o=b.slice(0,n);for(let i=0;i<m;i++){const t=i/m;o[i]=b[i]*Math.sqrt(t)+b[n+i]*Math.sqrt(1-t)}return o};
  h.scatter=(d,rate,r,make,out)=>{out=out||z(d);const n=Math.round(d*rate);for(let i=0;i<n;i++){const t=r()*d;const s=make(t/d,i);h.mix(out,s,1,t)}return out};
  h.norm=(b,p=.9)=>{let m=1e-9,dc=0;for(let i=0;i<b.length;i++){const v=Math.abs(b[i]);if(v>m)m=v}const k=p/m;for(let i=0;i<b.length;i++)b[i]*=k;return b};
  h.fade=(b,i=.002,o=.01)=>{const a=Math.min(b.length,Math.round(i*sr)),c=Math.min(b.length,Math.round(o*sr));for(let n=0;n<a;n++)b[n]*=n/a;for(let n=0;n<c;n++)b[b.length-1-n]*=n/c;return b};
  // One voiced syllable by formant synthesis. o:{f0|fn, v:'a'|[from,to], dur, c:consonant kind, scale:tract scale, breath, rasp}
  h.syl=(r,o)=>{const d=o.dur||.2,f0=o.f0||120,sc=o.scale||1,F=typeof f0==='function'?f0:t=>f0*(1+.06*Math.sin(Math.min(1,t/d)*3));const jit=o.rasp||0;let j=1;
   const src=h.osc(d,t=>{j+=((1+(r()*2-1)*jit)-j)*.3;return F(t)*j},'saw');h.lp(src,(o.bright||1500)*sc,.5);
   const br=h.wn(d,r);h.mix(src,h.lp(br,5000),o.breath??.05);const v0=VOW[(o.v||'a')[0]]||VOW.a,v1=VOW[(o.v||'a')[1]]||v0,out=z(d);
   const A=[1,.55,.28],Q=[6,9,10];for(let k=0;k<3;k++){const s=src.slice();h.bp(s,t=>{const m=Math.min(1,t/d);return(v0[k]+(v1[k]-v0[k])*m)*sc},Q[k]);h.mix(out,s,A[k]*2.4)}
   h.env(out,[[0,0],[Math.min(.03,d*.2),1],[d*.6,.85],[d,0]]);
   if(o.c==='s'){const s=h.bp(h.wn(.07,r),5200,1.5);h.env(s,[[0,0],[.03,1],[.07,0]]);h.mix(out,s,.22)}
   else if(o.c==='t'){h.mix(out,h.ex(h.bp(h.wn(.025,r),3400,1),.006),.5)}else if(o.c==='b'){h.mix(out,h.ex(h.lp(h.wn(.03,r),700),.008),.5)}
   else if(o.c==='m'){h.mix(out,h.env(h.lp(h.osc(.06,F,'saw'),320),[[0,0],[.02,1],[.06,0]]),.5)}
   return out};
  return h};
 return{bind,rng,hash,TAU};
}
