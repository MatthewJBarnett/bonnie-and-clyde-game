// Top-down height map of solid things around the camera: tells shaders what is under a roof.
import * as THREE from 'three';
import {atmo,texTop,bindRT} from './chunks.js';
const DYN={ped:1,vehicle:1,animal:1,pickup:1,player:1};
export function createTop(ctx){const R=ctx.renderer;let rt=null,half=80,lx=1e9,lz=1e9,ly=0,lt=-1e9,n=-1;const cam=new THREE.OrthographicCamera(-half,half,half,-half,1,400);cam.up.set(0,0,-1);
 const mat=new THREE.ShaderMaterial({side:THREE.DoubleSide,fog:false,toneMapped:false,blending:THREE.NoBlending,vertexShader:`#include <common>\n#include <batching_pars_vertex>\n#include <skinning_pars_vertex>\nvarying float vY;void main(){\n#include <batching_vertex>\n#include <skinbase_vertex>\n#include <begin_vertex>\n#include <skinning_vertex>\nvec4 w=vec4(transformed,1.);\n#ifdef USE_BATCHING\nw=batchingMatrix*w;\n#endif\n#ifdef USE_INSTANCING\nw=instanceMatrix*w;\n#endif\nw=modelMatrix*w;vY=w.y;gl_Position=projectionMatrix*viewMatrix*w;}`,fragmentShader:'varying float vY;void main(){gl_FragColor=vec4(vY,0.,0.,1.);}'});
 const hidden=[],cc=new THREE.Color(),oc=new THREE.Color();const hide=o=>{o.visible=false;hidden.push(o)};
 const visit=o=>{if(!o.visible)return;if(o.userData.noTop||o.isSprite||o.isPoints||o.isLine){hide(o);return}const m=o.material;if(m){const a=Array.isArray(m)?m[0]:m;if(a&&(a.transparent||a.alphaTest>0||a.isShaderMaterial||a.isMeshBasicMaterial)){if(o.children.length===0){hide(o);return}}}const c=o.children;for(let i=0;i<c.length;i++)visit(c[i])};
 return{setSize(s){rt?.dispose();rt=new THREE.WebGLRenderTarget(s,s,{type:THREE.HalfFloatType,minFilter:THREE.LinearFilter,magFilter:THREE.LinearFilter});bindRT(texTop,R,rt);lx=1e9},
  invalidate(){lx=1e9},
  read(x,z){const u=(x-lx)/(2*half)+.5,v=(lz-z)/(2*half)+.5;const b=new Uint16Array(4);R.readRenderTargetPixels(rt,Math.floor(u*rt.width),Math.floor(v*rt.height),1,1,b);return THREE.DataUtils.fromHalfFloat(b[0])},
  update(camera,now){const p=camera.position;const d=Math.max(Math.abs(p.x-lx),Math.abs(p.z-lz));if(d<14&&now-lt<1.6&&Math.abs(p.y-ly)<40&&!(n!==ctx.entities.all.size&&now-lt>.7))return false;if(now===lt&&d<1)return false;
   const snap=half*2/rt.width;lx=Math.round(p.x/snap)*snap;lz=Math.round(p.z/snap)*snap;ly=p.y;lt=now;n=ctx.entities.all.size;
   for(const e of ctx.entities.all.values())if(DYN[e.kind]&&e.object3D?.visible)hide(e.object3D);visit(ctx.scene);ctx.scene.visible=true;
   cam.position.set(lx,p.y+150,lz);cam.lookAt(lx,p.y-250,lz);cam.updateMatrixWorld();
   const S=ctx.scene,om=S.overrideMaterial,en=S.environment,bg=S.background,fg=S.fog,pt=R.getRenderTarget(),oa=R.getClearAlpha(),se=R.shadowMap.enabled,au=R.shadowMap.autoUpdate;R.getClearColor(oc);
   S.overrideMaterial=mat;S.background=null;R.shadowMap.autoUpdate=false;cc.r=-3000;cc.g=cc.b=0;R.setClearColor(cc,1);R.setRenderTarget(rt);R.clear();R.render(S,cam);R.setRenderTarget(pt);R.setClearColor(oc,oa);
   S.overrideMaterial=om;S.background=bg;R.shadowMap.autoUpdate=au;for(const o of hidden)o.visible=true;hidden.length=0;
   atmo[28]=lx;atmo[29]=lz;atmo[30]=half;atmo[31]=1;return true}}}
