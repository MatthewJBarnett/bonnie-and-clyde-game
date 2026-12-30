const PC={c:0,d:2,e:4,f:5,g:7,a:9,b:11};
export const midi=s=>{const m=/^([a-g])([#b]*)(-?\d)$/i.exec(s);let p=PC[m[1].toLowerCase()];for(const c of m[2])p+=c==='#'?1:-1;return p+12*(+m[3]+1)};
const Q={'':[0,4,7],m:[0,3,7],7:[0,4,7,10],m7:[0,3,7,10],maj7:[0,4,7,11],6:[0,4,7,9],m6:[0,3,7,9],dim:[0,3,6],dim7:[0,3,6,9],m7b5:[0,3,6,10],9:[0,4,7,10,14],'+':[0,4,8],sus4:[0,5,7],'7b9':[0,4,7,10,13],add9:[0,4,7,14],mb6:[0,3,7,8]};
const SC={maj:[0,2,4,5,7,9,11],dom:[0,2,4,5,7,9,10],min:[0,2,3,5,7,9,10],aeo:[0,2,3,5,7,8,10],dim:[0,2,3,5,6,8,9,11]};
const cc=new Map();
export function chord(s){let c=cc.get(s);if(c)return c;const m=/^([A-G])([#b]?)([^/]*)(?:\/([A-G][#b]?))?$/.exec(s);if(!m||!Q[m[3]])throw new Error('bad chord '+s);
 const root=(PC[m[1].toLowerCase()]+(m[2]==='#'?1:m[2]==='b'?11:0))%12,iv=Q[m[3]];const bass=m[4]?(PC[m[4][0].toLowerCase()]+(m[4][1]==='#'?1:m[4][1]==='b'?11:0))%12:root;
 const k=m[3];c={name:s,root,bass,iv,pcs:iv.map(i=>(root+i)%12),minor:iv.includes(3),scale:(k.includes('dim')||k==='m7b5'?SC.dim:k[0]==='7'||k==='9'?SC.dom:iv.includes(3)?SC.min:SC.maj).map(i=>(root+i)%12)};cc.set(s,c);return c}
// 'g4:1 a4 b4:.5 r:1 | ...' ; a missing duration repeats the last one. Returns bars of {t,d,m}
export function melody(txt,beats){return txt.split('|').map((b,bi)=>{let t=0,d=1;const out=[];for(const k of b.trim().split(/\s+/)){if(!k)continue;const[n,x]=k.split(':');if(x)d=+x;if(n!=='r')out.push({t,d,m:midi(n)});t+=d}
 if(Math.abs(t-beats)>.01)throw new Error('melody bar '+(bi+1)+' has '+t+' beats: '+b);return out})}
export const chords=(txt,beats)=>txt.split('|').map(b=>{const k=b.trim().split(/\s+/),l=beats/k.length;return k.map((n,i)=>({c:chord(n),t:i*l,d:l}))});
// nearest pitch with one of the pitch classes
export const near=(pcs,m)=>{for(let k=0;k<12;k++){if(pcs.includes(((m+k)%12+12)%12))return m+k;if(pcs.includes(((m-k)%12+12)%12))return m-k}return m};
export const above=(pcs,m)=>{do m++;while(!pcs.includes(m%12));return m};export const below=(pcs,m)=>{do m--;while(!pcs.includes((m%12+12)%12));return m};
export const pcNear=(pc,m)=>near([pc],m);
// close voicing of n notes, led smoothly from the previous one
export function voicing(c,prev,center,n=3){let pcs=c.pcs;if(pcs.length>n)pcs=n===3&&pcs.length===4?[pcs[1],pcs[2],pcs[3]]:pcs.length>4?[pcs[1],pcs[3],pcs[4],pcs[2]].slice(0,n):pcs.slice(0,n);let best=null,bs=1e9;
 for(let inv=0;inv<pcs.length;inv++)for(const o of[-12,0,12]){const v=[];let m=pcNear(pcs[inv],center+o-4);v.push(m);for(let i=1;i<n;i++){m=above([pcs[(inv+i)%pcs.length]],m);v.push(m)}let s=0;const mid=v.reduce((a,b)=>a+b)/n;s+=Math.abs(mid-center)*.5;if(prev)for(let i=0;i<n;i++)s+=Math.abs(v[i]-(prev[i]??v[i]));if(s<bs){bs=s;best=v}}return best}
