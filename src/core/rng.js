export function rng(seed=1){let a=(typeof seed==='string'?hash(seed):seed)>>>0;const r=()=>{a=(a+0x6D2B79F5)|0;let t=Math.imul(a^a>>>15,1|a);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296};
 r.range=(lo,hi)=>lo+r()*(hi-lo);r.int=(lo,hi)=>Math.floor(r.range(lo,hi+1));r.pick=a=>a[Math.floor(r()*a.length)];r.chance=p=>r()<p;return r}
export function hash(s){let h=2166136261;for(let i=0;i<s.length;i++)h=Math.imul(h^s.charCodeAt(i),16777619);return h>>>0}
const v=(x,z,s)=>{let h=Math.imul(x,374761393)+Math.imul(z,668265263)+Math.imul(s,1274126177)|0;h=Math.imul(h^h>>>13,1274126177);return((h^h>>>16)>>>0)/4294967295};
export function noise2(x,z,s=0){const X=Math.floor(x),Z=Math.floor(z),f=x-X,g=z-Z,u=f*f*(3-2*f),w=g*g*(3-2*g);
 return (v(X,Z,s)*(1-u)+v(X+1,Z,s)*u)*(1-w)+(v(X,Z+1,s)*(1-u)+v(X+1,Z+1,s)*u)*w} // 0..1
export function fbm(x,z,o=4,s=0){let a=.5,t=0,n=0;for(let i=0;i<o;i++){t+=a*noise2(x,z,s+i);n+=a;a*=.5;x*=2.03;z*=2.03}return t/n}
