// The road map: one relief painting cached offscreen, roads and labels drawn as vectors at any size.
import {TOWNS,REGIONS,LOCATIONS} from '../../data/locations.js';
import {N,CELL,HALF,W1,L1} from './params.js';
import {clamp} from './gen-terrain.js';
const SPAN=6000;
export function createMap(W,graph){let base=null;const RES=1024;
 const paint=()=>{if(base)return base;const c=typeof OffscreenCanvas!=='undefined'?new OffscreenCanvas(RES,RES):Object.assign(document.createElement('canvas'),{width:RES,height:RES}),g=c.getContext('2d'),im=g.createImageData(RES,RES),d=im.data,{H,level}=W,T=W.cover;
  for(let j=0;j<RES;j++)for(let i=0;i<RES;i++){const x=(i+.5)/RES*SPAN-3000,z=(j+.5)/RES*SPAN-3000,a=(x+HALF)/CELL|0,b=(z+HALF)/CELL|0,k=b*W1+a,h=H[k],o=(j*RES+i)*4,t=(b*N+a)*4;const sh=clamp((H[k]-H[k+2]+H[k]-H[k+2*W1])*.075,-.5,.5);
    const l=level[Math.round((z+HALF)/7.5)*L1+Math.round((x+HALF)/7.5)];const wet=l>h;const p=.5;// blend real cover toward map paper
    let r=T.tint[t]*(1-p)+226*p,q=T.tint[t+1]*(1-p)+208*p,u=T.tint[t+2]*(1-p)+166*p;const f=T.splat[t+3]/255*.25+T.splat[t+2]/255*.1;r*=1-f;q*=1-f*.8;u*=1-f;const m=1+sh;
    if(wet){r=112;q=146;u=150}else{r*=m;q*=m;u*=m;const lv=h/12;if(Math.abs(lv-Math.round(lv))<.03){r*=.93;q*=.92;u*=.9}}const gr=1+((i*73^j*151)%17-8)*.0025;d[o]=r*gr;d[o+1]=q*gr;d[o+2]=u*gr;d[o+3]=255}
  g.putImageData(im,0,0);return base=c};
 const path=(g,P,s)=>{g.beginPath();for(let i=0;i<P.length;i++){const x=(P[i].x+3000)*s,y=(P[i].z+3000)*s;i?g.lineTo(x,y):g.moveTo(x,y)}};
 // opts: {labels:true, streets, lots, locations(false), regions:true, x0,z0,span to draw only a window}
 function drawMap(g,size,o={}){const span=o.span||SPAN,x0=o.x0??-3000,z0=o.z0??-3000,s=size/span,b=paint(),k=RES/SPAN;g.save();g.beginPath();g.rect(0,0,size,size);g.clip();g.fillStyle='#cdbb91';g.fillRect(0,0,size,size);g.imageSmoothingEnabled=true;g.save();g.translate((-3000-x0)*s,(-3000-z0)*s);g.drawImage(b,0,0,SPAN*s,SPAN*s);g.lineJoin=g.lineCap='round';
  const px=v=>Math.max(v*s,0),lw=(m,min)=>Math.max(m*s,min),u=size/1000;
  // state borders
  if(o.regions!==false){g.strokeStyle='rgba(110,40,30,.55)';g.lineWidth=lw(10,1.4*u);g.setLineDash([lw(60,9*u),lw(24,4*u),lw(8,2*u),lw(24,4*u)]);for(const[x1,z1,x2,z2]of[[-3000,100,1450,100],[1450,-800,1450,3000],[1450,700,3000,700],[-3000,-900,1450,-900],[450,-2300,450,-900],[-3000,-2300,3000,-2300],[1450,-800,3000,-800]]){g.beginPath();g.moveTo((x1+3000)*s,(z1+3000)*s);g.lineTo((x2+3000)*s,(z2+3000)*s);g.stroke()}g.setLineDash([])}
  if(o.lots??s>.28){for(const id in W.townLots)for(const l of W.townLots[id]){g.save();g.translate((l.x+3000)*s,(l.z+3000)*s);g.rotate(-l.heading);g.fillStyle=l.locationId?'rgba(120,50,38,.75)':l.zone==='commercial'?'rgba(105,84,62,.6)':'rgba(120,100,76,.42)';g.fillRect(-l.w*.42*s,-l.d*.38*s,l.w*.84*s,l.d*.76*s);g.restore()}}
  const E=graph.edges,kind=(k,w,mn,c,cw,cc)=>{for(let p=0;p<2;p++){g.strokeStyle=p?c:cc;const L=lw(w,mn*u);g.lineWidth=p?L:L+cw*u;for(const e of E)if(e.kind===k&&!e.blocked&&!(k==='street'&&o.streets===false)){path(g,e.points,s);g.stroke()}}};
  g.setLineDash([lw(24,5*u),lw(14,3*u)]);g.strokeStyle='#7d6446';g.lineWidth=lw(6,1.3*u);for(const e of E)if(e.kind==='dirt'&&!e.town){path(g,e.points,s);g.stroke()}g.setLineDash([]);g.strokeStyle='#a08a66';g.lineWidth=lw(8,1*u);for(const e of E)if(e.kind==='dirt'&&e.town){path(g,e.points,s);g.stroke()}
  kind('street',11,1.3,'#f1e7cb',.9,'#8d7a5b');kind('road',9,2,'#f0dfae',1.2,'#6e5437');kind('highway',12,3,'#b5402c',1.4,'#4a2a1c');
  for(const r of W.rails){g.strokeStyle='#2b2622';g.lineWidth=lw(4,1.3*u);path(g,r.points,s);g.stroke();g.lineWidth=lw(14,4.4*u);g.setLineDash([lw(3,1*u),lw(40,8*u)]);g.lineCap='butt';g.stroke();g.lineCap='round';g.setLineDash([])}
  {const B=W.bridgeOut,x=(B.x+3000)*s,y=(B.z+3000)*s,q=lw(22,4*u);g.strokeStyle='#8c1a12';g.lineWidth=lw(8,1.8*u);g.beginPath();g.moveTo(x-q,y-q);g.lineTo(x+q,y+q);g.moveTo(x+q,y-q);g.lineTo(x-q,y+q);g.stroke()}
  g.restore();
  if(o.labels!==false){const X=x=>(x-x0)*s,Y=z=>(z-z0)*s,t=(str,x,z,f,col,sp=0,rot=0)=>{g.save();g.translate(X(x),Y(z));g.rotate(rot);g.font=f;if('letterSpacing'in g)g.letterSpacing=sp+'px';g.textAlign='center';g.textBaseline='middle';g.lineWidth=3.4*u;g.strokeStyle='rgba(236,223,188,.82)';g.lineJoin='round';g.strokeText(str,0,0);g.fillStyle=col;g.fillText(str,0,0);g.restore()};
   if(o.regions!==false)for(const[n,x,z]of[['TEXAS',-1500,2150],['LOUISIANA',2250,2560],['ARKANSAS',2520,330],['OKLAHOMA',-1000,-250],['MISSOURI',2100,-2050],['KANSAS',-2300,-1980],['IOWA',1500,-2560]]){g.globalAlpha=.55;t(n,x,z,`bold ${30*u}px Georgia,serif`,'#6d3a2a',9*u);g.globalAlpha=1}
   for(const r of W.rivers)if(!r.small&&r.pts.length>7){const p=r.P[r.P.length*.36|0],q=r.P[(r.P.length*.36|0)+10];let a=Math.atan2(q[1]-p[1],q[0]-p[0]);if(Math.abs(a)>1.57)a+=Math.PI;t(r.name,p[0],p[1]-45,`italic ${13*u}px Georgia,serif`,'#2f5560',1*u,a)}
   for(const l of W.lakes)if(l.rx>60)t(l.name,l.x,l.z+l.rz+50,`italic ${11*u}px Georgia,serif`,'#2f5560');
   for(const T of TOWNS){const big=T.size==='city'?24:T.size==='town'?17:14;t(T.name,T.x,T.z-T.radius-40,`bold ${big*u}px Georgia,serif`,'#241a12')}
   if(o.locations)for(const l of LOCATIONS){g.fillStyle='#7a2418';g.beginPath();g.arc(X(l.x),Y(l.z),2.6*u,0,7);g.fill();if(o.locations==='names')t(l.name,l.x,l.z+30,`${9*u}px Georgia,serif`,'#3a2418')}}
  g.restore()}
 let img=null;return{drawMap,mapImage(size=1536,o){if(!img||img.width!==size){img=document.createElement('canvas');img.width=img.height=size;drawMap(img.getContext('2d'),size,o)}return img},worldToMap:(x,z,size)=>({x:(x+3000)/SPAN*size,y:(z+3000)/SPAN*size}),mapToWorld:(u,v,size)=>({x:u/size*SPAN-3000,z:v/size*SPAN-3000})}}
