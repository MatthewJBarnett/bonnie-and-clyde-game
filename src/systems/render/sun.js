// Three stable cascades in one atlas, driven by three's native SunLight path. Exposes DirectionalLight-like fields.
import * as THREE from 'three';
import {SunLight} from 'three/examples/jsm/lights/SunLight.js';
const N=3,rot=new THREE.Matrix4(),v2l=new THREE.Matrix4(),dir=new THREE.Vector3(),up=new THREE.Vector3(),c=new THREE.Vector3(),O=new THREE.Vector3();
const near=[0,1,2,3].map(()=>new THREE.Vector3()),far=[0,1,2,3].map(()=>new THREE.Vector3()),t=new THREE.Vector3();
class CascadeShadow extends THREE.LightShadow{
 constructor(){super(new THREE.OrthographicCamera(-5,5,5,-5,.5,500));this.isSunLightShadow=true;this._cameras=[];this._matrices=[];this._frustums=[];this._cascadeData=[];
  this._viewportCount=N;this._frameExtents.set(N,1);this.splits=[14,55,230];this._viewports.length=0;
  for(let i=0;i<N;i++){this._cameras.push(new THREE.OrthographicCamera());this._matrices.push(new THREE.Matrix4());this._frustums.push(new THREE.Frustum());this._cascadeData.push(new THREE.Vector4());this._viewports.push(new THREE.Vector4())}}
 getCamera(i=0){return this._cameras[i]}getMatrix(i=0){return this._matrices[i]}getFrustum(i=0){return this._frustums[i]}
 updateMatrices(light,view){if(!view)return;const ins=Math.min(.25,(Math.ceil(this.radius)+1)/this.mapSize.x),res=this.mapSize.x*(1-2*ins),cam=this.camera;
  for(let i=0;i<N;i++)this._viewports[i].set(i+ins,ins,1-2*ins,1-2*ins);
  dir.setFromMatrixPosition(light.matrixWorld).negate().normalize();up.set(0,1,0);if(Math.abs(dir.y)>.99)up.set(0,0,1);rot.lookAt(O,dir,up);v2l.copy(rot).transpose().multiply(view.matrixWorld);
  const zn=view.reversedDepth?1:-1,cn=view.near;
  for(let i=0;i<4;i++){near[i].set(i<2?1:-1,i===0||i===3?1:-1,zn).applyMatrix4(view.projectionMatrixInverse);far[i].copy(near[i]).multiplyScalar(1/cn)} // far = ray at 1 m depth
  let prev=cn;
  for(let i=0;i<N;i++){const e=this.splits[i],fade=e-.12*(e-prev),b=i?this._cascadeData[i-1].z:cn;this._cascadeData[i].set(i?b:-1e10,e,fade,0);
   // minimal sphere around the frustum slice in view space: centre on the view axis
   const k=far[0].x*far[0].x+far[0].y*far[0].y;let cz=Math.min(e,(b+e)*.5*(1+k));let r=Math.sqrt(Math.max((e-cz)**2+k*e*e,(b-cz)**2+k*b*b));r=Math.ceil(r*8)/8;r/=1-1/res;
   c.set(0,0,-cz).applyMatrix4(v2l);const tx=2*r/res;c.x=Math.round(c.x/tx)*tx;c.y=Math.round(c.y/tx)*tx;
   const back=Math.max(120,r*1.5);c.z=Math.ceil((c.z+r+back)/4)*4;c.applyMatrix4(rot);const s=this._cameras[i];s.position.copy(c);s.quaternion.setFromRotationMatrix(rot);
   s.left=s.bottom=-r;s.right=s.top=r;s.near=.5;s.far=2*r+back+8;s.coordinateSystem=cam.coordinateSystem;s._reversedDepth=cam.reversedDepth;s.updateProjectionMatrix();s.updateMatrixWorld();
   this._updateMatrix(s,this._matrices[i],this._frustums[i],this._viewports[i]);prev=e}}
}
export class CascadedSun extends SunLight{constructor(){super(0xffffff,3);this.shadow=new CascadeShadow();this.castShadow=true;this.target=new THREE.Object3D()}}
