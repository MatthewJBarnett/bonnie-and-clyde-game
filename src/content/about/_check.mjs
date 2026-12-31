// node src/content/about/_check.mjs    the page "About this game" names every font in the project, and has the words that Epic's license asks for
import fs from 'fs';import path from 'path';import about from './about.js';
const root=path.join(import.meta.dirname,'../../..'),bad=[],need=(ok,m)=>ok||bad.push(m),by=Object.fromEntries(about.map(r=>[r.part,r]));
const flat=s=>s.toLowerCase().replace(/-(regular|bold|italic)$/,'').replace(/[^a-z0-9]/g,''),files=new Set(fs.readdirSync(path.join(root,'assets-src/brands/print_fonts')).filter(f=>/\.(ttf|otf)$/.test(f)).map(f=>flat(f.replace(/\.\w+$/,'')))),names=new Set(by.fonts.names.map(flat));
for(const f of files)need(names.has(f),'font not named: '+f);for(const n of names)need(files.has(n),'named, but not in the project: '+n);
const licenses=new Set([...fs.readFileSync(path.join(root,'assets-src/brands/print_fonts/LICENSES.txt'),'utf8').matchAll(/^## (.+)$/gm)].map(m=>flat(m[1])));for(const f of files)need(licenses.has(f),'no license text: '+f);
const engine=by.engine.text.join(' ');need(/ uses Unreal® Engine\. Unreal® is a trademark or registered trademark of Epic Games, Inc\. in the United States of America and elsewhere\./.test(engine)&&/Unreal® Engine, Copyright 1998 – 20\d\d, Epic Games, Inc\. All rights reserved\./.test(engine),'the notice for Unreal Engine was changed');
need(+/– (20\d\d),/.exec(engine)?.[1]>=new Date().getUTCFullYear(),'the year in the notice for Unreal Engine is old');for(const r of about)need(r.title&&Array.isArray(r.text)&&(r.text.length||r.part==='people'),r.id+': empty');
for(const b of bad)console.log('ERR',b);console.log(bad.length?bad.length+' problems':`OK, ${about.length} parts, ${names.size} fonts`);process.exit(bad.length?1:0);
