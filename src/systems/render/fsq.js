// Fullscreen-pass helper.
import * as THREE from 'three';
const cam=new THREE.OrthographicCamera(-1,1,1,-1,0,1),geo=new THREE.BufferGeometry();
geo.setAttribute('position',new THREE.BufferAttribute(new Float32Array([-1,-1,0,3,-1,0,-1,3,0]),3));geo.setAttribute('uv',new THREE.BufferAttribute(new Float32Array([0,0,2,0,0,2]),2));
const mesh=new THREE.Mesh(geo,null);mesh.frustumCulled=false;
export const VERT='varying vec2 vUv;void main(){vUv=uv;gl_Position=vec4(position.xy,0.,1.);}';
export function pass(frag,uniforms={},extra={}){return new THREE.ShaderMaterial({vertexShader:VERT,fragmentShader:frag,uniforms,depthTest:false,depthWrite:false,blending:THREE.NoBlending,toneMapped:false,fog:false,...extra})}
// scissor: [x,y,w,h] in target pixels
export function run(renderer,mat,target,layer=0,scissor=null){const pt=renderer.getRenderTarget(),pf=renderer.getActiveCubeFace(),pm=renderer.getActiveMipmapLevel(),ac=renderer.autoClear;renderer.autoClear=false;mesh.material=mat;
 if(target&&scissor){target.scissorTest=true;target.scissor.set(...scissor)}
 renderer.setRenderTarget(target,layer);const s=renderer.shadowMap.enabled;renderer.shadowMap.enabled=false;renderer.render(mesh,cam);renderer.shadowMap.enabled=s;
 if(target&&scissor)target.scissorTest=false;renderer.setRenderTarget(pt,pf,pm);renderer.autoClear=ac}
export const rt=(w,h,o={})=>new THREE.WebGLRenderTarget(Math.max(1,w|0),Math.max(1,h|0),{type:THREE.HalfFloatType,depthBuffer:false,minFilter:THREE.LinearFilter,magFilter:THREE.LinearFilter,generateMipmaps:false,...o});
