export function createBus(){const m=new Map();return{
 on(e,f){(m.get(e)||m.set(e,new Set()).get(e)).add(f);return()=>m.get(e)?.delete(f)},
 once(e,f){const off=this.on(e,p=>{off();f(p)});return off},
 emit(e,p){for(const f of [...(m.get(e)||[])])try{f(p)}catch(err){reportError('bus:'+e,err)}}}}
const seen=new Map();
export function reportError(where,err){const k=where+'|'+(err?.message||err);const n=(seen.get(k)||0)+1;seen.set(k,n);
 if(n===1){console.error('['+where+']',err);(globalThis.__errors||=[]).push({where,message:String(err?.message||err),stack:String(err?.stack||'').slice(0,900)})}}
