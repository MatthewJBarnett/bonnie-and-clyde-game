import {createKit} from './dsp.js';import {createGunSfx} from './synth-guns.js';import {createWorldSfx} from './synth-world.js';import {createEngineSfx} from './synth-engine.js';import {createInstruments} from './synth-instruments.js';
const FACTORIES=[createKit,createGunSfx,createWorldSfx,createEngineSfx,createInstruments];
// Both the main thread and the worker build the recipe book through this one function.
function assemble(kitF,...books){const K=kitF(),recipes={},meta={};for(const f of books){const b=f();if(b.__zones)meta.zones=b.__zones;if(b.__engines)meta.engines=b.__engines;delete b.__zones;delete b.__engines;Object.assign(recipes,b)}const hs={};
 return{recipes,meta,render(name,v){const rc=recipes[name];if(!rc)return null;const h=hs[rc[1]]||=K.bind(rc[1]),r=K.rng(name+'#'+v),b=rc[2](r,h);return{data:h.norm(b,.92),sr:rc[1]}}}}
export const makeSynth=()=>assemble(...FACTORIES);
export const workerSource=()=>`const S=(${assemble.toString()})(${FACTORIES.map(f=>'('+f.toString()+')').join(',')});
onmessage=e=>{const{id,name,v}=e.data;try{const o=S.render(name,v);postMessage({id,data:o.data,sr:o.sr},[o.data.buffer])}catch(err){postMessage({id,error:String(err&&err.message||err)})}};`;
