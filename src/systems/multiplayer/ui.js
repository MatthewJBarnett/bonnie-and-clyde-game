// Join panel (press O) and the small status line shown during co-op.
const CSS=`
.mp-panel{position:absolute;left:50%;top:50%;transform:translate(-50%,-50%);width:min(420px,calc(100vw - 32px));box-sizing:border-box;padding:26px 28px;background:#14100bf2;border:1px solid #6d5528;color:#e9dcc0;font:16px/1.45 Georgia,serif;z-index:60}
.mp-panel[hidden],.mp-chip[hidden],.mp-panel [hidden]{display:none}
.mp-panel h2{margin:0 0 6px;font-weight:400;font-size:26px}.mp-panel p{margin:0 0 16px;color:#c3b28d}
.mp-panel button{font:inherit;color:#14100b;background:#c9983f;border:0;padding:10px 16px;min-height:44px;cursor:pointer}.mp-panel button.quiet{background:none;color:#e9dcc0;border:1px solid #6d5528}
.mp-panel button:disabled{opacity:.5;cursor:default}.mp-panel button:focus-visible,.mp-panel input:focus-visible{outline:2px solid #f3d48b;outline-offset:2px}
.mp-row{display:flex;gap:10px;margin:0 0 14px}.mp-row>input{flex:1;min-width:0}
.mp-panel input{font:inherit;color:#e9dcc0;background:#0b0907;border:1px solid #6d5528;padding:9px 12px;box-sizing:border-box}
.mp-code{letter-spacing:.2em;text-transform:uppercase}.mp-big{font-size:40px;letter-spacing:.2em;margin:0 0 10px;color:#f3d48b}
.mp-panel .mp-error{color:#f0a184}.mp-chip{position:absolute;right:16px;top:14px;padding:5px 11px;background:#14100bcc;color:#e9dcc0;font:14px Georgia,serif;z-index:40}`;
export function createPanel(ctx,api){
 const el=(tag,cls,text)=>{const e=document.createElement(tag);if(cls)e.className=cls;if(text)e.textContent=text;return e};
 const style=el('style');style.textContent=CSS;document.head.append(style);
 const chip=el('div','mp-chip'),box=el('section','mp-panel interactive');chip.hidden=box.hidden=true;box.setAttribute('role','dialog');box.setAttribute('aria-label','Play together');
 const title=el('h2','','Play together'),info=el('p'),error=el('p','mp-error');error.setAttribute('role','alert');error.hidden=true;
 const lobby=el('div'),hostRow=el('div','mp-row'),hostBtn=el('button','','Host a game'),joinRow=el('form','mp-row'),input=el('input','mp-code'),joinBtn=el('button','','Join');
 input.maxLength=5;input.placeholder='CODE';input.autocomplete='off';input.spellcheck=false;input.setAttribute('aria-label','Game code');hostRow.append(hostBtn);joinRow.append(input,joinBtn);lobby.append(hostRow,joinRow);
 const room=el('div'),big=el('div','mp-big'),linkRow=el('div','mp-row'),url=el('input'),copy=el('button','','Copy link');url.readOnly=true;url.setAttribute('aria-label','Invite link');linkRow.append(url,copy);
 const note=el('p'),leaveBtn=el('button','quiet','Leave game');room.append(big,linkRow,note);
 const foot=el('div','mp-row'),closeBtn=el('button','quiet','Close');foot.style.margin='0';foot.append(closeBtn,leaveBtn);box.append(title,info,error,lobby,room,foot);ctx.ui.append(chip,box);
 let context=null;
 const name=id=>id==='bonnie'?'Bonnie':'Clyde';
 const open=()=>{if(!box.hidden||ctx.input.context!=='game')return;context=ctx.input.context;ctx.input.context='ui';ctx.input.unlock();box.hidden=false;panel.refresh();ctx.bus.emit('ui:open',{id:'multiplayer'});(api.status==='off'?hostBtn:closeBtn).focus()};
 const close=()=>{if(box.hidden)return;box.hidden=true;ctx.input.context=context;document.activeElement?.blur?.();ctx.canvas.focus();ctx.bus.emit('ui:close',{id:'multiplayer'})};
 const panel={open,close,
  refreshChip(){const s=api.status;chip.hidden=s==='off'||s==='connecting';
   chip.textContent=s==='waiting'?`Code ${api.code} · waiting for your partner`:s==='reconnecting'?'Reconnecting…':`You are ${name(api.character)}`+(api.latency!=null?` · ${api.latency} ms`:'')},
  refresh(problem){const s=api.status,off=s==='off',busy=s==='connecting';
   if(problem!==undefined||!off){error.textContent=problem||'';error.hidden=!problem}
   lobby.hidden=!(off||busy);room.hidden=off||busy;leaveBtn.hidden=off;hostBtn.disabled=joinBtn.disabled=busy;
   info.textContent=off?'One of you is Clyde, the other Bonnie. Host a game, or enter the code your partner gives you.':busy?'Connecting…':s==='waiting'?'Give your partner this code, or send the link.':s==='playing'?`You are ${name(api.character)}. Your partner is ${name(api.character==='clyde'?'bonnie':'clyde')}.`:'The connection dropped. Trying to get it back.';
   if(!room.hidden){big.textContent=api.code;linkRow.hidden=note.hidden=s!=='waiting';url.value=api.inviteLink;
    note.textContent=/^(localhost|127\.|\[::1\])/.test(location.hostname)?'This link works on this computer only. To invite someone else, start the server with --host=0.0.0.0 and open the game at this computer\u2019s network address.':''}
   panel.refreshChip()}};
 hostBtn.onclick=()=>api.host().catch(()=>{});
 joinRow.onsubmit=e=>{e.preventDefault();if(input.value.trim())api.join(input.value).then(close,()=>{});else input.focus()};
 copy.onclick=async()=>{try{await navigator.clipboard.writeText(url.value)}catch{url.select();document.execCommand('copy')}copy.textContent='Copied';setTimeout(()=>copy.textContent='Copy link',1500)};
 leaveBtn.onclick=()=>api.leave();closeBtn.onclick=close;
 addEventListener('keydown',e=>{if(e.repeat)return;if(!box.hidden&&e.code==='Escape'){e.preventDefault();e.stopImmediatePropagation();return close()}
  if(e.code==='KeyO'&&!e.ctrlKey&&!e.metaKey&&!e.altKey&&!/INPUT|TEXTAREA|SELECT/.test(e.target?.tagName||'')){if(box.hidden)open();else close()}},true);
 return panel}
