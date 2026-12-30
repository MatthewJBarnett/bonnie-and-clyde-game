// The co-op screen (press O): host or join, choose a character, see who is in. Plus the small status line during play.
const CSS=`
.mp-panel{position:absolute;inset:0;margin:auto;width:min(980px,calc(100vw - 24px));height:fit-content;max-height:calc(100vh - 24px);overflow:auto;box-sizing:border-box;padding:22px 28px 0;background:#14100bf5;border:1px solid #6d5528;color:#e9dcc0;font:16px/1.45 Georgia,serif;z-index:60}
.mp-panel.small{width:min(440px,calc(100vw - 24px))}
.mp-panel[hidden],.mp-chip[hidden],.mp-help[hidden],.mp-panel [hidden]{display:none}
.mp-panel h2{margin:0 0 6px;font-weight:400;font-size:26px}.mp-panel p{margin:0 0 14px;color:#c3b28d}
.mp-panel button{font:inherit;color:#14100b;background:#c9983f;border:0;padding:10px 16px;min-height:44px;cursor:pointer}.mp-panel button.quiet{background:none;color:#e9dcc0;border:1px solid #6d5528}
.mp-panel button:disabled{cursor:default;opacity:.5}.mp-panel :is(button,input):focus-visible{outline:2px solid #f3d48b;outline-offset:2px}
.mp-row{display:flex;gap:10px;margin:0 0 14px}.mp-row>input{flex:1;min-width:0}.mp-foot{position:sticky;bottom:0;margin:0 -28px!important;padding:12px 28px 20px;background:#14100b}.mp-panel label{display:block;margin:0 0 4px;color:#c3b28d}
.mp-panel input{font:inherit;color:#e9dcc0;background:#0b0907;border:1px solid #6d5528;padding:9px 12px;box-sizing:border-box;width:100%}
.mp-code{letter-spacing:.2em;text-transform:uppercase}.mp-invite{display:flex;flex-wrap:wrap;gap:10px 18px;align-items:center;margin:0 0 14px}.mp-invite strong{font-weight:400;font-size:30px;letter-spacing:.18em;color:#f3d48b}.mp-invite input{flex:1 1 200px;width:auto}
.mp-panel .mp-error{color:#f0a184}
.mp-grid{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:8px;margin:0 0 14px}@media(max-width:820px){.mp-grid{grid-template-columns:repeat(2,minmax(0,1fr))}}
.mp-panel .mp-card{display:block;text-align:left;background:#1f1810;color:#e9dcc0;border:1px solid #4a3a1e;padding:10px 12px;line-height:1.25}.mp-panel .mp-card:hover:not(:disabled){border-color:#c9983f}
.mp-panel .mp-card[aria-pressed=true]{border-color:#f3d48b;background:#33260f}.mp-card b{display:block;font-weight:400;font-size:18px}.mp-card span{display:block;font-size:14px;color:#c3b28d;margin-top:4px}
.mp-about{border-top:1px solid #4a3a1e;padding-top:12px;min-height:88px}.mp-about p{margin:0 0 4px}.mp-about p.lead{color:#e9dcc0}
.mp-people{list-style:none;margin:0 0 14px;padding:0;display:flex;flex-wrap:wrap;gap:4px 18px;color:#c3b28d}
.mp-chip{position:absolute;right:16px;top:14px;padding:5px 11px;background:#14100bcc;color:#e9dcc0;font:14px Georgia,serif;z-index:40}
.mp-labels div{position:absolute;left:0;top:0;padding:1px 7px;background:#14100b99;color:#f3e7cb;font:14px Georgia,serif;white-space:nowrap}
.mp-help{position:absolute;left:50%;bottom:18%;transform:translateX(-50%);padding:9px 16px 12px;background:#14100bdd;color:#e9dcc0;font:17px Georgia,serif}.mp-help i{position:absolute;left:0;bottom:0;height:3px;background:#c9983f}`;
export function createPanel(ctx,api){
 const el=(tag,cls,text)=>{const e=document.createElement(tag);if(cls)e.className=cls;if(text)e.textContent=text;return e};
 const style=el('style');style.textContent=CSS;document.head.append(style);
 const chip=el('div','mp-chip'),box=el('section','mp-panel interactive');chip.hidden=box.hidden=true;box.setAttribute('role','dialog');box.setAttribute('aria-label','Play together');
 const title=el('h2'),info=el('p'),error=el('p','mp-error');error.setAttribute('role','alert');error.hidden=true;
 const lobby=el('div'),who=el('input'),whoLabel=el('label','','Your name'),hostRow=el('div','mp-row'),hostBtn=el('button','','Host a game'),joinRow=el('form','mp-row'),input=el('input','mp-code'),joinBtn=el('button','','Join');
 who.id='mp-name';whoLabel.htmlFor='mp-name';who.maxLength=16;who.autocomplete='off';try{who.value=localStorage.getItem('mp.name')||''}catch{}who.onchange=()=>{try{localStorage.setItem('mp.name',who.value)}catch{}};const whoRow=el('div');whoRow.style.margin='0 0 14px';whoRow.append(whoLabel,who);
 input.maxLength=5;input.placeholder='CODE';input.autocomplete='off';input.spellcheck=false;input.setAttribute('aria-label','Game code');hostRow.append(hostBtn);joinRow.append(input,joinBtn);lobby.append(whoRow,hostRow,joinRow);
 const room=el('div'),invite=el('div','mp-invite'),big=el('strong'),url=el('input'),copy=el('button','quiet','Copy link'),note=el('p'),people=el('ul','mp-people'),grid=el('div','mp-grid'),about=el('div','mp-about');url.readOnly=true;url.setAttribute('aria-label','Invite link');invite.append(big,url,copy);
 let picked=null;const cards=api.roster.map(c=>{const b=el('button','mp-card'),state=el('span');b.append(el('b','',c.name),state);b.onclick=()=>{picked=c.id;panel.refresh()};b.onfocus=()=>describe(c);grid.append(b);return{c,b,state}});
 const describe=c=>{about.replaceChildren(el('p','lead',c.style),el('p','',`${c.special.name}: ${c.special.text}.`),el('p','',Object.entries(c.skills).map(([k,v])=>`${k[0].toUpperCase()+k.slice(1)} ${v}`).join('  ·  ')))};
 room.append(invite,note,people,grid,about);
 const foot=el('div','mp-row mp-foot'),playBtn=el('button','','Play'),closeBtn=el('button','quiet','Close'),leaveBtn=el('button','quiet','Leave game');foot.append(playBtn,closeBtn,leaveBtn);box.append(title,info,error,lobby,room,foot);ctx.ui.append(chip,box);
 let context='game';
 const short=id=>api.roster.find(c=>c.id===id)?.name||'';
 const open=()=>{if(!box.hidden||ctx.input.context!=='game')return;context=ctx.input.context;ctx.input.context='ui';ctx.input.unlock();box.hidden=false;picked=api.character;panel.refresh();ctx.bus.emit('ui:open',{id:'multiplayer'});(api.status==='off'?hostBtn:cards.find(k=>!k.b.disabled)?.b||closeBtn).focus()};
 const close=()=>{if(box.hidden)return;box.hidden=true;ctx.input.context=context;document.activeElement?.blur?.();ctx.canvas.focus();ctx.bus.emit('ui:close',{id:'multiplayer'})};
 const panel={open,close,name:()=>who.value,
  refreshChip(){const s=api.status,n=api.party().length;chip.hidden=s!=='playing'&&s!=='reconnecting';
   chip.textContent=s==='reconnecting'?'Reconnecting…':n<2?`Code ${api.code} · waiting for others`:`${n} of ${api.maxPlayers} players`+(api.latency!=null&&api.role==='guest'?` · ${api.latency} ms`:'')},
  refresh(problem){const s=api.status,lob=s==='off'||s==='connecting',party=api.party();error.textContent=problem||'';error.hidden=!problem;
   box.classList.toggle('small',lob);lobby.hidden=!lob;room.hidden=lob;leaveBtn.hidden=playBtn.hidden=lob;hostBtn.disabled=joinBtn.disabled=s==='connecting';closeBtn.hidden=s==='choosing';
   title.textContent=lob?'Play together':'Choose your outlaw';
   info.textContent=s==='off'?'Up to six of you in one world. Host a game, or enter the code a friend gives you.':s==='connecting'?'Connecting…':s==='reconnecting'?'The connection dropped. Trying to get it back.':'One world, one gang, one of each. Invite the others with this code or link.';
   if(!lob){big.textContent=api.code;url.value=api.inviteLink;const local=/^(localhost|127\.|\[::1\])/.test(location.hostname);note.hidden=!local;note.textContent='This link works on this computer only. To invite others, start the server with \u2011\u2011host=0.0.0.0 and open the game at this computer\u2019s network address.';
    people.replaceChildren(...party.map(p=>el('li','',[p.name+(p.local?' (you)':'')+(p.host?', host':''),!p.connected?'reconnecting':!p.character?'choosing':short(p.character)===p.name?'':short(p.character)].filter(Boolean).join(': '))));
    const taken=new Map(party.filter(p=>p.character&&!p.local).map(p=>[p.character,p.name]));if(taken.has(picked))picked=null;
    for(const {c,b,state} of cards){b.disabled=taken.has(c.id);b.setAttribute('aria-pressed',picked===c.id);state.textContent=taken.has(c.id)?taken.get(c.id)===c.name?'Taken':`Taken by ${taken.get(c.id)}`:c.role}
    const c=api.roster.find(c=>c.id===picked);if(c)describe(c);else about.replaceChildren(el('p','','Pick someone to see how they play.'));
    playBtn.disabled=!picked||s==='reconnecting'||picked===api.character;playBtn.textContent=picked?`Play as ${short(picked)}`:'Play'}
   panel.refreshChip()}};
 hostBtn.onclick=()=>api.host().catch(()=>{});
 joinRow.onsubmit=e=>{e.preventDefault();if(input.value.trim())api.join(input.value).catch(()=>{});else input.focus()};
 playBtn.onclick=()=>{api.pick(picked);if(api.connected)close()};
 copy.onclick=async()=>{try{await navigator.clipboard.writeText(url.value)}catch{url.select();document.execCommand('copy')}copy.textContent='Copied';setTimeout(()=>copy.textContent='Copy link',1500)};
 leaveBtn.onclick=()=>{api.leave()};closeBtn.onclick=close;
 addEventListener('keydown',e=>{if(e.repeat)return;if(!box.hidden&&e.code==='Escape'){if(api.status!=='choosing'){e.preventDefault();e.stopImmediatePropagation();close()}return}
  if(e.code==='KeyO'&&!e.ctrlKey&&!e.metaKey&&!e.altKey&&!/INPUT|TEXTAREA|SELECT/.test(e.target?.tagName||'')){if(box.hidden)open();else if(api.status!=='choosing')close()}},true);
 return panel}
