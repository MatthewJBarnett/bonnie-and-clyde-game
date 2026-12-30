// Actions are abstract; the settings system may rebind via input.bindings and feed input.virtual for gamepad/touch.
export const DEFAULT_BINDINGS={forward:['KeyW','ArrowUp'],back:['KeyS','ArrowDown'],left:['KeyA','ArrowLeft'],right:['KeyD','ArrowRight'],sprint:['ShiftLeft'],jump:['Space'],handbrake:['Space'],
 crouch:['KeyC'],cover:['KeyQ'],interact:['KeyE'],enter:['KeyF'],reload:['KeyR'],fire:['Mouse0'],aim:['Mouse2'],melee:['KeyV'],switchChar:['Tab'],weaponWheel:['KeyX'],nextWeapon:['WheelDown'],prevWeapon:['WheelUp'],
 throwItem:['KeyG'],horn:['KeyH'],headlights:['KeyL'],radio:['KeyN'],camera:['KeyB'],map:['KeyM'],pause:['Escape','KeyP'],journal:['KeyJ'],photo:['KeyK'],skip:['Enter'],mask:['KeyT'],lookBack:['KeyZ'],order:['KeyU']};
export function createInput(el){const down=new Set(),pressed=new Set(),released=new Set();
 const I={bindings:structuredClone(DEFAULT_BINDINGS),virtual:{down:new Set(),moveX:0,moveY:0,lookX:0,lookY:0},mouse:{dx:0,dy:0,x:0,y:0},locked:false,context:'game', // 'game'|'ui'|'cutscene'
  _any:(s,a)=>(I.bindings[a]||[]).some(k=>s.has(k)),
  // UI code passes force=true to read actions while a menu is open.
  isDown:(a,force)=>(force||I.context==='game')&&(I._any(down,a)||I.virtual.down.has(a)),
  wasPressed:(a,force)=>(force||I.context==='game')&&(I._any(pressed,a)||pressed.has('V:'+a)),
  wasReleased:(a,force)=>(force||I.context==='game')&&I._any(released,a),
  press(a){pressed.add('V:'+a)}, // synthesize a one-frame press (gamepad, tests)
  axis(){if(I.context!=='game')return{x:0,y:0};const x=(I.isDown('right')?1:0)-(I.isDown('left')?1:0)+I.virtual.moveX,y=(I.isDown('forward')?1:0)-(I.isDown('back')?1:0)+I.virtual.moveY;const l=Math.hypot(x,y);return l>1?{x:x/l,y:y/l}:{x,y}},
  lock(){try{el.requestPointerLock?.()?.catch?.(()=>{})}catch{}},unlock(){try{document.exitPointerLock?.()}catch{}},
  _end(){pressed.clear();released.clear();I.mouse.dx=I.mouse.dy=0}};
 const typing=e=>/INPUT|TEXTAREA|SELECT/.test(e.target?.tagName||'');
 addEventListener('keydown',e=>{if(typing(e))return;if(['Tab','Space','ArrowUp','ArrowDown'].includes(e.code))e.preventDefault();if(!e.repeat){down.add(e.code);pressed.add(e.code)}});
 addEventListener('keyup',e=>{down.delete(e.code);released.add(e.code)});addEventListener('blur',()=>down.clear());
 el.addEventListener('mousedown',e=>{const k='Mouse'+e.button;down.add(k);pressed.add(k)});addEventListener('mouseup',e=>{const k='Mouse'+e.button;down.delete(k);released.add(k)});
 addEventListener('mousemove',e=>{I.mouse.x=e.clientX;I.mouse.y=e.clientY;if(I.locked||(e.buttons&&e.target===el)){I.mouse.dx+=e.movementX;I.mouse.dy+=e.movementY}});
 el.addEventListener('wheel',e=>{e.preventDefault();pressed.add(e.deltaY>0?'WheelDown':'WheelUp')},{passive:false});el.addEventListener('contextmenu',e=>e.preventDefault());
 document.addEventListener('pointerlockchange',()=>{I.locked=document.pointerLockElement===el});return I}
