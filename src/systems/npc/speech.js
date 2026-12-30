import {V} from './util.js';
const q=V();
// Captions over heads: a small pool of DOM labels, nearest speakers only.
export function createSpeech(S){const {ctx}=S,live=[],free=[],MAX=5;let quietT=0;
 const make=()=>{const el=document.createElement('div');el.style.cssText='position:absolute;left:0;top:0;max-width:230px;padding:5px 11px 6px;font:15px/1.25 Georgia,"Times New Roman",serif;color:#2a2015;background:#efe3c4ee;border-radius:3px;box-shadow:0 1px 5px #0007;text-align:center;pointer-events:none;will-change:transform,opacity;transition:opacity .18s';const t=document.createElement('span'),a=document.createElement('i');a.style.cssText='position:absolute;left:50%;bottom:-6px;margin-left:-6px;border:6px solid transparent;border-bottom:0;border-top-color:#efe3c4ee';el.append(t,a);el._t=t;return el};
 const drop=i=>{const s=live[i];s.el.remove();free.push(s.el);live.splice(i,1)};
 return{live,get busy(){return live.length},
  // prio 0 = small talk, 1 = reaction, 2 = must be heard. Returns seconds, or 0 when nobody would hear it.
  say(e,text,prio=1){if(!e||e.removed||!text)return 0;const cam=ctx.camera.position,d=cam.distanceTo(e.pos),max=prio>1?45:prio?32:17;if(d>max||ctx.input.context==='cutscene'&&prio<2)return 0;
   if(prio===0&&(quietT>0||live.length>=3))return 0;const own=live.findIndex(s=>s.e===e);if(own>=0){if(live[own].prio>prio)return 0;drop(own)}
   if(live.length>=MAX){let w=0;for(let i=1;i<live.length;i++)if(live[i].prio<live[w].prio||live[i].prio===live[w].prio&&live[i].t<live[w].t)w=i;if(live[w].prio>prio)return 0;drop(w)}
   if(prio===0)quietT=.8;let dur=1.1+text.length*.055;const a=ctx.sys.audio?.say?.(e.data?.name||e.data?.role||'Stranger',text);if(Number.isFinite(a)&&a>0)dur=Math.max(dur,a+.4);
   const el=free.pop()||make();el._t.textContent=text;el.style.opacity=0;ctx.ui.appendChild(el);live.push({e,el,t:dur,prio,shown:false});e.rig?.face?.(prio>1?'shout':'talk');ctx.bus.emit('npc:say',{id:e.id,text});return dur},
  update(dt){quietT-=dt;if(!live.length)return;const w=ctx.canvas.clientWidth||innerWidth,h=ctx.canvas.clientHeight||innerHeight,cam=ctx.camera;
   for(let i=live.length-1;i>=0;i--){const s=live[i];s.t-=dt;if(s.t<=0||s.e.removed){drop(i);s.e.rig?.face?.('neutral');continue}
    q.copy(s.e.pos);q.y+=(s.e.data.low?1.15:1.98);const d=cam.position.distanceTo(q);q.project(cam);const on=q.z<1&&Math.abs(q.x)<1.05&&q.y<1.1&&q.y>-1&&ctx.input.context!=='ui';const k=Math.max(.72,Math.min(1.05,1.25-d*.022));
    s.el.style.opacity=on?Math.min(1,s.t*4):0;if(on)s.el.style.transform=`translate(${((q.x*.5+.5)*w).toFixed(1)}px,${((.5-q.y*.5)*h).toFixed(1)}px) translate(-50%,-100%) scale(${k.toFixed(3)})`}}}}
