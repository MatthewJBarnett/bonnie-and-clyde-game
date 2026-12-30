import {GLTFLoader} from 'three/examples/jsm/loaders/GLTFLoader.js';
import {clone as cloneSkinned} from 'three/examples/jsm/utils/SkeletonUtils.js';
// ctx.assets.load('vehicles/ford_v8_b400') -> Promise<{scene,animations,nodes:{name:Object3D}}|null>. Cached and shared: never mutate it.
// ctx.assets.instance(path) -> Promise<Object3D|null>, a copy sharing geometry and materials. null means the file is missing: keep your fallback.
export function createAssets(reportError){const loader=new GLTFLoader(),cache=new Map();
 const load=path=>{const p=path.endsWith('.glb')?path:path+'.glb';if(!cache.has(p))cache.set(p,(async()=>{let r;try{r=await fetch('assets/'+p)}catch{return null}
   if(!r.ok)return null;try{const g=await loader.parseAsync(await r.arrayBuffer(),'assets/'),nodes={};g.scene.traverse(o=>{if(o.name)nodes[o.name]=o;if(o.isMesh){o.castShadow=o.receiveShadow=true}});return{scene:g.scene,animations:g.animations,nodes}}
   catch(e){reportError('asset:'+p,e);return null}})());return cache.get(p)};
 return{load,has:async p=>!!(await load(p)),instance:async p=>{const a=await load(p);return a?cloneSkinned(a.scene):null}}}
