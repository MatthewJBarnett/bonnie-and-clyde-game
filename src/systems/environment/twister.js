// Funnel: the tornado on the horizon, and small dust devils on hot plains. One lathe, shaped in the vertex shader.
import * as THREE from 'three';
export function createTwister(ctx,devil){const N=36,M=devil?26:52,g=new THREE.CylinderGeometry(1,1,1,N,M,true);g.translate(0,.5,0);
 const L=THREE.UniformsLib.fog,U={...THREE.UniformsUtils.clone(L),uNoise:L.uNoise||{value:null},uSkyTop:L.uSkyTop||{value:null},uAtmo:L.uAtmo||{value:new Float32Array(48)},uT:{value:0},uK:{value:0},uAmb:{value:new THREE.Color()},uSun:{value:new THREE.Color()},uSize:{value:new THREE.Vector4(780,26,190,1)},uDevil:{value:devil?1:0},uLean:{value:new THREE.Vector2()}};
 const mat=new THREE.ShaderMaterial({uniforms:U,transparent:true,depthWrite:false,side:THREE.DoubleSide,fog:true,vertexShader:/*glsl*/`varying vec2 vQ;varying float vF;uniform float uT,uK,uDevil;uniform vec4 uSize;uniform vec2 uLean;
#include <fog_pars_vertex>
void main(){float v=position.y;float a=atan(position.x,position.z);vQ=vec2(a/6.2831853+.5,v);
 float r=mix(uSize.y,uSize.z,pow(v,2.3))*mix(.25,1.,uK);r*=1.+.10*sin(v*11.-uT*2.2+a)+.05*sin(a*3.+uT*5.+v*23.);r+=uDevil*uSize.y*.9*exp(-v*9.);
 vec3 p=vec3(sin(a)*r,v*uSize.x,cos(a)*r);vec2 sway=vec2(sin(v*3.4+uT*.21),cos(v*2.7+uT*.17))*uSize.x*.07*v*(1.-v*.3)*(2.-uK);p.xz+=uLean*v*v*uSize.x+sway;
 vec4 w=modelMatrix*vec4(p,1.);vec4 mvPosition=viewMatrix*w;vec3 n=normalize(mat3(viewMatrix)*vec3(sin(a),0.,cos(a)));vF=abs(dot(n,normalize(mvPosition.xyz)));gl_Position=projectionMatrix*mvPosition;
 #include <fog_vertex>
}`,fragmentShader:/*glsl*/`varying vec2 vQ;varying float vF;uniform float uT,uK,uDevil;uniform vec3 uAmb,uSun;
#include <common>
#include <fog_pars_fragment>
void main(){float sp=mix(.55,1.4,uDevil);float n=texture2D(uNoise,vec2(vQ.x*2.+uT*sp-vQ.y*1.5,vQ.y*1.4+uT*.05)).r,m=texture2D(uNoise,vec2(vQ.x*4.+uT*sp*1.6-vQ.y*3.,vQ.y*3.)).g;
 float body=smoothstep(.05,.55,vF);float a=body*(.55+.7*n)*uK;a*=1.-smoothstep(.80,1.,vQ.y);vec3 c;
 if(uDevil>.5){a*=.42*smoothstep(.0,.04,vQ.y)*(1.-smoothstep(.35,1.,vQ.y))*(.4+m);c=(uAmb*1.1+uSun*.16)*vec3(.62,.45,.29);}
 else{a=clamp(a*1.7,0.,.97);c=uAmb*mix(vec3(.46,.38,.30),vec3(.30,.32,.35),smoothstep(.0,.35,vQ.y))*(.42+.85*n*m+.35*vF*0.)*(1.15-.35*vF);}
 if(a<.004)discard;gl_FragColor=vec4(hzApply(c,vHazeRel*mix(.55,1.,uDevil),cameraPosition),a);
 #include <tonemapping_fragment>
 #include <colorspace_fragment>
}`});
 const mesh=new THREE.Mesh(g,mat);const grp=new THREE.Group();grp.add(mesh);
 // debris cloud at the foot
 const n=devil?0:44;let deb=null;if(n){const q=new THREE.InstancedBufferGeometry();q.setAttribute('position',new THREE.BufferAttribute(new Float32Array([-1,-1,0,1,-1,0,1,1,0,-1,1,0]),3));q.setIndex([0,1,2,0,2,3]);const s=new Float32Array(n*4),r=ctx.makeRng('twister');for(let i=0;i<s.length;i++)s[i]=r();q.setAttribute('aS',new THREE.InstancedBufferAttribute(s,4));q.instanceCount=n;
  deb=new THREE.Mesh(q,new THREE.ShaderMaterial({uniforms:U,transparent:true,depthWrite:false,fog:true,vertexShader:/*glsl*/`attribute vec4 aS;varying vec2 vQ;varying float vS;uniform float uT,uK;
#include <fog_pars_vertex>
void main(){vQ=position.xy;vS=aS.w;float a=aS.x*6.283+uT*(1.1-.5*aS.y);float r=20.+110.*aS.y*aS.y;vec3 p=vec3(sin(a)*r,8.+aS.z*(95.-r*.45),cos(a)*r);vec4 mvPosition=viewMatrix*modelMatrix*vec4(p,1.);mvPosition.xy+=position.xy*(26.+30.*aS.w)*uK;gl_Position=projectionMatrix*mvPosition;
 #include <fog_vertex>
}`,fragmentShader:/*glsl*/`varying vec2 vQ;varying float vS;uniform float uK,uT;uniform vec3 uAmb;
#include <common>
#include <fog_pars_fragment>
void main(){float r=length(vQ);float n=texture2D(uNoise,vQ*.17+vS*7.+uT*.03).r;float a=smoothstep(1.,.2,r)*smoothstep(.2,.7,n)*.55*uK;if(a<.004)discard;gl_FragColor=vec4(hzApply(uAmb*vec3(.44,.35,.26)*(.5+.5*n),vHazeRel*.55,cameraPosition),a);
 #include <tonemapping_fragment>
 #include <colorspace_fragment>
}`}));grp.add(deb)}
 for(const o of grp.children){o.frustumCulled=false;o.raycast=()=>{};o.userData.noTop=true;o.renderOrder=9}grp.userData.noTop=true;grp.visible=false;grp.name=devil?'dust_devil':'tornado';ctx.scene.add(grp);
 return{obj:grp,U,set(x,y,z,k,elapsed,light){grp.visible=k>.01;if(!grp.visible)return;grp.position.set(x,y,z);U.uK.value=k;U.uT.value=elapsed%3000;U.uAmb.value.copy(light.amb);U.uSun.value.copy(light.sun)}}}
