// Which way each named house looks in the Unreal town, for the cameras of the story: node src/content/missions/_unreal_headings.gen.mjs
// The story was measured in an older town (_story_geo.js). Places are looked up again by what they mean ("ref"), but a camera is written as metres in world axes,
// so it has to be turned with the house, or it stands in the neighbour's kitchen. Run after buildings.json has changed, then node tools/export-data.mjs.
import fs from 'fs';import path from 'path';
const here=import.meta.dirname,B=JSON.parse(fs.readFileSync(path.join(here,'../../../unreal/BonnieClyde/Content/Data/buildings.json'))),out={};
for(const b of B){if(!b.loc||out[b.loc]!=null)continue;const d=(b.doors||[]).find(d=>d.main),y=b.yaw*Math.PI/180,l=!d?[1,0]:d.ax==='y'?[Math.sign(d.x)||1,0]:[0,Math.sign(d.y)||1];
 const X=l[0]*Math.cos(y)-l[1]*Math.sin(y),Y=l[0]*Math.sin(y)+l[1]*Math.cos(y);out[b.loc]=Math.round(Math.atan2(Y,-X)*1000)/1000}
fs.writeFileSync(path.join(here,'_unreal_headings.js'),'// Written by _unreal_headings.gen.mjs\nexport const HEADINGS='+JSON.stringify(out)+';\n');console.log(Object.keys(out).length,'houses');
