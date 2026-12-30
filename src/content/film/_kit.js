// Film: who develops it, what they are like, what they say, and what the papers print. Exported to Content/Data/film.json; read by BCMinigames (BCFilmComponent). Rules: docs/unreal/film-and-hearing.md.
//  developer {place|use, hours, print, price, keeper?, trust?, mail?, note}  hours: game hours until it can be fetched; 0 = the one-day finishing of a drugstore (in by ten, out by five).
//            price: dollars for the roll with one print of each. print: dollars for one more print. trust: opinion the keeper must have of whoever asks (then it costs nothing and nobody else sees it). mail: goes away by post, so somebody opens it on the way.
//  nature    {trait, call, talk, keep}   added to the chance (0..1) that somebody with this trait telephones, talks, or keeps a print, once they have seen whom the pictures show
//  line      {event, texts}    what the person behind the counter says
//  news      {event, headline, body}   {Who} {who} {place} {day} {car} are filled in. event: evidence (the police found it), sold (somebody sold a copy), sent (the crew sent it), bystander
export const rows=(kind,keys,text)=>text.trim().split('\n').map(l=>l.split('|').map(x=>x.trim())).map((c,i)=>{if(c.length!==keys.length)throw Error(`${kind} row ${i+1}: ${c.length} columns, not ${keys.length}`);
 const o={id:`${kind}_${c[0].replace(/\W+/g,'_').toLowerCase()}`,kind};keys.forEach((k,j)=>{const v=c[j];if(v==='-')return;o[k]=/^(hours|print|price|trust|mail|call|talk|keep)$/.test(k)?Number(v):v});return o});
export const lines=o=>Object.entries(o).map(([event,t])=>({id:'line_'+event,kind:'line',event,texts:t.trim().split('\n').map(x=>x.trim())}));
export const news=text=>text.trim().split(/\n\s*\n/).map((b,i)=>{const[event,headline,...body]=b.split('\n').map(x=>x.trim());return{id:'news_'+event+'_'+i,kind:'news',event,headline,body:body.join(' ')}});
