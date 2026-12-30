import * as THREE from 'three';
// Loads people.bin (bodies, garments, clips) and the texture array. File layout: 'BCCH', json length, json, blobs.
const BASE='assets/characters/';
export async function loadData(ctx){
 const r=await fetch(BASE+'people.bin');if(!r.ok)throw new Error('characters: people.bin '+r.status);
 let buf=await r.arrayBuffer();const h=new Uint8Array(buf,0,2);
 if(h[0]===0x1f&&h[1]===0x8b)buf=await new Response(new Blob([buf]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer();
 const n=new DataView(buf).getUint32(4,true),man=JSON.parse(new TextDecoder().decode(new Uint8Array(buf,8,n))),o=8+n;
 const u16=(p,c)=>new Uint16Array(buf,o+p,c),i16=(p,c)=>new Int16Array(buf,o+p,c),u8=(p,c)=>new Uint8Array(buf,o+p,c);
 const D={man,names:man.bones.map(b=>b[0]),parent:Int8Array.from(man.bones,b=>b[1]),pieces:{},people:man.people,clips:{},bodyTris:u16(...man.bodyTris),
  mean:{m:i16(man.mean_m,man.nbase*3),f:i16(man.mean_f,man.nbase*3)},delta:id=>i16(man.people[id].d,man.nbase*3),idx:{}};
 D.names.forEach((k,i)=>D.idx[k]=i);
 for(const[k,p]of Object.entries(man.pieces))D.pieces[k]={nv:p.nv,ns:p.ns,refs:u16(p.refs,p.nv*3),svi:u16(p.svi,p.ns),uv:u16(p.uv,p.ns*2),cuv:i16(p.cuv,p.ns*2),att:u8(p.att,p.ns*4),si:u8(p.si,p.nv*4),sw:u8(p.sw,p.nv*4),w:p.body?null:i16(p.w,p.nv*3),off:p.body?null:i16(p.off,p.nv*3),scale:p.scale||null,body:!!p.body,lods:p.lods.map(l=>u16(l[0],l[1]*3))};
 for(const[k,c]of Object.entries(man.clips))D.clips[k]={name:k,n:c.n,loop:c.loop,speed:c.speed||0,bones:Uint8Array.from(c.bones),q:i16(c.q,c.bones.length*c.n*4),r:i16(c.r,c.n*3),c:u8(c.c,c.n),dur:(c.n-1)/30};
 return D}
const LAYERS=['misc','wrinkle','drape','suit','work','overalls','jacket05','blouse','shoes','fedora','hairA','hairB','hairC','hairD'];
export async function loadMaps(ctx,man){
 const size=ctx.quality==='low'||ctx.quality==='medium'?512:1024,names=[...LAYERS];for(let i=0;i<man.nskin;i++)names.push('skin'+i);
 const data=new Uint8Array(size*size*4*names.length).fill(128);
 const cv=typeof OffscreenCanvas!=='undefined'?new OffscreenCanvas(size,size):Object.assign(document.createElement('canvas'),{width:size,height:size});const g=cv.getContext('2d',{willReadFrequently:true});g.imageSmoothingQuality='high';
 const imgs=await Promise.all(names.map(async n=>{try{const r=await fetch(BASE+n+'.webp');if(!r.ok)throw new Error(r.status);return await createImageBitmap(await r.blob(),{premultiplyAlpha:'none',colorSpaceConversion:'none'})}catch(e){ctx.reportError('characters:texture '+n,e);return null}}));
 imgs.forEach((im,i)=>{if(!im)return;g.clearRect(0,0,size,size);g.drawImage(im,0,0,size,size);im.close?.();data.set(g.getImageData(0,0,size,size).data,i*size*size*4)});
 const t=new THREE.DataArrayTexture(data,size,size,names.length);t.format=THREE.RGBAFormat;t.type=THREE.UnsignedByteType;t.colorSpace=THREE.NoColorSpace;t.wrapS=t.wrapT=THREE.RepeatWrapping;t.minFilter=THREE.LinearMipmapLinearFilter;t.magFilter=THREE.LinearFilter;t.generateMipmaps=true;t.anisotropy=ctx.quality==='low'?1:4;t.needsUpdate=true;
 return{tex:t,skin0:LAYERS.length}}
