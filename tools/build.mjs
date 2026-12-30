// node tools/build.mjs [--only=world,render] [--out=dist] [--serve[=8080]] [--minify]
// Auto-discovers src/systems/*/index.js and src/content/**/*.js (default export). --only isolates you from others' half-written code.
import * as esbuild from 'esbuild';import fs from 'fs';import path from 'path';
const root=path.resolve(import.meta.dirname,'..');
export async function build({only,out='dist',minify=false}={}){const S=path.join(root,'src/systems');for(const d of[S,path.join(root,'src/content')])fs.mkdirSync(d,{recursive:true}); // git drops empty folders
 let ids=fs.readdirSync(S).filter(d=>fs.existsSync(path.join(S,d,'index.js')));if(only)ids=ids.filter(i=>only.includes(i));
 const walk=d=>fs.readdirSync(d,{withFileTypes:true}).flatMap(e=>e.isDirectory()?walk(path.join(d,e.name)):e.name.endsWith('.js')&&!e.name.startsWith('_')?[path.join(d,e.name)]:[]);
 const C=path.join(root,'src/content'),files=walk(C);
 const code=ids.map((i,n)=>`import s${n} from ${JSON.stringify(path.join(S,i,'index.js'))};`).join('\n')+files.map((f,n)=>`import c${n} from ${JSON.stringify(f)};`).join('\n')
  +`\nexport const systems=[${ids.map((_,n)=>'s'+n)}];export const content={};const add=(k,v)=>{(content[k]||=[]).push(...(Array.isArray(v)?v:[v]))};`+files.map((f,n)=>`add(${JSON.stringify(path.relative(C,f).split(path.sep)[0].replace(/\.js$/,''))},c${n});`).join('');
 const o=path.resolve(root,out);fs.mkdirSync(o,{recursive:true});fs.cpSync(path.join(root,'public'),o,{recursive:true});
 await esbuild.build({entryPoints:[path.join(root,'src/main.js')],bundle:true,format:'iife',target:'es2022',outfile:path.join(o,'game.js'),minify,sourcemap:minify?false:'inline',logLevel:'warning',loader:{'.glsl':'text'},
  plugins:[{name:'reg',setup(b){b.onResolve({filter:/^virtual:registry$/},()=>({path:'registry',namespace:'reg'}));b.onLoad({filter:/.*/,namespace:'reg'},()=>({contents:code,resolveDir:root}))}}]});
 return{out:o,ids,files:files.length}}
if(process.argv[1]===import.meta.filename){const a=Object.fromEntries(process.argv.slice(2).map(s=>{const[k,v]=s.replace(/^--/,'').split('=');return[k,v??true]}));
 const r=await build({only:a.only?.split(','),out:a.out,minify:!!a.minify});console.log('built',r.out,'systems:',r.ids.join(','),'content files:',r.files);
 if(a.serve){const http=await import('http');const T={'.html':'text/html','.js':'text/javascript','.json':'application/json','.png':'image/png','.jpg':'image/jpeg','.glb':'model/gltf-binary','.mp3':'audio/mpeg'};const port=+a.serve>1?+a.serve:8080;
  http.createServer((q,s)=>{const f=path.join(r.out,decodeURIComponent(q.url.split('?')[0]).replace(/\/$/,'/index.html'));if(!f.startsWith(r.out)||!fs.existsSync(f)){s.writeHead(404);return s.end()}s.writeHead(200,{'content-type':T[path.extname(f)]||'application/octet-stream'});fs.createReadStream(f).pipe(s)}).listen(port,'127.0.0.1',()=>console.log('http://127.0.0.1:'+port))}}
