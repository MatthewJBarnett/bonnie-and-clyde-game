// Patches three's shader chunks once, before any material compiles, so every built-in material (ours or another system's)
// receives haze, cloud shadows, sky occlusion, wetness and snow.
import * as THREE from 'three';
import {HAZE_PARS,TONEMAP} from './glsl.js';
/* uAtmo slots
 0 light dir xyz, enabled        1 haze rgb, density/m         2 sun-side glow rgb, forward lobe
 3 falloff 1/m, base y, max opacity, time     4 wetness rain snow night     5 wind x z, cloud shadow, cloud cover
 6 cloud offset xz, noise scale, cloud alt    7 roof map centre xz, half size, valid   8 -, -, indoor ambient, lightning
 9 zenith haze rgb, dust         10 mist density, mist falloff, -, -        11 uniform extinction, -, -, - */
export const atmo=new Float32Array(48);
const ext=()=>{const t=new THREE.ExternalTexture(null);t.clone=()=>t;return t}; // clone() returns itself so per-material uniform cloning keeps sharing it
export const texNoise=ext(),texTop=ext();
export const shared={uAtmo:{value:atmo},uNoise:{value:texNoise},uSkyTop:{value:texTop}};
export function bindRT(e,renderer,rt){renderer.initRenderTarget(rt);e.sourceTexture=renderer.properties.get(rt.texture).__webglTexture}
let done=false;
export function patchChunks(){if(done)return;done=true;const C=THREE.ShaderChunk;
 for(const k of['basic','lambert','phong','standard','physical','toon','matcap','points','dashed','sprite','shadow'])if(THREE.ShaderLib[k])Object.assign(THREE.ShaderLib[k].uniforms,{uAtmo:{value:atmo},uNoise:{value:texNoise},uSkyTop:{value:texTop}});
 Object.assign(THREE.UniformsLib.fog,shared);
 C.fog_pars_vertex='#ifdef USE_FOG\n varying float vFogDepth;\n varying vec3 vHazeRel;\n#endif\n';
 C.fog_vertex='#ifdef USE_FOG\n vFogDepth=-mvPosition.z;\n vHazeRel=mvPosition.xyz*mat3(viewMatrix);\n#endif\n';
 C.fog_pars_fragment='#ifdef USE_FOG\n uniform vec3 fogColor;\n varying float vFogDepth;\n varying vec3 vHazeRel;\n#ifdef FOG_EXP2\n uniform float fogDensity;\n#else\n uniform float fogNear;\n uniform float fogFar;\n#endif\n'+HAZE_PARS+'#endif\n';
 // haze is applied in linear light before tone mapping
 C.opaque_fragment+=`
#ifdef USE_FOG
#define HAZE_DONE
#ifdef HAZE_ADDITIVE
 gl_FragColor.rgb*=exp(-hzDepth(cameraPosition.y,vHazeRel,length(vHazeRel)));
#else
 gl_FragColor.rgb=hzApply(gl_FragColor.rgb,vHazeRel,cameraPosition);
#endif
#ifdef OPAQUE
 gl_FragColor.a=1.-hzMirror; // read by the reflection pass
#endif
#endif
`;
 C.fog_fragment='#if defined(USE_FOG)&&!defined(HAZE_DONE)\n gl_FragColor.rgb=hzApply(gl_FragColor.rgb,vHazeRel,cameraPosition);\n#endif\n';
 // cascades
 C.shadowmap_pars_fragment=C.shadowmap_pars_fragment.replace('#define SUN_LIGHT_CASCADES 2','#define SUN_LIGHT_CASCADES 3').replace('smoothstep( cascade.z, cascade.y, viewDepth )','smoothstep( cascade.z, cascade.y, viewDepth )');
 // skip lights that contribute nothing, and add cloud shadows to the sun
 const re='RE_Direct( directLight, geometryPosition, geometryNormal, geometryViewDir, geometryClearcoatNormal, material, reflectedLight );';
 let L=C.lights_fragment_begin.split(re).join('if(directLight.visible){'+re+'}');
 const sun='getSunLightInfo( sunLight, directLight );';if(!L.includes(sun))console.warn('render: sun chunk changed');
 L=L.replace(sun,sun+'\n#ifdef USE_FOG\n directLight.color*=hzCloudShadow(vHazeRel+cameraPosition);\n#endif\n');
 C.lights_fragment_begin='#ifdef USE_FOG\n float hzOpen=hzSkyVis(vHazeRel+cameraPosition,normalize((vec4(normal,0.)*viewMatrix).xyz),hzIGN(gl_FragCoord.xy)*6.2832);\n#else\n float hzOpen=1.;\n#endif\n'+L
  .replace('vec3 radiance = getIndirectLightRadiance','irradiance=hzIndoor(irradiance,hzOpen);\n vec3 radiance = getIndirectLightRadiance');
 C.lights_pars_begin+='\nvec3 hzIndoor(vec3 e,float o){return o*mix(dot(e,vec3(.3,.45,.25))*vec3(1.25,.98,.7),e,o);}\n';
 C.lights_fragment_maps=C.lights_fragment_maps.replace('irradiance += getIBLIrradiance( geometryNormal );','irradiance += hzIndoor(getIBLIrradiance(geometryNormal),hzOpen);').replace('radiance += iblRadiance;','radiance += iblRadiance*hzOpen*hzOpen;');
 C.emissivemap_fragment+=/*glsl*/`
#if defined(STANDARD)&&defined(USE_FOG)&&!defined(NO_WEATHER)
 if(uAtmo[4].x+uAtmo[4].z>.004){
  vec3 wp=vHazeRel+cameraPosition;vec3 wn=normalize((vec4(nonPerturbedNormal,0.)*viewMatrix).xyz);
  float open=1.-hzCover1(wp+wn*.2);float near=1.-smoothstep(90.,260.,vFogDepth);
  float w=uAtmo[4].x*open*mix(.45,1.,smoothstep(-.1,.6,wn.y));
  float porous=smoothstep(.25,.8,roughnessFactor)*(1.-metalnessFactor);
  diffuseColor.rgb*=mix(vec3(1.),vec3(.52,.53,.56),w*porous);roughnessFactor=mix(roughnessFactor,roughnessFactor*.42+.05,w);
  float flatUp=smoothstep(.93,.995,wn.y)*open*hzPuddle;
  if(flatUp>.01&&uAtmo[4].x>.15){
   float pn=texture2D(uNoise,wp.xz*.043).r*.7+texture2D(uNoise,wp.xz*.171+.4).g*.3;
   float pd=smoothstep(0.,.07,pn-mix(.78,.47,uAtmo[4].x))*flatUp;
   vec3 flatN=nonPerturbedNormal;
   if(uAtmo[4].y>.02&&near>0.){vec2 g=vec2(0);for(int i=0;i<2;i++){vec2 q=wp.xz*(i==0?3.1:4.7)+float(i)*7.3;vec2 c=floor(q),f=q-c-.5;vec2 r=fract(sin(vec2(dot(c,vec2(127.1,311.7)),dot(c,vec2(269.5,183.3))))*43758.5);
     float t=fract(uAtmo[3].w*1.7+r.x);vec2 e=f-(r-.5)*.5;float l=length(e);float ring=sin((l-t*.45)*42.)*smoothstep(.07,0.,abs(l-t*.45))*(1.-t);g+=e/max(l,.01)*ring;}
     flatN=normalize(flatN+(viewMatrix*vec4(g.x,0.,g.y,0.)).xyz*.22*uAtmo[4].y*near);}
   normal=normalize(mix(normal,flatN,pd));roughnessFactor=mix(roughnessFactor,.05,pd);diffuseColor.rgb*=mix(1.,.62,pd);metalnessFactor*=1.-pd;hzMirror=max(pd,w*.35*flatUp);
  }
  if(uAtmo[4].z>.004){float sn=texture2D(uNoise,wp.xz*.11).g*.5+texture2D(uNoise,wp.xz*.9).b*.3;float s=smoothstep(.0,.35,wn.y+sn*.5-1.25+uAtmo[4].z*1.1)*open;
   diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.82,.86,.92),s);roughnessFactor=mix(roughnessFactor,.75,s);metalnessFactor*=1.-s;normal=normalize(mix(normal,nonPerturbedNormal,s*.7));hzMirror*=1.-s;}
 }
#endif
`;
 C.tonemapping_pars_fragment=C.tonemapping_pars_fragment.replace('vec3 CustomToneMapping( vec3 color ) { return color; }',TONEMAP+'vec3 CustomToneMapping(vec3 color){return bcTone(color*toneMappingExposure);}');
}
