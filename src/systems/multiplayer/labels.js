// Names over teammates and the "hold E" prompt. Names step aside when a HUD system is present, which shows them itself.
export function createLabels(ctx){
 const box=document.createElement('div'),tags=new Map(),v=new ctx.THREE.Vector3();box.className='mp-labels';ctx.ui.append(box);
 const help=document.createElement('div');help.className='mp-help';help.hidden=true;const text=document.createElement('span'),bar=document.createElement('i');help.append(text,bar);ctx.ui.append(help);
 const drop=id=>{tags.get(id)?.remove();tags.delete(id)};
 return{
  update(party,hud){const seen=new Set();if(!hud)for(const p of party){const e=p.entity;if(p.local||!e?.object3D?.visible)continue;v.copy(e.pos);v.y+=2.02;const d=v.distanceTo(ctx.camera.position);v.project(ctx.camera);if(v.z>1||d>140)continue;seen.add(p.id);
    let t=tags.get(p.id);if(!t){t=document.createElement('div');box.append(t);tags.set(p.id,t)}const s=p.connected?e.data.down?`${p.name} · down`:p.name:`${p.name} · reconnecting`;if(t.textContent!==s)t.textContent=s;
    t.style.transform=`translate(-50%,-100%) translate(${((v.x+1)/2*innerWidth).toFixed(1)}px,${((1-v.y)/2*innerHeight).toFixed(1)}px)`;t.style.opacity=d>90?.5:1}
   for(const id of [...tags.keys()])if(!seen.has(id))drop(id)},
  prompt(s,k=0){const hud=ctx.sys.hud;if(hud?.prompt){hud.prompt(s,k);return}help.hidden=!s;if(s){if(text.textContent!==s)text.textContent=s;bar.style.width=Math.min(100,k*100)+'%'}},
  clear(){for(const id of [...tags.keys()])drop(id);this.prompt(null)}}}
