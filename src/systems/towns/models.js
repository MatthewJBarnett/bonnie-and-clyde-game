// Our own Blender models (public/assets/<area>/catalog.json) placed by the kit. One InstancedMesh per model part for the whole city, refilled from the
// cells near the camera, so a street full of crates and lamps costs a few dozen draw calls. A missing model leaves the hand-built geometry in place.
import * as THREE from 'three';
const AREAS=['props','furniture'],NEAR=34,MAX={low:60,medium:80,high:110,ultra:150};
export function createModels(ctx){const cat=new Map(),live=new Map(),lit=[],group=new THREE.Group();group.name='towns_models';ctx.scene.add(group);const M=new THREE.Matrix4(),Qt=new THREE.Quaternion(),UP=new THREE.Vector3(0,1,0),P=new THREE.Vector3(),Sc=new THREE.Vector3();
 const ready=Promise.all(AREAS.map(async a=>{try{const r=await fetch(`assets/${a}/catalog.json`);if(!r.ok)return;for(const e of await r.json())if(e?.name&&!/^zz|^kit_/.test(e.name))cat.set(a+'/'+e.name,e)}catch{}}));
 // names: 'props/crate' or a list in order of preference
 const pick=names=>{for(const n of Array.isArray(names)?names:[names])if(cat.has(n))return n;return null};
 async function open(n){const m={parts:[[],[]],n,ok:false};live.set(n,m);const g=await ctx.assets.load(n);if(!g){cat.delete(n);return}const e=cat.get(n),base=n.split('/')[1];g.scene.updateMatrixWorld(true);const lodOf=o=>{for(let p=o;p;p=p.parent){const q=/_LOD(\d)$/.exec(p.name||'');if(q)return+q[1]}return 0};const has1=Object.keys(g.nodes).some(k=>/_LOD[12]$/.test(k));
  g.scene.traverse(o=>{if(!o.isMesh||/^col_/.test(o.name)||/^col_/.test(o.parent?.name||''))return;const l=lodOf(o);if(l>1&&Object.keys(g.nodes).some(k=>/_LOD1$/.test(k)))return;let mat=o.material;if(/lit|lamp|bulb/i.test(mat.name||'')){mat=mat.clone();mat.userData.e=mat.emissiveIntensity||1;if(!mat.emissive?.getHex())mat.emissive=new THREE.Color(0xffc27a);lit.push(mat)}
   for(const band of l===0?(has1?[0]:[0,1]):[1])m.parts[band].push({geo:o.geometry,mat,mx:o.matrixWorld.clone(),im:null})});m.ok=true}
 function part(p,n){if(!p.im||p.im.instanceMatrix.count<n){if(p.im){group.remove(p.im);p.im.dispose()}p.im=new THREE.InstancedMesh(p.geo,p.mat,Math.max(8,Math.ceil(n*1.5)));p.im.frustumCulled=false;p.im.receiveShadow=true;p.im.castShadow=true;group.add(p.im)}return p.im}
 function refresh(cells,cam,gone){const lists=new Map();for(const c of cells)for(const i of c.inst||[]){if(gone(i.key))continue;const d=(i.x-cam.x)**2+(i.z-cam.z)**2,mx=MAX[ctx.quality]||80;if(d>mx*mx)continue;const b=d<NEAR*NEAR?0:1;let l=lists.get(i.n);if(!l)lists.set(i.n,l=[[],[]]);l[b].push(i)}
  for(const n of lists.keys())if(!live.has(n))open(n);
  for(const[n,m]of live){if(!m.ok)continue;const l=lists.get(n)||[[],[]];for(const b of[0,1])for(const p of m.parts[b]){const q=l[b];if(!q.length){if(p.im)p.im.count=0,p.im.visible=false;continue}const im=part(p,q.length);im.visible=true;im.count=q.length;im.castShadow=b===0;q.forEach((i,k)=>{M.compose(P.set(i.x,i.y,i.z),Qt.setFromAxisAngle(UP,i.h),Sc.setScalar(i.s||1)).multiply(p.mx);im.setMatrixAt(k,M)});im.instanceMatrix.needsUpdate=true}}}
 return{ready,cat,pick,refresh,night(v){for(const m of lit)m.emissiveIntensity=m.userData.e*(.15+v)}}}
